// Copyright 2026 Open Source Robotics Foundation, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "./impl/event_stream.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "rcutils/error_handling.h"

/// Number of events that a stream can hold after its first allocation.
#define INITIAL_CAPACITY 64U

/// Marks the end of the chain of the collections that are still open.
#define NO_EVENT_INDEX SIZE_MAX

/// An anchor, and the node that carries it.
typedef struct anchor_s
{
  /// Name of the anchor, owned by the event of the node.
  const char * name;
  /// Index of the first event of the node.
  size_t node;
} anchor_t;

/// The anchors that are defined so far in a document.
typedef struct anchor_table_s
{
  anchor_t * anchors;
  size_t num_anchors;
  size_t capacity_anchors;
} anchor_table_t;

static uint32_t
event_line(const yaml_event_t * event)
{
  return (uint32_t)(event->start_mark.line) + 1U;
}

static bool
is_collection_start(const yaml_event_t * event)
{
  return (YAML_SEQUENCE_START_EVENT == event->type) || (YAML_MAPPING_START_EVENT == event->type);
}

static bool
is_collection_end(const yaml_event_t * event)
{
  return (YAML_SEQUENCE_END_EVENT == event->type) || (YAML_MAPPING_END_EVENT == event->type);
}

static bool
is_node(const yaml_event_t * event)
{
  return (YAML_SCALAR_EVENT == event->type) || (YAML_ALIAS_EVENT == event->type) ||
         is_collection_start(event);
}

///
/// Get the anchor that a node carries, if any
///
static const char *
event_anchor(const yaml_event_t * event)
{
  switch (event->type) {
    case YAML_SCALAR_EVENT:
      return (const char *)event->data.scalar.anchor;
    case YAML_SEQUENCE_START_EVENT:
      return (const char *)event->data.sequence_start.anchor;
    case YAML_MAPPING_START_EVENT:
      return (const char *)event->data.mapping_start.anchor;
    default:
      return NULL;
  }
}

///
/// Get the index of the last event of the node that starts at idx
///
static size_t
node_end(const event_stream_t * stream, const size_t idx)
{
  return is_collection_start(&stream->events[idx]) ? stream->links[idx] : idx;
}

///
/// Make room for one more element in an array, doubling its size when it is full
///
static rcutils_ret_t
reserve_one(
  void ** array,
  const size_t size,
  size_t * capacity,
  const size_t element_size,
  const rcutils_allocator_t allocator)
{
  if (size < *capacity) {
    return RCUTILS_RET_OK;
  }
  const size_t new_capacity = (0U == *capacity) ? INITIAL_CAPACITY : (*capacity * 2U);
  void * new_array = allocator.reallocate(*array, new_capacity * element_size, allocator.state);
  if (NULL == new_array) {
    RCUTILS_SET_ERROR_MSG("Failed to allocate memory for the YAML events");
    return RCUTILS_RET_BAD_ALLOC;
  }
  *array = new_array;
  *capacity = new_capacity;
  return RCUTILS_RET_OK;
}

///
/// Read the events from the parser, up to the end of the stream
///
static rcutils_ret_t
load_events(event_stream_t * stream, yaml_parser_t * parser)
{
  uint32_t line_num = 0U;
  bool done = false;
  while (!done) {
    // `events` and `links` grow together, `capacity_events` is only updated by the second call.
    size_t capacity = stream->capacity_events;
    rcutils_ret_t ret = reserve_one(
      (void **)&stream->events, stream->num_events, &capacity, sizeof(yaml_event_t),
      stream->allocator);
    if (RCUTILS_RET_OK != ret) {
      return ret;
    }
    ret = reserve_one(
      (void **)&stream->links, stream->num_events, &stream->capacity_events, sizeof(size_t),
      stream->allocator);
    if (RCUTILS_RET_OK != ret) {
      return ret;
    }

    yaml_event_t * event = &stream->events[stream->num_events];
    if (0 == yaml_parser_parse(parser, event)) {
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Error parsing a event near line %u", line_num);
      return RCUTILS_RET_ERROR;
    }
    line_num = event_line(event);
    if (YAML_NO_EVENT == event->type) {
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Received an empty event at line %u", line_num);
      return RCUTILS_RET_ERROR;
    }
    stream->links[stream->num_events] = stream->num_events;
    stream->num_events++;
    done = (YAML_STREAM_END_EVENT == event->type);
  }
  return RCUTILS_RET_OK;
}

///
/// Record the anchor of the node that starts at idx, if it carries one
///
static rcutils_ret_t
add_anchor(const event_stream_t * stream, const size_t idx, anchor_table_t * anchors)
{
  const yaml_event_t * event = &stream->events[idx];
  const char * name = event_anchor(event);
  if (NULL == name) {
    return RCUTILS_RET_OK;
  }
  for (size_t i = 0U; i < anchors->num_anchors; ++i) {
    if (0 == strcmp(anchors->anchors[i].name, name)) {
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Anchor '%s' at line %u is already defined at line %u", name, event_line(event),
        event_line(&stream->events[anchors->anchors[i].node]));
      return RCUTILS_RET_ERROR;
    }
  }
  rcutils_ret_t ret = reserve_one(
    (void **)&anchors->anchors, anchors->num_anchors, &anchors->capacity_anchors,
    sizeof(anchor_t), stream->allocator);
  if (RCUTILS_RET_OK != ret) {
    return ret;
  }
  anchors->anchors[anchors->num_anchors].name = name;
  anchors->anchors[anchors->num_anchors].node = idx;
  anchors->num_anchors++;
  return RCUTILS_RET_OK;
}

///
/// Link the alias at idx to the node that carries its anchor
///
static rcutils_ret_t
link_alias(
  event_stream_t * stream,
  const size_t idx,
  const anchor_table_t * anchors,
  const size_t open)
{
  const yaml_event_t * event = &stream->events[idx];
  const char * name = (const char *)event->data.alias.anchor;
  for (size_t i = 0U; i < anchors->num_anchors; ++i) {
    if (0 != strcmp(anchors->anchors[i].name, name)) {
      continue;
    }
    const size_t node = anchors->anchors[i].node;
    // The node is one of the collections that contain the alias if it is still open.
    for (size_t idx_open = open; NO_EVENT_INDEX != idx_open; idx_open = stream->links[idx_open]) {
      if (idx_open == node) {
        RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
          "Alias '%s' at line %u refers to the node it is part of", name, event_line(event));
        return RCUTILS_RET_ERROR;
      }
    }
    stream->links[idx] = node;
    return RCUTILS_RET_OK;
  }
  RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
    "Alias '%s' at line %u has no anchor", name, event_line(event));
  return RCUTILS_RET_ERROR;
}

///
/// Fill in `links` for the start of each collection and for each alias
///
static rcutils_ret_t
link_events(event_stream_t * stream)
{
  anchor_table_t anchors = {NULL, 0U, 0U};
  // While a collection is open, its link is the index of the collection that contains it.
  size_t open = NO_EVENT_INDEX;
  rcutils_ret_t ret = RCUTILS_RET_OK;
  for (size_t idx = 0U; (RCUTILS_RET_OK == ret) && (idx < stream->num_events); ++idx) {
    const yaml_event_t * event = &stream->events[idx];
    if (YAML_DOCUMENT_START_EVENT == event->type) {
      // An anchor is only visible in the document that defines it.
      anchors.num_anchors = 0U;
    } else if (YAML_ALIAS_EVENT == event->type) {
      ret = link_alias(stream, idx, &anchors, open);
    } else if (is_collection_end(event)) {
      if (NO_EVENT_INDEX == open) {
        RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
          "Collection ends without a start at line %u", event_line(event));
        ret = RCUTILS_RET_ERROR;
      } else {
        const size_t start = open;
        open = stream->links[start];
        stream->links[start] = idx;
      }
    } else {
      // The anchor is recorded before its node is read, so that an alias inside the node
      // is reported as referring to itself, instead of as having no anchor.
      ret = add_anchor(stream, idx, &anchors);
      if ((RCUTILS_RET_OK == ret) && is_collection_start(event)) {
        stream->links[idx] = open;
        open = idx;
      }
    }
  }
  if ((RCUTILS_RET_OK == ret) && (NO_EVENT_INDEX != open)) {
    RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
      "Collection at line %u has no end", event_line(&stream->events[open]));
    ret = RCUTILS_RET_ERROR;
  }
  if (NULL != anchors.anchors) {
    stream->allocator.deallocate(anchors.anchors, stream->allocator.state);
  }
  return ret;
}

///
/// Append an event to the events that are handed out
///
static rcutils_ret_t
emit_event(event_stream_t * stream, const size_t idx, const bool expanded)
{
  if (expanded) {
    if (stream->num_expanded >= MAX_NUM_EXPANDED_EVENTS) {
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Aliases expand to more than %u events", MAX_NUM_EXPANDED_EVENTS);
      return RCUTILS_RET_ERROR;
    }
    stream->num_expanded++;
  }
  rcutils_ret_t ret = reserve_one(
    (void **)&stream->resolved, stream->num_resolved, &stream->capacity_resolved, sizeof(size_t),
    stream->allocator);
  if (RCUTILS_RET_OK != ret) {
    return ret;
  }
  stream->resolved[stream->num_resolved] = idx;
  stream->num_resolved++;
  return RCUTILS_RET_OK;
}

///
/// Append the events of the node that starts at idx, following the aliases
///
static rcutils_ret_t
resolve_node(
  event_stream_t * stream,
  const size_t idx,
  const bool expanded,
  const uint32_t depth)
{
  const yaml_event_t * event = &stream->events[idx];
  if (depth > MAX_EVENT_NESTING_DEPTH) {
    RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
      "Nodes are nested more than %u levels deep at line %u",
      MAX_EVENT_NESTING_DEPTH, event_line(event));
    return RCUTILS_RET_ERROR;
  }
  if (YAML_ALIAS_EVENT == event->type) {
    return resolve_node(stream, stream->links[idx], true, depth + 1U);
  }
  rcutils_ret_t ret = emit_event(stream, idx, expanded);
  if ((RCUTILS_RET_OK != ret) || !is_collection_start(event)) {
    return ret;
  }
  const size_t end = stream->links[idx];
  for (size_t child = idx + 1U; child < end; child = node_end(stream, child) + 1U) {
    ret = resolve_node(stream, child, expanded, depth + 1U);
    if (RCUTILS_RET_OK != ret) {
      return ret;
    }
  }
  return emit_event(stream, end, expanded);
}

///
/// Fill in `resolved` with the events to hand out
///
static rcutils_ret_t
resolve_events(event_stream_t * stream)
{
  rcutils_ret_t ret = RCUTILS_RET_OK;
  size_t idx = 0U;
  while ((RCUTILS_RET_OK == ret) && (idx < stream->num_events)) {
    if (is_node(&stream->events[idx])) {
      // The root node of a document.
      ret = resolve_node(stream, idx, false, 0U);
      idx = node_end(stream, idx) + 1U;
    } else {
      ret = emit_event(stream, idx, false);
      idx++;
    }
  }
  return ret;
}

rcutils_ret_t
event_stream_init(
  event_stream_t * stream,
  yaml_parser_t * parser,
  const rcutils_allocator_t allocator)
{
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(stream, RCUTILS_RET_INVALID_ARGUMENT);
  memset(stream, 0, sizeof(event_stream_t));
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(parser, RCUTILS_RET_INVALID_ARGUMENT);
  RCUTILS_CHECK_ALLOCATOR_WITH_MSG(
    &allocator, "invalid allocator", return RCUTILS_RET_INVALID_ARGUMENT);
  stream->allocator = allocator;

  rcutils_ret_t ret = load_events(stream, parser);
  if (RCUTILS_RET_OK == ret) {
    ret = link_events(stream);
  }
  if (RCUTILS_RET_OK == ret) {
    ret = resolve_events(stream);
  }
  if (RCUTILS_RET_OK != ret) {
    event_stream_fini(stream);
  }
  return ret;
}

const yaml_event_t *
event_stream_next(event_stream_t * stream)
{
  if ((NULL == stream) || (stream->next >= stream->num_resolved)) {
    return NULL;
  }
  const yaml_event_t * event = &stream->events[stream->resolved[stream->next]];
  stream->next++;
  return event;
}

void
event_stream_fini(event_stream_t * stream)
{
  if (NULL == stream) {
    return;
  }
  for (size_t idx = 0U; idx < stream->num_events; ++idx) {
    yaml_event_delete(&stream->events[idx]);
  }
  if (NULL != stream->events) {
    stream->allocator.deallocate(stream->events, stream->allocator.state);
  }
  if (NULL != stream->links) {
    stream->allocator.deallocate(stream->links, stream->allocator.state);
  }
  if (NULL != stream->resolved) {
    stream->allocator.deallocate(stream->resolved, stream->allocator.state);
  }
  memset(stream, 0, sizeof(event_stream_t));
}
