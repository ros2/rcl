// Copyright 2018 Open Source Robotics Foundation, Inc.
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

#include <chrono>
#include <string>
#include <thread>

#include "rcl_action/action_client.h"
#include "rcl_action/action_client_impl.h"

#include "rcl/error_handling.h"
#include "rcl/graph.h"
#include "rcl/rcl.h"
#include "rcutils/testing/fault_injection.h"

#include "osrf_testing_tools_cpp/scope_exit.hpp"
#include "test_msgs/action/fibonacci.h"

struct __time_bomb_allocator_state
{
  int malloc_count_until_failure;
};

void * time_bomb_malloc(size_t size, void * state)
{
  __time_bomb_allocator_state * time_bomb_state =
    reinterpret_cast<__time_bomb_allocator_state *>(state);
  if (time_bomb_state->malloc_count_until_failure >= 0 &&
    time_bomb_state->malloc_count_until_failure-- == 0)
  {
    printf("Malloc time bomb countdown reached 0, returning nullptr\n");
    return nullptr;
  }
  return rcutils_get_default_allocator().allocate(size, rcutils_get_default_allocator().state);
}

class TestActionClientBaseFixture : public ::testing::Test
{
protected:
  void SetUp() override
  {
    rcl_ret_t ret;
    {
      rcl_init_options_t init_options = rcl_get_zero_initialized_init_options();
      ret = rcl_init_options_init(&init_options, rcl_get_default_allocator());
      ASSERT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
      OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
      {
        EXPECT_EQ(RCL_RET_OK, rcl_init_options_fini(&init_options)) << rcl_get_error_string().str;
      });
      this->context = rcl_get_zero_initialized_context();
      ret = rcl_init(0, nullptr, &init_options, &this->context);
      ASSERT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
    }
    this->node = rcl_get_zero_initialized_node();
    rcl_node_options_t node_options = rcl_node_get_default_options();
    const char * node_name = "test_action_client_node";
    ret = rcl_node_init(&this->node, node_name, "", &this->context, &node_options);
    ASSERT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
  }

  void TearDown() override
  {
    rcl_ret_t ret = rcl_node_fini(&this->node);
    EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
    ret = rcl_shutdown(&this->context);
    EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
    ret = rcl_context_fini(&this->context);
    EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
  }

  rcl_context_t context;
  rcl_node_t node;
};

TEST_F(TestActionClientBaseFixture, test_action_client_init_fini) {
  rcl_ret_t ret = RCL_RET_OK;
  rcl_action_client_t invalid_action_client =
    rcl_action_get_zero_initialized_client();
  rcl_node_t invalid_node = rcl_get_zero_initialized_node();
  const char * action_name = "test_action_client_name";
  const rosidl_action_type_support_t * action_typesupport =
    ROSIDL_GET_ACTION_TYPE_SUPPORT(test_msgs, Fibonacci);
  const rcl_action_client_options_t action_client_options =
    rcl_action_client_get_default_options();
  rcl_action_client_options_t invalid_action_client_options =
    rcl_action_client_get_default_options();
  invalid_action_client_options.allocator =
    (rcl_allocator_t)rcutils_get_zero_initialized_allocator();
  rcl_action_client_t action_client = rcl_action_get_zero_initialized_client();

  ret = rcl_action_client_init(
    nullptr, &this->node, action_typesupport,
    action_name, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_INVALID_ARGUMENT) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, nullptr, action_typesupport,
    action_name, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_NODE_INVALID) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, &invalid_node, action_typesupport,
    action_name, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_NODE_INVALID) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, &this->node, nullptr,
    action_name, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_INVALID_ARGUMENT) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, &this->node, action_typesupport,
    nullptr, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_INVALID_ARGUMENT) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, &this->node,
    action_typesupport, action_name,
    nullptr);
  EXPECT_EQ(ret, RCL_RET_INVALID_ARGUMENT) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, &this->node,
    action_typesupport, action_name,
    &invalid_action_client_options);
  EXPECT_EQ(ret, RCL_RET_INVALID_ARGUMENT) << rcl_get_error_string().str;
  rcl_reset_error();

  // Fail allocating for implement struct
  invalid_action_client_options.allocator =
    rcl_get_default_allocator();
  __time_bomb_allocator_state time_bomb_state = {0};
  invalid_action_client_options.allocator.state =
    reinterpret_cast<void *>(&time_bomb_state);
  invalid_action_client_options.allocator.allocate = time_bomb_malloc;
  ret = rcl_action_client_init(
    &action_client, &this->node, action_typesupport,
    action_name, &invalid_action_client_options);
  EXPECT_EQ(ret, RCL_RET_BAD_ALLOC) << rcl_get_error_string().str;
  rcl_reset_error();

  // Fail copying action name
  time_bomb_state.malloc_count_until_failure = 1;
  invalid_action_client_options.allocator.state = &time_bomb_state;
  ret = rcl_action_client_init(
    &action_client, &this->node, action_typesupport,
    action_name, &invalid_action_client_options);
  EXPECT_EQ(ret, RCL_RET_BAD_ALLOC) << rcl_get_error_string().str;
  rcl_reset_error();

  int i = 0;
  do {
    time_bomb_state.malloc_count_until_failure = i;
    i++;
    invalid_action_client_options.allocator.state = &time_bomb_state;
    ret = rcl_action_client_init(
      &action_client, &this->node, action_typesupport,
      action_name, &invalid_action_client_options);
    if (RCL_RET_OK != ret) {
      EXPECT_TRUE(rcl_error_is_set());
      rcl_reset_error();
    } else {
      EXPECT_EQ(RCL_RET_OK, rcl_action_client_fini(&action_client, &this->node)) <<
        rcl_get_error_string().str;
      EXPECT_FALSE(rcl_error_is_set());
    }
  } while (ret != RCL_RET_OK);

  ret = rcl_action_client_init(
    &action_client, &this->node, action_typesupport,
    action_name, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_OK) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_init(
    &action_client, &this->node, action_typesupport,
    action_name, &action_client_options);
  EXPECT_EQ(ret, RCL_RET_ALREADY_INIT) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_fini(nullptr, &this->node);
  EXPECT_EQ(ret, RCL_RET_ACTION_CLIENT_INVALID) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_fini(&invalid_action_client, &this->node);
  EXPECT_EQ(ret, RCL_RET_ACTION_CLIENT_INVALID) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_fini(&action_client, nullptr);
  EXPECT_EQ(ret, RCL_RET_NODE_INVALID) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_fini(&action_client, &invalid_node);
  EXPECT_EQ(ret, RCL_RET_NODE_INVALID) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_fini(&action_client, &this->node);
  EXPECT_EQ(ret, RCL_RET_OK) << rcl_get_error_string().str;
  rcl_reset_error();
}

class TestActionClientFixture : public TestActionClientBaseFixture
{
protected:
  void SetUp() override
  {
    TestActionClientBaseFixture::SetUp();
    this->action_client = rcl_action_get_zero_initialized_client();
    action_typesupport = ROSIDL_GET_ACTION_TYPE_SUPPORT(test_msgs, Fibonacci);
    this->action_client_options = rcl_action_client_get_default_options();
    rcl_ret_t ret = rcl_action_client_init(
      &this->action_client, &this->node, action_typesupport,
      this->action_name, &this->action_client_options);
    ASSERT_EQ(ret, RCL_RET_OK) << rcl_get_error_string().str;
    this->invalid_action_client = rcl_action_get_zero_initialized_client();

    rcl_allocator_t allocator = rcl_get_default_allocator();
    ret = rcl_clock_init(RCL_ROS_TIME, &this->clock, &allocator);
    ASSERT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
    send_goal_service_event_topic_name = std::string(action_client.impl->remapped_action_name) +
      "/_action/send_goal" + RCL_SERVICE_INTROSPECTION_TOPIC_POSTFIX;
    cancel_goal_service_event_topic_name = std::string(action_client.impl->remapped_action_name) +
      "/_action/cancel_goal" + RCL_SERVICE_INTROSPECTION_TOPIC_POSTFIX;
    get_result_service_event_topic_name = std::string(action_client.impl->remapped_action_name) +
      "/_action/get_result" + RCL_SERVICE_INTROSPECTION_TOPIC_POSTFIX;
  }

  void TearDown() override
  {
    rcl_ret_t ret = rcl_action_client_fini(&this->action_client, &this->node);
    ASSERT_EQ(ret, RCL_RET_OK) << rcl_get_error_string().str;
    TestActionClientBaseFixture::TearDown();
  }

  void check_set_services_introspection(
    rcl_service_introspection_state_t state, size_t expect_publisher_count)
  {
    rcl_publisher_options_t pub_opts = rcl_publisher_get_default_options();
    pub_opts.qos = rmw_qos_profile_system_default;

    rcl_ret_t ret =
      rcl_action_client_configure_action_introspection(
        &action_client,
        &node,
        &clock,
        action_typesupport,
        pub_opts,
        state);
    ASSERT_TRUE(ret == RCL_RET_OK) << rcl_get_error_string().str;

    // Check if internal service event publisher is not created by default
    auto get_publisher_count = [this](const std::string & topic_name) -> size_t {
        size_t publisher_count = 0;
        rcl_ret_t ret = rcl_count_publishers(&this->node, topic_name.c_str(), &publisher_count);
        EXPECT_TRUE(ret == RCL_RET_OK) << rcl_get_error_string().str;
        rcl_reset_error();
        if (ret != RCL_RET_OK) {
          publisher_count = -1;
        }
        return publisher_count;
      };

    // The graph is updated asynchronously by some RMW implementations, even for this node's own
    // publishers, so poll until the expected count is visible instead of checking it once.
    auto wait_for_publisher_count = [&](const std::string & topic_name) -> size_t {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        size_t publisher_count = get_publisher_count(topic_name);
        while (publisher_count != expect_publisher_count &&
          std::chrono::steady_clock::now() < deadline)
        {
          std::this_thread::sleep_for(std::chrono::milliseconds(10));
          publisher_count = get_publisher_count(topic_name);
        }
        return publisher_count;
      };

    EXPECT_EQ(
      expect_publisher_count, wait_for_publisher_count(send_goal_service_event_topic_name));
    EXPECT_EQ(
      expect_publisher_count, wait_for_publisher_count(cancel_goal_service_event_topic_name));
    EXPECT_EQ(
      expect_publisher_count, wait_for_publisher_count(get_result_service_event_topic_name));
  }

  const char * const action_name = "/test_action_client_name";
  rcl_action_client_options_t action_client_options;
  rcl_action_client_t invalid_action_client;
  rcl_action_client_t action_client;
  const rosidl_action_type_support_t *action_typesupport;
  rcl_clock_t clock;
  std::string send_goal_service_event_topic_name;
  std::string cancel_goal_service_event_topic_name;
  std::string get_result_service_event_topic_name;
};

TEST_F(TestActionClientFixture, test_action_server_is_available) {
  bool is_available = false;
  rcl_ret_t ret = rcl_action_server_is_available(nullptr, &this->action_client, &is_available);
  EXPECT_EQ(ret, RCL_RET_NODE_INVALID);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();

  ret = rcl_action_server_is_available(&this->node, nullptr, &is_available);
  EXPECT_EQ(ret, RCL_RET_ACTION_CLIENT_INVALID);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();

  ret = rcl_action_server_is_available(&this->node, &this->action_client, nullptr);
  EXPECT_EQ(ret, RCL_RET_INVALID_ARGUMENT);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();

  ret = rcl_action_server_is_available(&this->node, &this->action_client, &is_available);
  EXPECT_EQ(ret, RCL_RET_OK);
  EXPECT_FALSE(is_available);
}

TEST_F(TestActionClientFixture, test_action_client_is_valid) {
  bool is_valid = rcl_action_client_is_valid(nullptr);
  EXPECT_FALSE(is_valid) << rcl_get_error_string().str;
  rcl_reset_error();

  is_valid = rcl_action_client_is_valid(&this->invalid_action_client);
  EXPECT_FALSE(is_valid) << rcl_get_error_string().str;
  rcl_reset_error();

  rcl_client_impl_t * tmp_client = this->action_client.impl->goal_client.impl;
  this->action_client.impl->goal_client.impl = nullptr;
  is_valid = rcl_action_client_is_valid(&this->action_client);
  EXPECT_FALSE(is_valid);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();
  this->action_client.impl->goal_client.impl = tmp_client;

  tmp_client = this->action_client.impl->cancel_client.impl;
  this->action_client.impl->cancel_client.impl = nullptr;
  is_valid = rcl_action_client_is_valid(&this->action_client);
  EXPECT_FALSE(is_valid);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();
  this->action_client.impl->cancel_client.impl = tmp_client;

  tmp_client = this->action_client.impl->result_client.impl;
  this->action_client.impl->result_client.impl = nullptr;
  is_valid = rcl_action_client_is_valid(&this->action_client);
  EXPECT_FALSE(is_valid);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();
  this->action_client.impl->result_client.impl = tmp_client;

  rcl_subscription_impl_t * tmp_subscription =
    this->action_client.impl->feedback_subscription.impl;
  this->action_client.impl->feedback_subscription.impl = nullptr;
  is_valid = rcl_action_client_is_valid(&this->action_client);
  EXPECT_FALSE(is_valid);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();
  this->action_client.impl->feedback_subscription.impl = tmp_subscription;

  tmp_subscription = this->action_client.impl->status_subscription.impl;
  this->action_client.impl->status_subscription.impl = nullptr;
  is_valid = rcl_action_client_is_valid(&this->action_client);
  EXPECT_FALSE(is_valid);
  EXPECT_TRUE(rcl_error_is_set());
  rcl_reset_error();
  this->action_client.impl->status_subscription.impl = tmp_subscription;

  is_valid = rcl_action_client_is_valid(&this->action_client);
  EXPECT_TRUE(is_valid) << rcl_get_error_string().str;
  rcl_reset_error();
}

TEST_F(TestActionClientFixture, test_action_client_get_action_name) {
  const char * name = rcl_action_client_get_action_name(nullptr);
  EXPECT_EQ(name, nullptr) << rcl_get_error_string().str;
  rcl_reset_error();

  name = rcl_action_client_get_action_name(&this->invalid_action_client);
  EXPECT_EQ(name, nullptr) << rcl_get_error_string().str;
  rcl_reset_error();

  name = rcl_action_client_get_action_name(&this->action_client);
  ASSERT_NE(name, nullptr) << rcl_get_error_string().str;
  EXPECT_STREQ(name, this->action_name);
}

TEST_F(TestActionClientFixture, test_action_client_get_options) {
  const rcl_action_client_options_t * options =
    rcl_action_client_get_options(nullptr);
  EXPECT_EQ(options, nullptr) << rcl_get_error_string().str;
  rcl_reset_error();

  options = rcl_action_client_get_options(&this->invalid_action_client);
  EXPECT_EQ(options, nullptr) << rcl_get_error_string().str;
  rcl_reset_error();

  options = rcl_action_client_get_options(&this->action_client);
  ASSERT_NE(options, nullptr) << rcl_get_error_string().str;
}

TEST_F(TestActionClientBaseFixture, test_action_client_init_fini_maybe_fail)
{
  rcl_node_t node = rcl_get_zero_initialized_node();
  rcl_node_options_t node_options = rcl_node_get_default_options();
  rcl_ret_t ret =
    rcl_node_init(&node, "test_action_client_node", "", &this->context, &node_options);
  ASSERT_EQ(RCL_RET_OK, ret);
  const rosidl_action_type_support_t * action_typesupport =
    ROSIDL_GET_ACTION_TYPE_SUPPORT(test_msgs, Fibonacci);
  rcl_action_client_t action_client = rcl_action_get_zero_initialized_client();
  rcl_action_client_options_t action_client_options = rcl_action_client_get_default_options();

  RCUTILS_FAULT_INJECTION_TEST(
  {
    int64_t count = rcutils_fault_injection_get_count();
    std::string action_name = std::string("test_action_client_name_") + std::to_string(count);
    ret = rcl_action_client_init(
      &action_client,
      &node,
      action_typesupport,
      action_name.c_str(),
      &action_client_options);

    if (RCL_RET_OK == ret) {
      ret = rcl_action_client_fini(&action_client, &node);
      if (RCL_RET_OK != ret) {
        // Not always guaranteed be set, but reset anyway
        rcl_reset_error();
      }
    } else {
      EXPECT_TRUE(rcl_error_is_set());
      rcl_reset_error();
    }
    EXPECT_EQ(RCL_RET_OK, rcl_node_fini(&node));
  });
}

TEST_F(TestActionClientFixture, test_action_server_is_available_maybe_fail)
{
  RCUTILS_FAULT_INJECTION_TEST(
  {
    bool is_available = false;
    rcl_ret_t ret = rcl_action_server_is_available(
      &this->node, &this->action_client, &is_available);
    (void)ret;
    rcl_reset_error();
  });
}


TEST_F(TestActionClientFixture, test_default_internal_services_introspection_status)
{
  // Check if internal service event publisher is not created by default
  auto get_publisher_count = [this](const std::string & topic_name) -> size_t {
      size_t publisher_count = 0;
      rcl_ret_t ret = rcl_count_publishers(&this->node, topic_name.c_str(), &publisher_count);
      EXPECT_TRUE(ret == RCL_RET_OK) << rcl_get_error_string().str;
      rcl_reset_error();
      if (ret != RCL_RET_OK) {
        publisher_count = -1;
      }
      return publisher_count;
    };

  EXPECT_EQ(get_publisher_count(send_goal_service_event_topic_name), 0);
  EXPECT_EQ(get_publisher_count(cancel_goal_service_event_topic_name), 0);
  EXPECT_EQ(get_publisher_count(get_result_service_event_topic_name), 0);
}

TEST_F(TestActionClientFixture, test_set_internal_services_introspection_off)
{
  check_set_services_introspection(RCL_SERVICE_INTROSPECTION_OFF, 0);
}

TEST_F(TestActionClientFixture, test_set_internal_services_introspection_metadata)
{
  check_set_services_introspection(RCL_SERVICE_INTROSPECTION_METADATA, 1);
}

TEST_F(TestActionClientFixture, test_set_internal_services_introspection_contents)
{
  check_set_services_introspection(RCL_SERVICE_INTROSPECTION_CONTENTS, 1);
}

TEST_F(TestActionClientFixture, test_configure_feedback_subscription_filter_goal_id_invalid_inputs)
{
  uint8_t goal_id[UUID_SIZE] = {0};

  rcl_ret_t ret = rcl_action_client_configure_feedback_subscription_filter_add_goal_id(
    nullptr, goal_id, UUID_SIZE);
  EXPECT_EQ(RCL_RET_ACTION_CLIENT_INVALID, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  rcl_action_client_t invalid_client = rcl_action_get_zero_initialized_client();
  ret = rcl_action_client_configure_feedback_subscription_filter_add_goal_id(
    &invalid_client, goal_id, UUID_SIZE);
  EXPECT_EQ(RCL_RET_ACTION_CLIENT_INVALID, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_configure_feedback_subscription_filter_add_goal_id(
    &this->action_client, nullptr, UUID_SIZE);
  EXPECT_EQ(RCL_RET_INVALID_ARGUMENT, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_configure_feedback_subscription_filter_add_goal_id(
    &this->action_client, goal_id, UUID_SIZE - 1);
  EXPECT_EQ(RCL_RET_INVALID_ARGUMENT, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_configure_feedback_subscription_filter_remove_goal_id(
    nullptr, goal_id, UUID_SIZE);
  EXPECT_EQ(RCL_RET_ACTION_CLIENT_INVALID, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_configure_feedback_subscription_filter_remove_goal_id(
    &invalid_client, goal_id, UUID_SIZE);
  EXPECT_EQ(RCL_RET_ACTION_CLIENT_INVALID, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_configure_feedback_subscription_filter_remove_goal_id(
    &this->action_client, nullptr, UUID_SIZE);
  EXPECT_EQ(RCL_RET_INVALID_ARGUMENT, ret) << rcl_get_error_string().str;
  rcl_reset_error();

  ret = rcl_action_client_configure_feedback_subscription_filter_remove_goal_id(
    &this->action_client, goal_id, UUID_SIZE - 1);
  EXPECT_EQ(RCL_RET_INVALID_ARGUMENT, ret) << rcl_get_error_string().str;
  rcl_reset_error();
}

TEST_F(TestActionClientFixture, test_configure_feedback_subscription_filter_goal_id_add)
{
  uint8_t goal_id[UUID_SIZE];
  for (size_t i = 0; i < UUID_SIZE; ++i) {
    goal_id[i] = static_cast<uint8_t>(i);
  }

  rcl_ret_t ret = rcl_action_client_configure_feedback_subscription_filter_add_goal_id(
    &this->action_client, goal_id, UUID_SIZE);

  // If rmw implementation supports content filter, the function should succeed. Otherwise,
  // it should return RCL_RET_UNSUPPORTED.
  if (rcl_subscription_is_cft_supported(&this->action_client.impl->feedback_subscription)) {
    EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
    rcl_reset_error();
  } else {
    EXPECT_EQ(RCL_RET_UNSUPPORTED, ret) << rcl_get_error_string().str;
    rcl_reset_error();
  }
}

TEST_F(TestActionClientFixture, test_configure_feedback_subscription_filter_goal_id_remove)
{
  uint8_t goal_id[UUID_SIZE];
  for (size_t i = 0; i < UUID_SIZE; ++i) {
    goal_id[i] = static_cast<uint8_t>(i);
  }

  rcl_ret_t ret = rcl_action_client_configure_feedback_subscription_filter_remove_goal_id(
    &this->action_client, goal_id, UUID_SIZE);
  // If rmw implementation supports content filter, the function should succeed. Otherwise,
  // it should return RCL_RET_UNSUPPORTED.
  if (rcl_subscription_is_cft_supported(&this->action_client.impl->feedback_subscription)) {
    EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
    rcl_reset_error();
  } else {
    EXPECT_EQ(RCL_RET_UNSUPPORTED, ret) << rcl_get_error_string().str;
    rcl_reset_error();
  }
}

TEST_F(
  TestActionClientFixture, test_configure_feedback_subscription_filter_goal_id_reach_limitation)
{
  // Skip the test if content filter isn't supported.
  if (!rcl_subscription_is_cft_supported(&this->action_client.impl->feedback_subscription)) {
    GTEST_SKIP() << "RMW implementation does not support content filter.";
  }

  // Skip the test if the RMW implementation is ConnextDDS.
  // ConnextDDS has restrictions on the length of content filter expressions. Please refer to
  // the definition of RMW_CONNEXT_CONTENTFILTER_PROPERTY_MAX_LENGTH. The current default value
  // is 1024, which cannot support setting 6 goal IDs. So the test will be skipped for ConnextDDS
  // to avoid failure. If the default value is increased in the future, this test can be enabled
  // for ConnextDDS as well.
  if (strcmp(rmw_get_implementation_identifier(), "rmw_connextdds") == 0) {
    GTEST_SKIP() << "RMW implementation is ConnextDDS.";
  }

  // A maximum of 6 goal IDs are supported. Configuring a 7th goal ID will exceed the content
  // filter's maximum limit of 100 parameters. An error should be returned.
  constexpr uint8_t MAX_SUPPORTED_GOAL_IDS = 6;
  constexpr uint8_t num_goal_ids_exceeding_limit = MAX_SUPPORTED_GOAL_IDS + 1;
  uint8_t goal_id_base[UUID_SIZE] = {0};
  for (size_t i = 0; i < num_goal_ids_exceeding_limit; ++i) {
    goal_id_base[UUID_SIZE - 1] = static_cast<uint8_t>(i);
    rcl_ret_t ret = rcl_action_client_configure_feedback_subscription_filter_add_goal_id(
      &this->action_client, goal_id_base, UUID_SIZE);
    if (i < MAX_SUPPORTED_GOAL_IDS) {
      EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
      rcl_reset_error();
      EXPECT_EQ(action_client.impl->disable_feedback_sub_cft, false);
    } else {
      EXPECT_EQ(RCL_RET_ERROR, ret) << rcl_get_error_string().str;
      rcl_reset_error();
      // The content filter should be disabled since the maximum number of content filter
      // parameters has been reached.
      EXPECT_EQ(action_client.impl->disable_feedback_sub_cft, true);
    }
  }
}
