// Copyright 2023 Open Source Robotics Foundation, Inc.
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

#ifndef RCL__NODE_IMPL_H_
#define RCL__NODE_IMPL_H_

#include "rcl/guard_condition.h"
#include "rcl/node_options.h"
#include "rcl/node.h"
#include "rcl/service.h"
#include "rcl/types.h"
#include "rcl/visibility_control.h"
#include "rcutils/types/hash_map.h"
#include "rmw/types.h"
#include "rosidl_runtime_c/type_hash.h"
#include "type_description_interfaces/msg/type_description.h"
#include "type_description_interfaces/msg/type_source.h"

#ifdef __cplusplus
extern "C"
{
#endif

/// Lock guarding registered_types_by_type_hash, defined in node_type_cache.c.
typedef struct rcl_node_type_cache_lock_s rcl_node_type_cache_lock_t;

struct rcl_node_impl_s
{
  rcl_node_options_t options;
  rmw_node_t * rmw_node_handle;
  rcl_guard_condition_t * graph_guard_condition;
  const char * logger_name;
  const char * fq_name;
  rcutils_hash_map_t registered_types_by_type_hash;
  rcl_node_type_cache_lock_t * registered_types_lock;
};

/// Copy type information out of the node's type cache.
/**
 * Unlike rcl_node_type_cache_get_type_info(), the copy is made while holding
 * the type cache lock, so it is safe against the type being unregistered
 * concurrently from another thread.
 *
 * \param[in] node the handle to the node whose type cache should be queried
 * \param[in] type_hash type hash
 * \param[out] type_description initialized message the type description is copied into
 * \param[out] type_sources initialized sequence the type sources are copied into,
 *   or NULL to skip copying the type sources
 * \return #RCL_RET_OK if the type information was copied, or
 * \return #RCL_RET_INVALID_ARGUMENT if any arguments are invalid, or
 * \return #RCL_RET_NODE_INVALID if the given `node` is invalid, or
 * \return #RCL_RET_NOT_INIT if node's type cache has not been initialized, or
 * \return #RCL_RET_BAD_ALLOC if copying the type information failed, or
 * \return #RCL_RET_ERROR if the type is not registered.
 */
RCL_LOCAL
rcl_ret_t rcl_node_type_cache_copy_type_info(
  const rcl_node_t * node,
  const rosidl_type_hash_t * type_hash,
  type_description_interfaces__msg__TypeDescription * type_description,
  type_description_interfaces__msg__TypeSource__Sequence * type_sources);

#ifdef __cplusplus
}
#endif

#endif  // RCL__NODE_IMPL_H_
