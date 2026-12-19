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

#ifndef IMPL__EVENT_STREAM_H_
#define IMPL__EVENT_STREAM_H_

#include <stddef.h>
#include <yaml.h>

#include "rcutils/allocator.h"
#include "rcutils/macros.h"
#include "rcutils/types/rcutils_ret.h"

#include "rcl_yaml_param_parser/visibility_control.h"

#ifdef __cplusplus
extern "C"
{
#endif

/// Maximum number of events that the expansion of aliases may add to one YAML stream.
/**
 * An alias costs a few bytes in the file and expands to the whole node it refers to,
 * and aliases can nest, so that the expanded size can grow exponentially with the size
 * of the file.
 * This bounds the memory and the time spent on such a file.
 * It is also the maximum number of keys that the merge keys of one mapping can add to it.
 */
#define MAX_NUM_EXPANDED_EVENTS 100000U

/// Maximum nesting depth of collections and alias dereferences in one YAML stream.
#define MAX_EVENT_NESTING_DEPTH 1000U

/// The events of a YAML stream, with the aliases and the merge keys resolved.
/**
 * libyaml reports an alias as a single event and leaves it to the application to find
 * the node carrying the anchor of the same name.
 * This reads all the events of a stream, resolves the aliases, and hands the events
 * out as if the anchored nodes had been written out in place of each alias.
 * An event that is handed out is therefore never a `YAML_ALIAS_EVENT`.
 *
 * libyaml does not interpret the merge key `<<` either, which is defined for YAML 1.1 in
 * https://yaml.org/type/merge.html.
 * A mapping that has merge keys is handed out as if it had been written out with the
 * keys of the mappings it merges: first the merged keys that the mapping does not
 * override, then its own keys.
 * A merged key is overridden by the same key in the mapping itself, wherever the merge
 * key is in the mapping, or in a mapping that comes earlier in the sequence of mappings
 * that the merge key has for value.
 * A plain `<<` is a merge key, a quoted one or one tagged `!!str` is an ordinary key.
 */
typedef struct event_stream_s
{
  /// Allocator used for the arrays below.
  rcutils_allocator_t allocator;
  /// Every event read from the parser, in the order they were read.
  yaml_event_t * events;
  /// For the start of a collection, the index of the event that ends it.
  /// For an alias, the index of the first event of the node it refers to.
  /// For any other event, its own index.
  size_t * links;
  /// Number of events in `events`, and of entries in `links`.
  size_t num_events;
  /// Number of events that `events` and `links` can hold.
  size_t capacity_events;
  /// Indexes into `events`, in the order the events are handed out.
  size_t * resolved;
  /// Number of entries in `resolved`.
  size_t num_resolved;
  /// Number of entries that `resolved` can hold.
  size_t capacity_resolved;
  /// Number of entries in `resolved` that were added by expanding an alias.
  size_t num_expanded;
  /// Index into `resolved` of the next event to hand out.
  size_t next;
} event_stream_t;

/// Read all the events from the parser and resolve the aliases.
/**
 * The stream is left empty, with nothing to finalize, if this fails.
 *
 * \param[out] stream a zero initialized or uninitialized stream.
 * \param[in] parser a parser whose input has been set.
 * \param[in] allocator allocator used for the lifetime of the stream.
 * \return `RCUTILS_RET_OK` if the stream is ready to hand out events, or
 * \return `RCUTILS_RET_INVALID_ARGUMENT` if any argument is invalid, or
 * \return `RCUTILS_RET_BAD_ALLOC` if allocating memory failed, or
 * \return `RCUTILS_RET_ERROR` if the input is not valid YAML, an alias has no anchor
 *   or refers to the node it is part of, an anchor is defined twice in a document,
 *   the value of a merge key is not a mapping or a sequence of mappings, or
 *   a limit was exceeded.
 */
RCL_YAML_PARAM_PARSER_PUBLIC
RCUTILS_WARN_UNUSED
rcutils_ret_t event_stream_init(
  event_stream_t * stream,
  yaml_parser_t * parser,
  const rcutils_allocator_t allocator);

/// Get the next event of the stream.
/**
 * The event belongs to the stream and stays valid until event_stream_fini().
 * It must not be passed to `yaml_event_delete()`.
 *
 * \param[in,out] stream an initialized stream.
 * \return the next event, or
 * \return `NULL` if every event was handed out or `stream` is `NULL`.
 */
RCL_YAML_PARAM_PARSER_PUBLIC
RCUTILS_WARN_UNUSED
const yaml_event_t * event_stream_next(event_stream_t * stream);

/// Release the events and the memory held by the stream.
/**
 * \param[in,out] stream a stream that event_stream_init() was called on, successfully
 *   or not. Finalizing a stream twice, or passing `NULL`, does nothing.
 */
RCL_YAML_PARAM_PARSER_PUBLIC
void event_stream_fini(event_stream_t * stream);

#ifdef __cplusplus
}
#endif

#endif  // IMPL__EVENT_STREAM_H_
