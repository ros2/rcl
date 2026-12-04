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

#include "osrf_testing_tools_cpp/scope_exit.hpp"
#include "rcl/error_handling.h"
#include "rcl/logging.h"
#include "rcl/logging_rosout.h"
#include "rcl/node_type_cache.h"
#include "rcl_logging_interface/rcl_logging_interface.h"
#include "rcl/rcl.h"
#include "rcutils/logging_macros.h"
#include "rmw/error_handling.h"
#include "rmw/rmw.h"
#include "../mocking_utils/patch.hpp"

enum class CleanupFailure {RmwDestroy, TypeCacheUnregister};
enum class CleanupScope {Publisher, Rosout, Logging};

class TestRosoutCleanupError : public ::testing::TestWithParam<CleanupFailure>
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
    ASSERT_EQ(RCL_RET_OK, rcl_init(0, nullptr, &init_options, &context_));
    logging_cleanup_required_ = true;
    ASSERT_EQ(RCL_RET_OK, rcl_logging_configure(&context_.global_arguments, &allocator));
    ASSERT_EQ(RCL_RET_OK,
      rcl_node_init(&node_, "cleanup_error", "/rosout_test", &context_, &options_));
    if (rcl_logging_rosout_enabled() && options_.enable_rosout) {
      ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&node_));
    } else {
      GTEST_SKIP() << "Rosout is disabled";
    }
  }

  void TearDown() override
  {
    if (node_.impl) {
      if (rcl_logging_rosout_enabled() && options_.enable_rosout) {
        EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&node_));
      }
      EXPECT_EQ(RCL_RET_OK, rcl_node_fini(&node_));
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

  void FinalizeWithError(CleanupScope scope = CleanupScope::Publisher)
  {
    auto finalize = [&] {
        if (scope == CleanupScope::Logging) {
          return rcl_logging_fini();
        }
        return scope == CleanupScope::Rosout ? rcl_logging_rosout_fini() :
               rcl_logging_rosout_fini_publisher_for_node(&node_);
      };
    bool injected = false;
    if (GetParam() == CleanupFailure::TypeCacheUnregister) {
      auto mock = mocking_utils::patch(
        "lib:rcl", rcl_node_type_cache_unregister_type,
        [&](auto && ...) {
          injected = true;
          RCL_SET_ERROR_MSG("Injected type-cache unregister failure");
          return RCL_RET_ERROR;
        });
      ASSERT_EQ(RCL_RET_ERROR, finalize());
      EXPECT_NE(std::string::npos,
        std::string(rcl_get_error_string().str).find("Injected type-cache unregister failure"));
    } else {
      // Keep an unpatched function pointer to release the real middleware resource.
      auto original_destroy = &rmw_destroy_publisher;
      auto mock = mocking_utils::patch(
        "lib:rcl", rmw_destroy_publisher,
        [&](auto * node, auto * publisher) {
          injected = true;
          EXPECT_EQ(RMW_RET_OK, original_destroy(node, publisher));
          RMW_SET_ERROR_MSG("Injected post-destruction middleware failure");
          return RMW_RET_ERROR;
        });
      ASSERT_EQ(RCL_RET_ERROR, finalize());
      EXPECT_NE(std::string::npos,
        std::string(rcl_get_error_string().str).find(
        "Injected post-destruction middleware failure"));
    }
    rcl_reset_error();
    ASSERT_TRUE(injected);
  }

  void CheckGlobalShutdown(bool backend_failure)
  {
    auto other = rcl_get_zero_initialized_node();
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      if (other.impl) {
        EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&other));
        EXPECT_EQ(RCL_RET_OK, rcl_node_fini(&other));
      }
    });
    ASSERT_EQ(RCL_RET_OK, rcl_node_init(&other, "other", "/rosout_test", &context_, &options_));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&other));
    const char * logger = rcl_node_get_logger_name(&node_);
    const std::string child = std::string(logger) + ".child";
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(child.c_str(), "grandchild"));

    auto original_fini = &rcl_publisher_fini;
    auto original_shutdown = &rcl_logging_external_shutdown;
    int finalized = 0;
    int shutdown_calls = 0;
    {
      auto publisher_mock = mocking_utils::patch(
        "lib:rcl", rcl_publisher_fini,
        [&](auto * publisher, auto * node) {
          ++finalized;
          return original_fini(publisher, node);
        });
      auto backend_mock = mocking_utils::patch(
        "lib:rcl", rcl_logging_external_shutdown,
        [&]() {
          ++shutdown_calls;
          auto status = original_shutdown();
          if (backend_failure) {
            RCL_SET_ERROR_MSG("Injected external shutdown failure");
            return RCL_LOGGING_RET_ERROR;
          }
          return status;
        });
      ASSERT_NO_FATAL_FAILURE(FinalizeWithError(CleanupScope::Logging));
      EXPECT_EQ(2, finalized);
      EXPECT_EQ(1, shutdown_calls);
    }

    // Reconfiguration must work without retrying the failed shutdown.
    auto allocator = rcl_get_default_allocator();
    ASSERT_EQ(RCL_RET_OK, rcl_logging_configure(&context_.global_arguments, &allocator));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&node_));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
    EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "child"));
  }

  rcl_node_options_t options_ = rcl_node_get_default_options();
  bool logging_cleanup_required_ = false;
  rcl_context_t context_ = rcl_get_zero_initialized_context();
  rcl_node_t node_ = rcl_get_zero_initialized_node();
};

TEST_P(TestRosoutCleanupError, normal_cleanup_control)
{
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&node_));
  RCUTILS_LOG_INFO_NAMED(rcl_node_get_logger_name(&node_), "after successful cleanup");
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&node_));
}

TEST_P(TestRosoutCleanupError, retry_after_error)
{
  ASSERT_NO_FATAL_FAILURE(FinalizeWithError());
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&node_));
}

TEST_P(TestRosoutCleanupError, log_after_error)
{
  const char * logger = rcl_node_get_logger_name(&node_);
  const std::string child = std::string(logger) + ".child";
  const std::string grandchild = child + ".grandchild";
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(child.c_str(), "grandchild"));
  ASSERT_NO_FATAL_FAILURE(FinalizeWithError());
  RCUTILS_LOG_INFO_NAMED(logger, "after failed cleanup");
  RCUTILS_LOG_INFO_NAMED(child.c_str(), "after failed cleanup");
  RCUTILS_LOG_INFO_NAMED(grandchild.c_str(), "after failed cleanup");
  EXPECT_EQ(RCL_RET_NOT_FOUND, rcl_logging_rosout_add_sublogger(child.c_str(), "after_error"));
  rcl_reset_error();
}

TEST_P(TestRosoutCleanupError, global_shutdown_after_error)
{
  ASSERT_NO_FATAL_FAILURE(FinalizeWithError());
  EXPECT_EQ(RCL_RET_OK, rcl_logging_fini());
}

TEST_P(TestRosoutCleanupError, global_cleanup_reports_error)
{
  auto other = rcl_get_zero_initialized_node();
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    if (other.impl) {
      EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&other));
      EXPECT_EQ(RCL_RET_OK, rcl_node_fini(&other));
    }
  });
  ASSERT_EQ(RCL_RET_OK, rcl_node_init(&other, "other", "/rosout_test", &context_, &options_));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&other));
  ASSERT_NO_FATAL_FAILURE(FinalizeWithError(CleanupScope::Rosout));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini());
}

TEST_P(TestRosoutCleanupError, global_shutdown_completes_after_error)
{
  ASSERT_NO_FATAL_FAILURE(CheckGlobalShutdown(false));
}

TEST_P(TestRosoutCleanupError, global_shutdown_preserves_first_error)
{
  ASSERT_NO_FATAL_FAILURE(CheckGlobalShutdown(true));
}

TEST_P(TestRosoutCleanupError, global_cleanup_preserves_live_publisher_and_cleans_others)
{
  auto other = rcl_get_zero_initialized_node();
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    if (other.impl) {
      EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&other));
      EXPECT_EQ(RCL_RET_OK, rcl_node_fini(&other));
    }
  });
  ASSERT_EQ(RCL_RET_OK, rcl_node_init(&other, "other", "/rosout_test", &context_, &options_));
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&other));
  auto original_fini = &rcl_publisher_fini;
  int other_finalized = 0;
  rcl_node_t * failed_node = nullptr;
  {
    auto mock = mocking_utils::patch(
      "lib:rcl", rcl_publisher_fini,
      [&](auto * publisher, auto * node) {
        if (!failed_node) {
          failed_node = node;
        }
        if (node == failed_node) {
          RCL_SET_ERROR_MSG("Injected failure before release");
          return RCL_RET_ERROR;
        }
        ++other_finalized;
        return original_fini(publisher, node);
      });
    EXPECT_EQ(RCL_RET_ERROR, rcl_logging_rosout_fini());
    rcl_reset_error();
    EXPECT_EQ(1, other_finalized);
  }
  ASSERT_NE(nullptr, failed_node);
  const char * logger = rcl_node_get_logger_name(failed_node);
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "still_alive"));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "still_alive"));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini());
}

TEST_P(TestRosoutCleanupError, error_before_release_preserves_publisher)
{
  for (bool global : {false, true}) {
    {
      auto mock = mocking_utils::patch_and_return("lib:rcl", rcl_publisher_fini, RCL_RET_ERROR);
      EXPECT_EQ(RCL_RET_ERROR, global ? rcl_logging_rosout_fini() :
        rcl_logging_rosout_fini_publisher_for_node(&node_));
      rcl_reset_error();
    }
    const char * logger = rcl_node_get_logger_name(&node_);
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "still_alive"));
    EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "still_alive"));
  }
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&node_));
}

INSTANTIATE_TEST_SUITE_P(
  CleanupFailures, TestRosoutCleanupError,
  ::testing::Values(CleanupFailure::RmwDestroy, CleanupFailure::TypeCacheUnregister),
  [](const ::testing::TestParamInfo<CleanupFailure> & info) {
    return info.param == CleanupFailure::RmwDestroy ? "RmwDestroy" : "TypeCacheUnregister";
  });
