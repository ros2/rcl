// Copyright 2026 NVIDIA CORPORATION & AFFILIATES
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

#include <string>
#include <tuple>

#include "osrf_testing_tools_cpp/scope_exit.hpp"
#include "rcl/error_handling.h"
#include "rcl/logging.h"
#include "rcl/logging_rosout.h"
#include "rcl/rcl.h"

class TestLoggingRosoutDuplicates
  : public ::testing::Test, public ::testing::WithParamInterface<std::tuple<bool, bool>>
{
protected:
  void SetUp() override
  {
    auto allocator = rcl_get_default_allocator();
    auto init_options = rcl_get_zero_initialized_init_options();
    ASSERT_EQ(RCL_RET_OK, rcl_init_options_init(&init_options, allocator));
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      EXPECT_EQ(RCL_RET_OK, rcl_init_options_fini(&init_options));
    });
    const char * argv[] = {"--ros-args", "--disable-rosout-logs"};
    const auto ret = std::get<0>(GetParam()) ?
      rcl_init(0, nullptr, &init_options, &context_) :
      rcl_init(2, argv, &init_options, &context_);
    ASSERT_EQ(RCL_RET_OK, ret);
    // Configuration can initialize some logging resources before returning an error.
    logging_cleanup_required_ = true;
    ASSERT_EQ(RCL_RET_OK, rcl_logging_configure(&context_.global_arguments, &allocator));
    options_.enable_rosout = std::get<1>(GetParam());
    ASSERT_EQ(RCL_RET_OK,
      rcl_node_init(&owner_, "duplicate", "/rosout_test", &context_, &options_));
    if (rcl_logging_rosout_enabled() && options_.enable_rosout) {
      ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&owner_));
    }
    ASSERT_EQ(
      RCL_RET_OK, rcl_node_init(&duplicate_, "duplicate", "/rosout_test", &context_, &options_));
    if (rcl_logging_rosout_enabled() && options_.enable_rosout) {
      ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&duplicate_));
    } else {
      GTEST_SKIP() << "Rosout is disabled";
    }
  }

  void TearDown() override
  {
    for (auto * node : {&duplicate_, &owner_}) {
      if (node->impl) {
        if (rcl_logging_rosout_enabled() && options_.enable_rosout) {
          EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(node));
        }
        EXPECT_EQ(RCL_RET_OK, rcl_node_fini(node));
      }
    }
    if (context_.impl) {
      if (rcl_context_is_valid(&context_)) {
        EXPECT_EQ(RCL_RET_OK, rcl_shutdown(&context_));
      }
      EXPECT_EQ(RCL_RET_OK, rcl_context_fini(&context_));
    }
    if (logging_cleanup_required_) {
      EXPECT_EQ(RCL_RET_OK, rcl_logging_fini());
    }
  }

  bool logging_cleanup_required_ = false;
  rcl_node_options_t options_ = rcl_node_get_default_options();
  rcl_context_t context_ = rcl_get_zero_initialized_context();
  rcl_node_t owner_ = rcl_get_zero_initialized_node();
  rcl_node_t duplicate_ = rcl_get_zero_initialized_node();
};

TEST_P(TestLoggingRosoutDuplicates, duplicate_destroyed_first_preserves_owner)
{
  const char * logger = rcl_node_get_logger_name(&owner_);
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "existing_child"));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&duplicate_));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "existing_child"));
  // A child logger can only be registered while the owning publisher remains registered.
  const auto ret = rcl_logging_rosout_add_sublogger(logger, "after_duplicate");
  EXPECT_EQ(RCL_RET_OK, ret) << rcl_get_error_string().str;
  if (ret == RCL_RET_OK) {
    EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "after_duplicate"));
  } else {
    rcl_reset_error();
  }
}

TEST_P(TestLoggingRosoutDuplicates, owner_destroyed_first_removes_publisher)
{
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&owner_));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&duplicate_));
  EXPECT_EQ(RCL_RET_NOT_FOUND,
    rcl_logging_rosout_add_sublogger(rcl_node_get_logger_name(&duplicate_), "after_owner"));
  rcl_reset_error();
}

TEST_P(TestLoggingRosoutDuplicates, owner_cleanup_releases_sublogger_metadata)
{
  const char * logger = rcl_node_get_logger_name(&owner_);
  const std::string child = std::string(logger) + ".child";
  for (size_t i = 0; i < 8; ++i) {
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(child.c_str(), "grandchild"));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&owner_));
    // Reusing names must not overwrite metadata retained from the previous publisher.
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&owner_));
  }
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "child"));
  EXPECT_EQ(RCL_RET_NOT_FOUND, rcl_logging_rosout_remove_sublogger(logger, "child"));
  rcl_reset_error();
}

TEST_P(TestLoggingRosoutDuplicates, global_cleanup_releases_sublogger_metadata)
{
  const char * logger = rcl_node_get_logger_name(&owner_);
  const std::string child = std::string(logger) + ".child";
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(child.c_str(), "grandchild"));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_fini());
}

TEST_P(TestLoggingRosoutDuplicates, owner_cleanup_preserves_other_node_subloggers)
{
  auto other = rcl_get_zero_initialized_node();
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    if (other.impl) {
      EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&other));
      EXPECT_EQ(RCL_RET_OK, rcl_node_fini(&other));
    }
  });
  auto options = rcl_node_get_default_options();
  ASSERT_EQ(RCL_RET_OK, rcl_node_init(&other, "other", "/rosout_test", &context_, &options));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&other));
  const char * other_logger = rcl_node_get_logger_name(&other);
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(other_logger, "child"));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&owner_));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(other_logger, "child"));
}

INSTANTIATE_TEST_SUITE_P(
  RosoutOptions, TestLoggingRosoutDuplicates,
  ::testing::Combine(::testing::Bool(), ::testing::Bool()));
