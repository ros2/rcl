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
#include "rcl_interfaces/msg/log.h"
#include "rcl_logging_interface/rcl_logging_interface.h"
#include "rcl/rcl.h"
#include "rcutils/allocator.h"
#include "rcutils/error_handling.h"
#include "rcutils/logging_macros.h"
#include "rcutils/shared_library.h"
#include "rcutils/types/hash_map.h"
#include "rmw/error_handling.h"
#include "rmw/rmw.h"
#include "../mocking_utils/patch.hpp"

// Looks a function up in the library that defines it.
// A pointer to the function taken in this executable can resolve to an entry that the mocks
// patch too, in which case calling it from within a mock would recurse.
template<typename FunctionT>
FunctionT * get_real_function(const char * library_name, const char * function_name)
{
  char library_path[256];
  auto library = rcutils_get_zero_initialized_shared_library();
  if (
    RCUTILS_RET_OK != rcutils_get_platform_library_name(
      library_name, library_path, sizeof(library_path), false) ||
    RCUTILS_RET_OK != rcutils_load_shared_library(
      &library, library_path, rcutils_get_default_allocator()))
  {
    rcutils_reset_error();
    return nullptr;
  }
  auto * function = reinterpret_cast<FunctionT *>(rcutils_get_symbol(&library, function_name));
  // The library stays loaded, since rcl depends on it.
  if (RCUTILS_RET_OK != rcutils_unload_shared_library(&library)) {
    function = nullptr;
  }
  rcutils_reset_error();
  return function;
}

#define REAL_FUNCTION(library_name, function) \
  get_real_function<decltype(function)>(library_name, #function)

enum class CleanupFailure {RmwDestroy, TypeCacheUnregister};
enum class CleanupScope {Publisher, Rosout, Logging};

class TestRosoutCleanupError : public ::testing::TestWithParam<CleanupFailure>
{
protected:
  void SetUp() override
  {
    ASSERT_NE(nullptr, real_destroy_publisher_);
    ASSERT_NE(nullptr, real_hash_map_set_);
    ASSERT_NE(nullptr, real_external_shutdown_);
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
    // A second user of the Log type keeps its type-cache entry alive, so releasing the
    // rosout publisher updates the entry through rcutils instead of removing it.
    auto publisher_options = rcl_publisher_get_default_options();
    ASSERT_EQ(RCL_RET_OK,
      rcl_publisher_init(
        &type_user_, &node_,
        rosidl_typesupport_c__get_message_type_support_handle__rcl_interfaces__msg__Log(),
        "type_user", &publisher_options));
  }

  void TearDown() override
  {
    if (node_.impl) {
      if (rcl_logging_rosout_enabled() && options_.enable_rosout) {
        EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini_publisher_for_node(&node_));
      }
      if (type_user_.impl) {
        EXPECT_EQ(RCL_RET_OK, rcl_publisher_fini(&type_user_, &node_));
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
    // Only functions that rcl imports are patched: calls within rcl cannot be intercepted
    // on Windows.
    if (GetParam() == CleanupFailure::TypeCacheUnregister) {
      auto destroy_mock = mocking_utils::patch(
        "lib:rcl", rmw_destroy_publisher,
        [&](auto * node, auto * publisher) {
          ++destroyed_publishers_;
          return real_destroy_publisher_(node, publisher);
        });
      // While releasing a publisher, rcl only sets a hash map entry to update the type cache.
      auto mock = mocking_utils::patch(
        "lib:rcl", rcutils_hash_map_set,
        [&](auto * map, auto * key, auto * value) {
          injected = true;
          EXPECT_EQ(RCUTILS_RET_OK, real_hash_map_set_(map, key, value));
          return RCUTILS_RET_ERROR;
        });
      ASSERT_EQ(RCL_RET_ERROR, finalize());
      EXPECT_NE(std::string::npos,
        std::string(rcl_get_error_string().str).find("Failed to update type info"));
    } else {
      auto mock = mocking_utils::patch(
        "lib:rcl", rmw_destroy_publisher,
        [&](auto * node, auto * publisher) {
          injected = true;
          ++destroyed_publishers_;
          EXPECT_EQ(RMW_RET_OK, real_destroy_publisher_(node, publisher));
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

    int shutdown_calls = 0;
    {
      auto backend_mock = mocking_utils::patch(
        "lib:rcl", rcl_logging_external_shutdown,
        [&]() {
          ++shutdown_calls;
          auto status = real_external_shutdown_();
          if (backend_failure) {
            RCL_SET_ERROR_MSG("Injected external shutdown failure");
            return RCL_LOGGING_RET_ERROR;
          }
          return status;
        });
      ASSERT_NO_FATAL_FAILURE(FinalizeWithError(CleanupScope::Logging));
      EXPECT_EQ(2, destroyed_publishers_);
      EXPECT_EQ(1, shutdown_calls);
    }

    // Reconfiguration must work without retrying the failed shutdown.
    auto allocator = rcl_get_default_allocator();
    ASSERT_EQ(RCL_RET_OK, rcl_logging_configure(&context_.global_arguments, &allocator));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_init_publisher_for_node(&node_));
    ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "child"));
    EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "child"));
  }

  // An invalid node makes rcl_publisher_fini() fail before it releases anything.
  rcl_ret_t FinalizeWithInvalidNode(bool global)
  {
    auto * impl = node_.impl;
    node_.impl = nullptr;
    auto ret = global ? rcl_logging_rosout_fini() :
      rcl_logging_rosout_fini_publisher_for_node(&node_);
    node_.impl = impl;
    return ret;
  }

  decltype(rmw_destroy_publisher) * real_destroy_publisher_ =
    REAL_FUNCTION("rmw_implementation", rmw_destroy_publisher);
  decltype(rcutils_hash_map_set) * real_hash_map_set_ =
    REAL_FUNCTION("rcutils", rcutils_hash_map_set);
  decltype(rcl_logging_external_shutdown) * real_external_shutdown_ =
    REAL_FUNCTION(RCL_LOGGING_IMPL_NAME, rcl_logging_external_shutdown);
  rcl_node_options_t options_ = rcl_node_get_default_options();
  bool logging_cleanup_required_ = false;
  int destroyed_publishers_ = 0;
  rcl_publisher_t type_user_ = rcl_get_zero_initialized_publisher();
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
  int other_finalized = 0;
  {
    auto mock = mocking_utils::patch(
      "lib:rcl", rmw_destroy_publisher,
      [&](auto * node, auto * publisher) {
        ++other_finalized;
        return real_destroy_publisher_(node, publisher);
      });
    EXPECT_EQ(RCL_RET_NODE_INVALID, FinalizeWithInvalidNode(true));
    rcl_reset_error();
    EXPECT_EQ(1, other_finalized);
  }
  EXPECT_EQ(RCL_RET_NOT_FOUND,
    rcl_logging_rosout_add_sublogger(rcl_node_get_logger_name(&other), "removed"));
  rcl_reset_error();
  const char * logger = rcl_node_get_logger_name(&node_);
  ASSERT_EQ(RCL_RET_OK, rcl_logging_rosout_add_sublogger(logger, "still_alive"));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_remove_sublogger(logger, "still_alive"));
  EXPECT_EQ(RCL_RET_OK, rcl_logging_rosout_fini());
}

TEST_P(TestRosoutCleanupError, error_before_release_preserves_publisher)
{
  for (bool global : {false, true}) {
    // Cleanup for a single node rejects the node before it reaches the publisher.
    EXPECT_EQ(global ? RCL_RET_NODE_INVALID : RCL_RET_ERROR, FinalizeWithInvalidNode(global));
    rcl_reset_error();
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
