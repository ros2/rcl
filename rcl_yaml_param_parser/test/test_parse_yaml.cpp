// Copyright 2018 Apex.AI, Inc.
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

#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "osrf_testing_tools_cpp/scope_exit.hpp"

#include "rcl_yaml_param_parser/parser.h"

#include "rcutils/allocator.h"
#include "rcutils/error_handling.h"
#include "rcutils/filesystem.h"

static char cur_dir[1024];

TEST(test_parser, correct_syntax) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "correct_config.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;

  // Parse correct_config.yaml as expected
  bool res = rcl_parse_yaml_file(path, params_hdl);
  ASSERT_TRUE(res) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });

  char * another_path = rcutils_join_path(test_path, "overlay.yaml", allocator);
  ASSERT_TRUE(NULL != another_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(another_path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(another_path)) << "No test YAML file found at " << another_path;

  // Parse overlay.yaml using the same params_hdl, expect them to merge nicely
  res = rcl_parse_yaml_file(another_path, params_hdl);
  ASSERT_TRUE(res) << rcutils_get_error_string().str;

  rcl_params_t * copy_of_params_hdl = rcl_yaml_node_struct_copy(params_hdl);
  ASSERT_TRUE(NULL != copy_of_params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(copy_of_params_hdl);
  });

  rcl_params_t * params_hdl_set[] = {params_hdl, copy_of_params_hdl};
  for (rcl_params_t * params : params_hdl_set) {
    rcl_variant_t * param_value = rcl_yaml_node_struct_get("lidar_ns/lidar_2", "is_back", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    // Assigning to local to avoid clang analysis warning "Forming reference to null pointer"
    bool bool_value = *param_value->bool_value;
    EXPECT_TRUE(bool_value);
    res = rcl_parse_yaml_value("lidar_ns/lidar_2", "is_back", "false", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    bool_value = *param_value->bool_value;
    EXPECT_FALSE(bool_value);

    param_value = rcl_yaml_node_struct_get("lidar_ns/lidar_2", "id", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    // Make sure that we can correctly parse bigger than LONG_MAX = 2147483647 values
    EXPECT_EQ(992147483647, *param_value->integer_value);
    res = rcl_parse_yaml_value("lidar_ns/lidar_2", "id", "12", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(12, *param_value->integer_value);

    param_value = rcl_yaml_node_struct_get("camera", "loc", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("back", param_value->string_value);
    res = rcl_parse_yaml_value("camera", "loc", "front", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("front", param_value->string_value);

    param_value = rcl_yaml_node_struct_get("camera", "cam_spec.angle", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(2.34, *param_value->double_value);
    res = rcl_parse_yaml_value("camera", "cam_spec.angle", "2.2", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(2.2, *param_value->double_value);

    param_value = rcl_yaml_node_struct_get("intel", "num_cores", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(12, *param_value->integer_value);
    res = rcl_parse_yaml_value("intel", "num_cores", "8", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(8, *param_value->integer_value);

    param_value = rcl_yaml_node_struct_get("intel", "arch", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("x86_64", param_value->string_value);
    res = rcl_parse_yaml_value("intel", "arch", "x86", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("x86", param_value->string_value);

    param_value = rcl_yaml_node_struct_get("new_camera_ns/new_camera1", "is_cam_on", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_array_value);
    ASSERT_EQ(6U, param_value->bool_array_value->size);
    EXPECT_TRUE(param_value->bool_array_value->values[0]);
    EXPECT_TRUE(param_value->bool_array_value->values[1]);
    EXPECT_FALSE(param_value->bool_array_value->values[2]);
    EXPECT_TRUE(param_value->bool_array_value->values[3]);
    EXPECT_FALSE(param_value->bool_array_value->values[4]);
    EXPECT_FALSE(param_value->bool_array_value->values[5]);
    res = rcl_parse_yaml_value("new_camera_ns/new_camera1", "is_cam_on", "[false, true]", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_array_value);
    ASSERT_EQ(2U, param_value->bool_array_value->size);
    EXPECT_FALSE(param_value->bool_array_value->values[0]);
    EXPECT_TRUE(param_value->bool_array_value->values[1]);

    param_value = rcl_yaml_node_struct_get("lidar_ns/lidar_1", "ports", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_array_value);
    ASSERT_EQ(3U, param_value->integer_array_value->size);
    EXPECT_EQ(2438, param_value->integer_array_value->values[0]);
    EXPECT_EQ(2439, param_value->integer_array_value->values[1]);
    EXPECT_EQ(2440, param_value->integer_array_value->values[2]);
    res = rcl_parse_yaml_value("lidar_ns/lidar_1", "ports", "[8080]", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_array_value);
    ASSERT_EQ(1U, param_value->integer_array_value->size);
    EXPECT_EQ(8080, param_value->integer_array_value->values[0]);

    param_value = rcl_yaml_node_struct_get(
      "lidar_ns/lidar_1", "driver1.bk_sensor_specs", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_array_value);
    ASSERT_EQ(4U, param_value->double_array_value->size);
    EXPECT_DOUBLE_EQ(12.1, param_value->double_array_value->values[0]);
    EXPECT_DOUBLE_EQ(-2.3, param_value->double_array_value->values[1]);
    EXPECT_DOUBLE_EQ(5.2, param_value->double_array_value->values[2]);
    EXPECT_DOUBLE_EQ(9.0, param_value->double_array_value->values[3]);
    res = rcl_parse_yaml_value("lidar_ns/lidar_1", "driver1.bk_sensor_specs", "[1.0]", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_array_value);
    ASSERT_EQ(1U, param_value->double_array_value->size);
    EXPECT_DOUBLE_EQ(1.0, param_value->double_array_value->values[0]);

    param_value = rcl_yaml_node_struct_get("camera", "cam_spec.supported_brands", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_array_value);
    ASSERT_EQ(3U, param_value->string_array_value->size);
    EXPECT_STREQ("Bosch", param_value->string_array_value->data[0]);
    EXPECT_STREQ("Novatek", param_value->string_array_value->data[1]);
    EXPECT_STREQ("Mobius", param_value->string_array_value->data[2]);
    res = rcl_parse_yaml_value(
      "camera", "cam_spec.supported_brands", "[Mobius]", params);
    EXPECT_TRUE(res) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value);
    ASSERT_TRUE(NULL != param_value->string_array_value);
    ASSERT_EQ(1U, param_value->string_array_value->size);
    EXPECT_STREQ("Mobius", param_value->string_array_value->data[0]);

    param_value = rcl_yaml_node_struct_get("string_tag", "string_bool", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("yes", param_value->string_value);
    param_value = rcl_yaml_node_struct_get("string_tag", "string_int", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("1234", param_value->string_value);
    param_value = rcl_yaml_node_struct_get("string_tag", "string_double", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("12.34", param_value->string_value);

    param_value = rcl_yaml_node_struct_get("bool_tag", "bool_true", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_TRUE(*param_value->bool_value);
    param_value = rcl_yaml_node_struct_get("bool_tag", "bool_yes", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_TRUE(*param_value->bool_value);
    param_value = rcl_yaml_node_struct_get("bool_tag", "bool_on", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_TRUE(*param_value->bool_value);
    param_value = rcl_yaml_node_struct_get("bool_tag", "bool_false", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_FALSE(*param_value->bool_value);
    param_value = rcl_yaml_node_struct_get("bool_tag", "bool_no", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_FALSE(*param_value->bool_value);
    param_value = rcl_yaml_node_struct_get("bool_tag", "bool_off", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_FALSE(*param_value->bool_value);

    param_value = rcl_yaml_node_struct_get("int_tag", "int_pos", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(10, *param_value->integer_value);
    param_value = rcl_yaml_node_struct_get("int_tag", "int_zero", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(0, *param_value->integer_value);
    param_value = rcl_yaml_node_struct_get("int_tag", "int_neg", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(-10, *param_value->integer_value);

    param_value = rcl_yaml_node_struct_get("float_tag", "float_pos", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(1.1, *param_value->double_value);
    param_value = rcl_yaml_node_struct_get("float_tag", "float_zero", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(0.0, *param_value->double_value);
    param_value = rcl_yaml_node_struct_get("float_tag", "float_neg", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(-1.122, *param_value->double_value);
    param_value = rcl_yaml_node_struct_get("float_tag", "float_nan", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_TRUE(std::isnan(*param_value->double_value));
    param_value = rcl_yaml_node_struct_get("float_tag", "float_inf", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(INFINITY, *param_value->double_value);
    param_value = rcl_yaml_node_struct_get("float_tag", "float_infn", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(INFINITY, *param_value->double_value);
    param_value = rcl_yaml_node_struct_get("float_tag", "float_infp", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(-INFINITY, *param_value->double_value);

    param_value = rcl_yaml_node_struct_get("seq_tag", "seq_string", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_array_value);
    ASSERT_EQ(4U, param_value->string_array_value->size);
    EXPECT_STREQ("ab", param_value->string_array_value->data[0]);
    EXPECT_STREQ("bc", param_value->string_array_value->data[1]);
    EXPECT_STREQ("cd", param_value->string_array_value->data[2]);
    EXPECT_STREQ("de", param_value->string_array_value->data[3]);

    param_value = rcl_yaml_node_struct_get("seq_tag", "seq_bool", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_array_value);
    ASSERT_EQ(6U, param_value->bool_array_value->size);
    EXPECT_TRUE(param_value->bool_array_value->values[0]);
    EXPECT_TRUE(param_value->bool_array_value->values[1]);
    EXPECT_TRUE(param_value->bool_array_value->values[2]);
    EXPECT_FALSE(param_value->bool_array_value->values[3]);
    EXPECT_FALSE(param_value->bool_array_value->values[4]);
    EXPECT_FALSE(param_value->bool_array_value->values[5]);

    param_value = rcl_yaml_node_struct_get("seq_tag", "seq_int", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_array_value);
    ASSERT_EQ(3U, param_value->integer_array_value->size);
    EXPECT_EQ(10, param_value->integer_array_value->values[0]);
    EXPECT_EQ(0, param_value->integer_array_value->values[1]);
    EXPECT_EQ(-10, param_value->integer_array_value->values[2]);

    param_value = rcl_yaml_node_struct_get("seq_tag", "seq_float", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_array_value);
    ASSERT_EQ(7U, param_value->double_array_value->size);
    EXPECT_DOUBLE_EQ(1.1, param_value->double_array_value->values[0]);
    EXPECT_DOUBLE_EQ(0.0, param_value->double_array_value->values[1]);
    EXPECT_DOUBLE_EQ(-1.122, param_value->double_array_value->values[2]);
    EXPECT_TRUE(std::isnan(param_value->double_array_value->values[3]));
    EXPECT_DOUBLE_EQ(INFINITY, param_value->double_array_value->values[4]);
    EXPECT_DOUBLE_EQ(INFINITY, param_value->double_array_value->values[5]);
    EXPECT_DOUBLE_EQ(-INFINITY, param_value->double_array_value->values[6]);

    param_value = rcl_yaml_node_struct_get("map_tag", "map_test.str", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("string", param_value->string_value);
    param_value = rcl_yaml_node_struct_get("map_tag", "map_test.bool", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_TRUE(*param_value->bool_value);
    param_value = rcl_yaml_node_struct_get("map_tag", "map_test.int", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(10, *param_value->integer_value);
    param_value = rcl_yaml_node_struct_get("map_tag", "map_test.float", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(1.1, *param_value->double_value);

    param_value = rcl_yaml_node_struct_get("binary_tag", "byte_array", params);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->byte_array_value);
    EXPECT_EQ(3, param_value->byte_array_value->size);
    size_t i = 0;
    for (i = 0; i < param_value->byte_array_value->size; i++) {
      EXPECT_EQ(i + 1, param_value->byte_array_value->values[i]);
    }

    rcl_yaml_node_struct_print(params);
  }
}

TEST(test_file_parser, string_array_with_quoted_number) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "string_array_with_quoted_number.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  ASSERT_TRUE(res) << rcutils_get_error_string().str;
  rcl_variant_t * param_value = rcl_yaml_node_struct_get(
    "initial_params_node", "sa2", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->string_array_value);
  ASSERT_EQ(2U, param_value->string_array_value->size);
  EXPECT_STREQ("and", param_value->string_array_value->data[0]);
  EXPECT_STREQ("7", param_value->string_array_value->data[1]);
  res = rcl_parse_yaml_value("initial_params_node", "category", "'0'", params_hdl);
  EXPECT_TRUE(res) << rcutils_get_error_string().str;
  param_value = rcl_yaml_node_struct_get("initial_params_node", "category", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->string_value);
  EXPECT_STREQ("0", param_value->string_value);
  rcl_yaml_node_struct_print(params_hdl);
}

TEST(test_file_parser, multi_ns_correct_syntax) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "multi_ns_correct.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_TRUE(res) << rcutils_get_error_string().str;
  rcl_yaml_node_struct_print(params_hdl);
}

TEST(test_file_parser, root_ns) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "root_ns.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_TRUE(res) << rcutils_get_error_string().str;
  rcl_yaml_node_struct_print(params_hdl);
  // Check that there is only one forward slash in the node's FQN.
  // (Regression test for https://github.com/ros2/rcl/pull/299).
  EXPECT_EQ(1u, params_hdl->num_nodes);
  EXPECT_STREQ("/my_node", params_hdl->node_names[0]);
}

TEST(test_file_parser, seq_map1) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "seq_map1.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

TEST(test_file_parser, seq_map2) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "seq_map2.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

TEST(test_file_parser, params_with_no_node) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "params_with_no_node.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

// Parse a file of the test directory, the caller finalizes the returned structure.
static rcl_params_t *
parse_test_file(const char * filename, bool & res)
{
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  EXPECT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  char * path = rcutils_join_path(test_path, filename, allocator);
  EXPECT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
    allocator.deallocate(path, allocator.state);
  });
  EXPECT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  EXPECT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  res = (NULL != params_hdl) && rcl_parse_yaml_file(path, params_hdl);
  return params_hdl;
}

// Test anchors and aliases (https://github.com/ros2/rcl/issues/563).
TEST(test_file_parser, alias) {
  bool res = false;
  rcl_params_t * params_hdl = parse_test_file("alias_correct.yaml", res);
  ASSERT_TRUE(NULL != params_hdl);
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  ASSERT_TRUE(res) << rcutils_get_error_string().str;
  ASSERT_EQ(4U, params_hdl->num_nodes);

  // The second node is an alias of all the parameters of the first one.
  for (const char * node_name : {"lidar_ns/lidar_1", "lidar_ns/lidar_2"}) {
    SCOPED_TRACE(node_name);
    rcl_variant_t * param_value = rcl_yaml_node_struct_get(node_name, "id", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(10, *param_value->integer_value);

    // A scalar
    for (const char * param_name : {"name", "spec"}) {
      SCOPED_TRACE(param_name);
      param_value = rcl_yaml_node_struct_get(node_name, param_name, params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->string_value);
      EXPECT_STREQ("front_lidar", param_value->string_value);
    }

    // A sequence
    for (const char * param_name : {"ports", "backup_ports"}) {
      SCOPED_TRACE(param_name);
      param_value = rcl_yaml_node_struct_get(node_name, param_name, params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->integer_array_value);
      ASSERT_EQ(3U, param_value->integer_array_value->size);
      EXPECT_EQ(2438, param_value->integer_array_value->values[0]);
      EXPECT_EQ(2439, param_value->integer_array_value->values[1]);
      EXPECT_EQ(2440, param_value->integer_array_value->values[2]);
    }

    // A mapping, the parameters are in the namespace of the key that the alias is the value of
    for (const std::string ns : {"driver.", "backup_driver."}) {
      SCOPED_TRACE(ns);
      param_value = rcl_yaml_node_struct_get(node_name, (ns + "dt").c_str(), params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->double_value);
      EXPECT_DOUBLE_EQ(0.01, *param_value->double_value);

      param_value = rcl_yaml_node_struct_get(node_name, (ns + "frames").c_str(), params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->string_array_value);
      ASSERT_EQ(2U, param_value->string_array_value->size);
      EXPECT_STREQ("lidar", param_value->string_array_value->data[0]);
      EXPECT_STREQ("base", param_value->string_array_value->data[1]);

      param_value = rcl_yaml_node_struct_get(
        node_name, (ns + "filter.enabled").c_str(), params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->bool_value);
      EXPECT_TRUE(*param_value->bool_value);
    }

    // Aliases as the elements of a sequence, after an alias of a mapping
    param_value = rcl_yaml_node_struct_get(node_name, "rates", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_array_value);
    ASSERT_EQ(4U, param_value->double_array_value->size);
    EXPECT_DOUBLE_EQ(100.0, param_value->double_array_value->values[0]);
    EXPECT_DOUBLE_EQ(10.0, param_value->double_array_value->values[1]);
    EXPECT_DOUBLE_EQ(10.0, param_value->double_array_value->values[2]);
    EXPECT_DOUBLE_EQ(100.0, param_value->double_array_value->values[3]);

    // The tag of the anchored node applies to the alias as well
    for (const char * param_name : {"tag", "tag_copy"}) {
      SCOPED_TRACE(param_name);
      param_value = rcl_yaml_node_struct_get(node_name, param_name, params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->string_value);
      EXPECT_STREQ("1234", param_value->string_value);
    }
  }
  // No parameter ends up in the namespace of an alias that comes before it.
  EXPECT_EQ(14U, params_hdl->params[0].num_params);
  EXPECT_EQ(14U, params_hdl->params[1].num_params);
  EXPECT_EQ(5U, params_hdl->params[2].num_params);
  EXPECT_EQ(5U, params_hdl->params[3].num_params);

  // The second node is an alias of the first one, which uses anchors of another node.
  for (const char * node_name : {"camera_left", "camera_right"}) {
    SCOPED_TRACE(node_name);
    rcl_variant_t * param_value = rcl_yaml_node_struct_get(node_name, "fps", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->integer_value);
    EXPECT_EQ(30, *param_value->integer_value);

    param_value = rcl_yaml_node_struct_get(node_name, "name", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->string_value);
    EXPECT_STREQ("front_lidar", param_value->string_value);

    param_value = rcl_yaml_node_struct_get(node_name, "driver.spare.dt", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->double_value);
    EXPECT_DOUBLE_EQ(0.01, *param_value->double_value);

    param_value = rcl_yaml_node_struct_get(
      node_name, "driver.spare.filter.enabled", params_hdl);
    ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
    ASSERT_TRUE(NULL != param_value->bool_value);
    EXPECT_TRUE(*param_value->bool_value);
  }
}

// An anchor can be defined again in another document of the same file.
TEST(test_file_parser, alias_same_anchor_in_documents) {
  bool res = false;
  rcl_params_t * params_hdl = parse_test_file("alias_same_anchor_in_documents.yaml", res);
  ASSERT_TRUE(NULL != params_hdl);
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  ASSERT_TRUE(res) << rcutils_get_error_string().str;

  rcl_variant_t * param_value = rcl_yaml_node_struct_get("lidar_ns/lidar_1", "spec", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->string_value);
  EXPECT_STREQ("front_lidar", param_value->string_value);

  param_value = rcl_yaml_node_struct_get("lidar_ns/lidar_2", "spec", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->string_value);
  EXPECT_STREQ("rear_lidar", param_value->string_value);
}

TEST(test_file_parser, alias_errors) {
  const std::vector<std::pair<const char *, const char *>> files = {
    {"alias_no_anchor.yaml", "Alias 'FL' at line 9 has no anchor"},
    {"alias_before_anchor.yaml", "Alias 'FL' at line 7 has no anchor"},
    {"alias_other_document.yaml", "Alias 'FL' at line 12 has no anchor"},
    {"alias_recursive.yaml", "Alias 'driver' at line 9 refers to the node it is part of"},
    {"alias_duplicate_anchor.yaml", "Anchor 'FL' at line 8 is already defined at line 7"},
    {"alias_too_large.yaml", "Aliases expand to more than"},
    {"merge_key_scalar.yaml",
      "Value of the merge key at line 9 is not a mapping or a sequence of mappings"},
  };
  for (const auto & file : files) {
    SCOPED_TRACE(file.first);
    bool res = true;
    rcl_params_t * params_hdl = parse_test_file(file.first, res);
    ASSERT_TRUE(NULL != params_hdl);
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      rcl_yaml_node_struct_fini(params_hdl);
    });
    EXPECT_FALSE(res);
    ASSERT_TRUE(rcutils_error_is_set());
    const std::string message = rcutils_get_error_string().str;
    EXPECT_NE(std::string::npos, message.find(file.second)) << message;
    rcutils_reset_error();
  }
}

// Test merge keys (https://yaml.org/type/merge.html).
TEST(test_file_parser, merge_key) {
  bool res = false;
  rcl_params_t * params_hdl = parse_test_file("merge_key_correct.yaml", res);
  ASSERT_TRUE(NULL != params_hdl);
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  ASSERT_TRUE(res) << rcutils_get_error_string().str;
  ASSERT_EQ(7U, params_hdl->num_nodes);

  auto expect_integer = [params_hdl](const char * node_name, const char * name, int64_t value)
    {
      SCOPED_TRACE(std::string(node_name) + " " + name);
      rcl_variant_t * param_value = rcl_yaml_node_struct_get(node_name, name, params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->integer_value);
      EXPECT_EQ(value, *param_value->integer_value);
    };
  auto expect_double = [params_hdl](const char * node_name, const char * name, double value)
    {
      SCOPED_TRACE(std::string(node_name) + " " + name);
      rcl_variant_t * param_value = rcl_yaml_node_struct_get(node_name, name, params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->double_value);
      EXPECT_DOUBLE_EQ(value, *param_value->double_value);
    };
  auto expect_string = [params_hdl](const char * node_name, const char * name, const char * value)
    {
      SCOPED_TRACE(std::string(node_name) + " " + name);
      rcl_variant_t * param_value = rcl_yaml_node_struct_get(node_name, name, params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->string_value);
      EXPECT_STREQ(value, param_value->string_value);
    };
  auto expect_frames = [params_hdl](const char * node_name)
    {
      SCOPED_TRACE(node_name);
      rcl_variant_t * param_value =
        rcl_yaml_node_struct_get(node_name, "driver.frames", params_hdl);
      ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
      ASSERT_TRUE(NULL != param_value->string_array_value);
      ASSERT_EQ(2U, param_value->string_array_value->size);
      EXPECT_STREQ("lidar", param_value->string_array_value->data[0]);
      EXPECT_STREQ("base", param_value->string_array_value->data[1]);
    };

  // The node that carries the anchors
  ASSERT_STREQ("lidar_ns/lidar_1", params_hdl->node_names[0]);
  expect_integer("lidar_ns/lidar_1", "id", 10);
  expect_string("lidar_ns/lidar_1", "name", "front_lidar");
  expect_double("lidar_ns/lidar_1", "driver.dt", 0.01);
  expect_double("lidar_ns/lidar_1", "driver.gain", 2.0);
  expect_frames("lidar_ns/lidar_1");
  EXPECT_EQ(5U, params_hdl->params[0].num_params);

  // Parameters that override the merged ones, the merge key being the first key
  ASSERT_STREQ("lidar_ns/lidar_2", params_hdl->node_names[1]);
  expect_integer("lidar_ns/lidar_2", "id", 11);
  expect_string("lidar_ns/lidar_2", "name", "rear_lidar");
  expect_double("lidar_ns/lidar_2", "driver.dt", 0.01);
  expect_double("lidar_ns/lidar_2", "driver.gain", 4.0);
  expect_frames("lidar_ns/lidar_2");
  EXPECT_EQ(5U, params_hdl->params[1].num_params);

  // The merge key being the last key, and a namespace that replaces the merged one as a whole
  ASSERT_STREQ("lidar_ns/lidar_3", params_hdl->node_names[2]);
  expect_integer("lidar_ns/lidar_3", "id", 12);
  expect_string("lidar_ns/lidar_3", "name", "front_lidar");
  expect_double("lidar_ns/lidar_3", "driver.dt", 0.05);
  EXPECT_EQ(3U, params_hdl->params[2].num_params);

  // A sequence of mappings, the first one overrides the next ones, and a key that is quoted
  ASSERT_STREQ("lidar_ns/lidar_4", params_hdl->node_names[3]);
  expect_integer("lidar_ns/lidar_4", "id", 13);
  expect_string("lidar_ns/lidar_4", "name", "front_lidar");
  expect_double("lidar_ns/lidar_4", "driver.dt", 0.01);
  expect_double("lidar_ns/lidar_4", "driver.gain", 2.0);
  expect_frames("lidar_ns/lidar_4");
  expect_string("lidar_ns/lidar_4", "<<", "not a merge key");
  EXPECT_EQ(6U, params_hdl->params[3].num_params);

  // A merge key above the parameters, the merged parameters are the ones of the namespace
  ASSERT_STREQ("camera", params_hdl->node_names[4]);
  expect_integer("camera", "fps", 30);
  ASSERT_STREQ("camera_ns", params_hdl->node_names[5]);
  expect_integer("camera_ns", "fps", 30);
  ASSERT_STREQ("camera_ns/camera_wide", params_hdl->node_names[6]);
  expect_integer("camera_ns/camera_wide", "fps", 15);
}

// An alias in a single value has no anchor to refer to, unless the value defines it.
TEST(test_value_parser, alias) {
  rcutils_reset_error();
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });

  EXPECT_FALSE(rcl_parse_yaml_value("node", "undefined", "*FL", params_hdl));
  ASSERT_TRUE(rcutils_error_is_set());
  const std::string message = rcutils_get_error_string().str;
  EXPECT_NE(std::string::npos, message.find("Alias 'FL' at line 1 has no anchor")) << message;
  rcutils_reset_error();

  ASSERT_TRUE(rcl_parse_yaml_value("node", "anchored", "&FL 7", params_hdl)) <<
    rcutils_get_error_string().str;
  rcl_variant_t * param_value = rcl_yaml_node_struct_get("node", "anchored", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->integer_value);
  EXPECT_EQ(7, *param_value->integer_value);

  ASSERT_TRUE(rcl_parse_yaml_value("node", "sequence", "[&FL 7, 8, *FL]", params_hdl)) <<
    rcutils_get_error_string().str;
  param_value = rcl_yaml_node_struct_get("node", "sequence", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->integer_array_value);
  ASSERT_EQ(3U, param_value->integer_array_value->size);
  EXPECT_EQ(7, param_value->integer_array_value->values[0]);
  EXPECT_EQ(8, param_value->integer_array_value->values[1]);
  EXPECT_EQ(7, param_value->integer_array_value->values[2]);
}

TEST(test_file_parser, empty_string) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "empty_string.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_TRUE(res) << rcutils_get_error_string().str;
  rcl_yaml_node_struct_print(params_hdl);
}

TEST(test_file_parser, no_value1) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "no_value1.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

TEST(test_file_parser, indented_ns) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "indented_name_space.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

// Test special float point(https://github.com/ros2/rcl/issues/555).
TEST(test_file_parser, special_float_point) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024)) << rcutils_get_error_string().str;
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "special_float.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  ASSERT_TRUE(rcutils_exists(path)) << "No test YAML file found at " << path;
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });

  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_TRUE(res) << rcutils_get_error_string().str;
  rcl_variant_t * param_value = rcl_yaml_node_struct_get("test_node", "isstring", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->string_array_value);
  EXPECT_STREQ(".nananan", param_value->string_array_value->data[1]);
  EXPECT_STREQ(".nAN", param_value->string_array_value->data[2]);
  EXPECT_STREQ(".infinf", param_value->string_array_value->data[4]);
  EXPECT_STREQ(".INf", param_value->string_array_value->data[5]);
  param_value = rcl_yaml_node_struct_get(
    "test_node", "nan_inf", params_hdl);
  ASSERT_TRUE(NULL != param_value) << rcutils_get_error_string().str;
  ASSERT_TRUE(NULL != param_value->double_array_value);
  ASSERT_EQ(7U, param_value->double_array_value->size);
  EXPECT_FALSE(std::isnan(param_value->double_array_value->values[1]));
  EXPECT_TRUE(std::isnan(param_value->double_array_value->values[2]));
  EXPECT_TRUE(std::isnan(param_value->double_array_value->values[3]));
  EXPECT_TRUE(std::isinf(param_value->double_array_value->values[4]));
  EXPECT_TRUE(std::isinf(param_value->double_array_value->values[5]));
  EXPECT_TRUE(std::isinf(param_value->double_array_value->values[6]));
}

TEST(test_file_parser, empty_name_in_ns) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024));
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "empty_name_in_ns.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  EXPECT_TRUE(rcutils_exists(path));
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

TEST(test_file_parser, wildcards) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024));
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "wildcards.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  EXPECT_TRUE(rcutils_exists(path));
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_TRUE(res) << rcutils_get_error_string().str;
}

TEST(test_file_parser, wildcards_node_slash) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024));
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  char * path = rcutils_join_path(test_path, "wildcards_node_slash.yaml", allocator);
  ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(path, allocator.state);
  });
  EXPECT_TRUE(rcutils_exists(path));
  rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
  ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    rcl_yaml_node_struct_fini(params_hdl);
  });
  bool res = rcl_parse_yaml_file(path, params_hdl);
  EXPECT_FALSE(res);
}

TEST(test_file_parser, wildcards_partial) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024));
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  const std::vector<std::string> filenames = {
    "wildcards_partial_01.yaml",
    "wildcards_partial_02.yaml",
    "wildcards_partial_03.yaml",
    "wildcards_partial_04.yaml",
    "wildcards_partial_05.yaml",
    "wildcards_partial_06.yaml",
    "wildcards_partial_07.yaml",
    "wildcards_partial_08.yaml",
    "wildcards_partial_09.yaml",
    "wildcards_partial_10.yaml",
    "wildcards_partial_11.yaml",
    "wildcards_partial_12.yaml"
  };

  for (auto & filename : filenames) {
    char * path = rcutils_join_path(test_path, filename.c_str(), allocator);
    ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      allocator.deallocate(path, allocator.state);
    });
    EXPECT_TRUE(rcutils_exists(path));
    rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
    ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      rcl_yaml_node_struct_fini(params_hdl);
    });
    bool res = rcl_parse_yaml_file(path, params_hdl);
    EXPECT_FALSE(res);
  }
}

TEST(test_file_parser, tag_incorrect_config) {
  rcutils_reset_error();
  EXPECT_TRUE(rcutils_get_cwd(cur_dir, 1024));
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  char * test_path = rcutils_join_path(cur_dir, "test", allocator);
  ASSERT_TRUE(NULL != test_path) << rcutils_get_error_string().str;
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    allocator.deallocate(test_path, allocator.state);
  });
  const std::vector<std::string> filenames = {
    "tag_incorrect_config_01.yaml",
    "tag_incorrect_config_02.yaml",
    "tag_incorrect_config_03.yaml"
  };

  for (auto & filename : filenames) {
    char * path = rcutils_join_path(test_path, filename.c_str(), allocator);
    ASSERT_TRUE(NULL != path) << rcutils_get_error_string().str;
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      allocator.deallocate(path, allocator.state);
    });
    EXPECT_TRUE(rcutils_exists(path));
    rcl_params_t * params_hdl = rcl_yaml_node_struct_init(allocator);
    ASSERT_TRUE(NULL != params_hdl) << rcutils_get_error_string().str;
    OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
    {
      rcl_yaml_node_struct_fini(params_hdl);
    });
    bool res = rcl_parse_yaml_file(path, params_hdl);
    EXPECT_FALSE(res);
    rcutils_reset_error();
  }
}

int32_t main(int32_t argc, char ** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
