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

#include <gtest/gtest.h>

#include <yaml.h>

#include <string>
#include <vector>

#include "osrf_testing_tools_cpp/scope_exit.hpp"
#include "../src/impl/event_stream.h"

#include "rcutils/allocator.h"
#include "rcutils/error_handling.h"
#include "rcutils/types/rcutils_ret.h"

#include "./time_bomb_allocator_testing_utils.h"

// Read the events of a YAML text through an event stream, as one word per event.
static rcutils_ret_t
read_events(
  const std::string & text,
  std::vector<std::string> & events,
  rcutils_allocator_t allocator = rcutils_get_default_allocator())
{
  events.clear();
  yaml_parser_t parser;
  if (0 == yaml_parser_initialize(&parser)) {
    return RCUTILS_RET_ERROR;
  }
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    yaml_parser_delete(&parser);
  });
  yaml_parser_set_input_string(
    &parser, reinterpret_cast<const unsigned char *>(text.c_str()), text.size());

  event_stream_t stream;
  rcutils_ret_t ret = event_stream_init(&stream, &parser, allocator);
  if (RCUTILS_RET_OK != ret) {
    // Nothing is left to finalize after a failure, finalizing anyway must be harmless.
    event_stream_fini(&stream);
    return ret;
  }
  const yaml_event_t * event = NULL;
  while (NULL != (event = event_stream_next(&stream))) {
    switch (event->type) {
      case YAML_SCALAR_EVENT:
        events.push_back(reinterpret_cast<const char *>(event->data.scalar.value));
        break;
      case YAML_SEQUENCE_START_EVENT:
        events.push_back("[");
        break;
      case YAML_SEQUENCE_END_EVENT:
        events.push_back("]");
        break;
      case YAML_MAPPING_START_EVENT:
        events.push_back("{");
        break;
      case YAML_MAPPING_END_EVENT:
        events.push_back("}");
        break;
      case YAML_ALIAS_EVENT:
        events.push_back("alias");
        break;
      case YAML_DOCUMENT_START_EVENT:
        events.push_back("doc");
        break;
      default:
        break;
    }
  }
  // The stream stays at its end.
  EXPECT_EQ(NULL, event_stream_next(&stream));
  event_stream_fini(&stream);
  // Finalizing twice is harmless.
  event_stream_fini(&stream);
  return ret;
}

// Check that reading a YAML text fails with a message that contains the expected one.
static void
expect_error(const std::string & text, const std::string & expected_message)
{
  SCOPED_TRACE(text);
  rcutils_reset_error();
  std::vector<std::string> events;
  EXPECT_EQ(RCUTILS_RET_ERROR, read_events(text, events));
  ASSERT_TRUE(rcutils_error_is_set());
  const std::string message = rcutils_get_error_string().str;
  EXPECT_NE(std::string::npos, message.find(expected_message)) << message;
  rcutils_reset_error();
}

using Events = std::vector<std::string>;

TEST(TestEventStream, no_alias) {
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events("a: 1\nb: [2, 3]\nc: {d: 4}\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(
    Events({"doc", "{", "a", "1", "b", "[", "2", "3", "]", "c", "{", "d", "4", "}", "}"}),
    events);
}

TEST(TestEventStream, empty_stream) {
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events("", events)) << rcutils_get_error_string().str;
  EXPECT_TRUE(events.empty());
}

TEST(TestEventStream, scalar_alias) {
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events("a: &x 1\nb: *x\nc: [*x, 2, *x]\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(Events({"doc", "{", "a", "1", "b", "1", "c", "[", "1", "2", "1", "]", "}"}), events);
}

TEST(TestEventStream, key_alias) {
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events("&x a: 1\nb:\n  *x : 2\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(Events({"doc", "{", "a", "1", "b", "{", "a", "2", "}", "}"}), events);
}

TEST(TestEventStream, sequence_alias) {
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events("a: &x [1, 2]\nb: *x\nc: 3\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(
    Events({"doc", "{", "a", "[", "1", "2", "]", "b", "[", "1", "2", "]", "c", "3", "}"}),
    events);
}

TEST(TestEventStream, mapping_alias) {
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events("a: &x\n  b: 1\n  c: [2]\nd: *x\ne: 3\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(
    Events(
      {"doc", "{",
        "a", "{", "b", "1", "c", "[", "2", "]", "}",
        "d", "{", "b", "1", "c", "[", "2", "]", "}",
        "e", "3", "}"}),
    events);
}

TEST(TestEventStream, root_alias) {
  // An anchor on the root node can only be referred to from inside of it.
  expect_error("&x\na: *x\n", "refers to the node it is part of");
}

TEST(TestEventStream, nested_alias) {
  // An anchored node that contains aliases, and that is anchored inside another one.
  Events events;
  ASSERT_EQ(
    RCUTILS_RET_OK,
    read_events("a: &x 1\nb: &y {c: *x, d: &z [*x]}\ne: *y\nf: *z\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(
    Events(
      {"doc", "{",
        "a", "1",
        "b", "{", "c", "1", "d", "[", "1", "]", "}",
        "e", "{", "c", "1", "d", "[", "1", "]", "}",
        "f", "[", "1", "]",
        "}"}),
    events);
}

TEST(TestEventStream, anchor_is_local_to_document) {
  Events events;
  ASSERT_EQ(
    RCUTILS_RET_OK, read_events("---\na: &x 1\nb: *x\n---\na: &x 2\nb: *x\n", events)) <<
    rcutils_get_error_string().str;
  EXPECT_EQ(
    Events({"doc", "{", "a", "1", "b", "1", "}", "doc", "{", "a", "2", "b", "2", "}"}),
    events);

  expect_error("---\na: &x 1\n---\nb: *x\n", "Alias 'x' at line 4 has no anchor");
}

TEST(TestEventStream, alias_errors) {
  expect_error("a: *x\n", "Alias 'x' at line 1 has no anchor");
  expect_error("a: *x\nb: &x 1\n", "Alias 'x' at line 1 has no anchor");
  expect_error("a: &x [1, *x]\n", "Alias 'x' at line 1 refers to the node it is part of");
  expect_error(
    "a: &x\n  b:\n    c: *x\n", "Alias 'x' at line 3 refers to the node it is part of");
  expect_error("a: &x 1\nb: &x 2\n", "Anchor 'x' at line 2 is already defined at line 1");
  expect_error("a: &x [1]\nb: &x {c: 2}\n", "Anchor 'x' at line 2 is already defined at line 1");
}

TEST(TestEventStream, invalid_yaml) {
  expect_error("a: [1, 2\nb: 3\n", "Error parsing a event near line");
  expect_error("a: 1\n  b: 2\n", "Error parsing a event near line");
}

TEST(TestEventStream, too_many_expanded_events) {
  // Each level refers ten times to the level before.
  std::string text = "l0: &l0 [0, 0, 0, 0, 0, 0, 0, 0, 0, 0]\n";
  for (int level = 1; level <= 5; ++level) {
    const std::string previous = "*l" + std::to_string(level - 1);
    text += "l" + std::to_string(level) + ": &l" + std::to_string(level) + " [";
    for (int i = 0; i < 10; ++i) {
      text += (0 == i ? "" : ", ") + previous;
    }
    text += "]\n";
  }
  expect_error(text, "Aliases expand to more than");

  // More events than that, none of them coming from an alias, is not an error.
  text = "a: [";
  for (unsigned int i = 0U; i < MAX_NUM_EXPANDED_EVENTS + 10U; ++i) {
    text += "0, ";
  }
  text += "0]\n";
  Events events;
  ASSERT_EQ(RCUTILS_RET_OK, read_events(text, events)) << rcutils_get_error_string().str;
  EXPECT_EQ(MAX_NUM_EXPANDED_EVENTS + 17U, events.size());
}

TEST(TestEventStream, nested_too_deep) {
  Events events;
  std::string text =
    std::string(MAX_EVENT_NESTING_DEPTH, '[') + std::string(MAX_EVENT_NESTING_DEPTH, ']');
  ASSERT_EQ(RCUTILS_RET_OK, read_events(text, events)) << rcutils_get_error_string().str;
  EXPECT_EQ(2U * MAX_EVENT_NESTING_DEPTH + 1U, events.size());

  text = std::string(MAX_EVENT_NESTING_DEPTH + 2U, '[') +
    std::string(MAX_EVENT_NESTING_DEPTH + 2U, ']');
  expect_error(text, "Nodes are nested more than");
}

TEST(TestEventStream, invalid_arguments) {
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  yaml_parser_t parser;
  ASSERT_NE(0, yaml_parser_initialize(&parser));
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    yaml_parser_delete(&parser);
  });
  const std::string text = "a: 1\n";
  yaml_parser_set_input_string(
    &parser, reinterpret_cast<const unsigned char *>(text.c_str()), text.size());
  event_stream_t stream;

  EXPECT_EQ(RCUTILS_RET_INVALID_ARGUMENT, event_stream_init(NULL, &parser, allocator));
  rcutils_reset_error();
  EXPECT_EQ(RCUTILS_RET_INVALID_ARGUMENT, event_stream_init(&stream, NULL, allocator));
  rcutils_reset_error();
  EXPECT_EQ(
    RCUTILS_RET_INVALID_ARGUMENT,
    event_stream_init(&stream, &parser, rcutils_get_zero_initialized_allocator()));
  rcutils_reset_error();

  // A stream that failed to initialize is empty.
  EXPECT_EQ(NULL, event_stream_next(&stream));
  EXPECT_EQ(NULL, event_stream_next(NULL));
  event_stream_fini(&stream);
  event_stream_fini(NULL);
}

TEST(TestEventStream, bad_allocator) {
  const std::string text = "a: &x {b: [1, 2], c: 3}\nd: *x\ne: [*x]\n";
  Events expected;
  ASSERT_EQ(RCUTILS_RET_OK, read_events(text, expected)) << rcutils_get_error_string().str;

  // Fail each of the allocations in turn, until none of them is left to fail.
  rcutils_allocator_t allocator = get_time_bomb_allocator();
  int num_failures = 0;
  rcutils_ret_t ret = RCUTILS_RET_BAD_ALLOC;
  for (int count = 0; RCUTILS_RET_OK != ret && count < 100; ++count) {
    set_time_bomb_allocator_realloc_count(allocator, count);
    Events events;
    ret = read_events(text, events, allocator);
    if (RCUTILS_RET_OK != ret) {
      EXPECT_EQ(RCUTILS_RET_BAD_ALLOC, ret);
      EXPECT_TRUE(rcutils_error_is_set());
      rcutils_reset_error();
      num_failures++;
    } else {
      EXPECT_EQ(expected, events);
    }
  }
  // One allocation each for the events, their links, the anchors and the resolved events.
  EXPECT_EQ(RCUTILS_RET_OK, ret);
  EXPECT_EQ(4, num_failures);
}
