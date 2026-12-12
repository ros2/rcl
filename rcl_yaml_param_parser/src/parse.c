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

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <locale.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <pthread.h>
typedef pthread_once_t once_flag;
#define ONCE_FLAG_INIT PTHREAD_ONCE_INIT
#define call_once(flag, func) pthread_once((flag), (func))
#else
#include <threads.h>
#endif

#include <yaml.h>

#include "rcutils/allocator.h"
#include "rcutils/base64.h"
#include "rcutils/error_handling.h"
#include "rcutils/format_string.h"
#include "rcutils/strdup.h"
#include "rcutils/types/rcutils_ret.h"
#include "rcutils/types/string_array.h"
#include "rcutils/types/uint8_array.h"

#include "rmw/error_handling.h"
#include "rmw/ret_types.h"
#include "rmw/validate_namespace.h"
#include "rmw/validate_node_name.h"

#include "./impl/add_to_arrays.h"
#include "./impl/parse.h"
#include "./impl/namespace.h"
#include "./impl/node_params.h"
#include "rcl_yaml_param_parser/parser.h"
#include "rcl_yaml_param_parser/visibility_control.h"

/// The tag @c !!binary for binary values. Not defined in libyaml
#define BINARY_TAG          "tag:yaml.org,2002:binary"

///
/// Check a name space whether it is valid
///
/// \param[in] namespace the namespace to check
/// \return RCUTILS_RET_OK if namespace is valid, or
/// \return RCUTILS_RET_INVALID_ARGUMENT if namespace is not valid, or
/// \return RCUTILS_RET_ERROR if an unspecified error occurred.
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_validate_namespace(const char * namespace_);

///
/// Check a node name whether it is valid
///
/// \param[in] name the node name to check
/// \return RCUTILS_RET_OK if the node name is valid, or
/// \return RCUTILS_RET_INVALID_ARGUMENT if node name is not valid, or
/// \return RCUTILS_RET_ERROR if an unspecified error occurred.
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_validate_nodename(const char * node_name);

///
/// Check a name (namespace/node_name) whether it is valid
///
/// \param name the name to check
/// \param allocator an allocator to use
/// \return RCUTILS_RET_OK if name is valid, or
/// \return RCUTILS_RET_INVALID_ARGUMENT if name is not valid, or
/// \return RCL_RET_BAD_ALLOC if an allocation failed, or
/// \return RCUTILS_RET_ERROR if an unspecified error occurred.
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_validate_name(const char * name, rcutils_allocator_t allocator);

/// Check a scalar tag whether it is valid
///
/// \param[in] tag the tag to check, include tags:
///            YAML_BOOL_TAG, YAML_STR_TAG, YAML_INT_TAG, YAML_FLOAT_TAG and
///            "tag:yaml.org,2002:binary"
///            NOTE: YAML_NULL_TAG and YAML_TIMESTAMP_TAG are not supported by ROS 2 Parameters,
///            so they are excluded.
/// \return RCUTILS_RET_OK if tag is valid, or
/// \return RCUTILS_RET_ERROR if tag is not valid or
/// \return RCUTILS_RET_INVALID_ARGUMENT if tag is NULL.
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_validate_scalar_tag(const yaml_char_t * const tag);

///
/// Get a bool value when it is valid
///
/// \param[in] value the bool value to get
/// \param[out] val_type the value type
/// \param[out] ret_val the converted value when value is valid
/// \param[in] allocator the allocator to use
/// \return RCUTILS_RET_OK if value is valid, or
/// \return RCUTILS_RET_ERROR if value is not valid
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_get_bool_value(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator);

///
/// Get a int value when it is valid
///
/// \param[in] value the int value to get
/// \param[out] val_type the value type
/// \param[out] ret_val the converted value when value is valid
/// \param[in] allocator the allocator to use
/// \return RCUTILS_RET_OK if value is valid, or
/// \return RCUTILS_RET_ERROR if value is not valid
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_get_int_value(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator);

///
/// Get a float value when it is valid
///
/// \param[in] value the float value to get
/// \param[out] val_type the value type
/// \param[out] ret_val the converted value when value is valid
/// \param[in] allocator the allocator to use
/// \return RCUTILS_RET_OK if value is valid, or
/// \return RCUTILS_RET_ERROR if value is not valid
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_get_float_value(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator);

///
/// Get a binary array when it is valid
///
/// \param[in] value a base64 encoded string
/// \param[out] val_type the value type
/// \param[out] ret_val the converted rcl_byte_array_t when value is valid
/// \param[in] allocator the allocator to use
/// \return RCUTILS_RET_OK if value is valid, or
/// \return RCUTILS_RET_ERROR if value is not valid
/// \return RCUTILS_RET_BAD_ALLOC if memory allocation fails
RCL_YAML_PARAM_PARSER_LOCAL
rcutils_ret_t
_get_binary_array(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator);

static bool
_is_null_scalar(const char * const value)
{
  return 0 == strcmp(value, "null") || 0 == strcmp(value, "Null") ||
         0 == strcmp(value, "NULL") || 0 == strcmp(value, "~");
}

///
/// Determine the type of the value and return the converted value
/// NOTE: Only canonical forms supported as of now
///
void * get_value(
  const char * const value,
  yaml_scalar_style_t style,
  const yaml_char_t * const tag,
  data_types_t * val_type,
  const rcutils_allocator_t allocator)
{
  void * ret_val = NULL;

  RCUTILS_CHECK_ARGUMENT_FOR_NULL(value, NULL);
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(val_type, NULL);
  RCUTILS_CHECK_ALLOCATOR_WITH_MSG(
    &allocator, "allocator is invalid", return NULL);

  // scalar tag is set
  if (tag != NULL) {
    /// Check for string tag
    if (strcmp(YAML_STR_TAG, (char *)tag) == 0) {
      *val_type = DATA_TYPE_STRING;
      return rcutils_strdup(value, allocator);
    }

    /// Check for bool tag
    if (strcmp(YAML_BOOL_TAG, (char *)tag) == 0) {
      if (_get_bool_value(value, val_type, &ret_val, allocator) != RCUTILS_RET_ERROR) {
        return ret_val;
      } else {
        return NULL;
      }
    }

    /// Check for int tag
    if (strcmp(YAML_INT_TAG, (char *)tag) == 0) {
      if (_get_int_value(value, val_type, &ret_val, allocator) != RCUTILS_RET_ERROR) {
        return ret_val;
      } else {
        return NULL;
      }
    }

    /// Check for float tag
    if (strcmp(YAML_FLOAT_TAG, (char *)tag) == 0) {
      if (_get_float_value(value, val_type, &ret_val, allocator) != RCUTILS_RET_ERROR) {
        return ret_val;
      } else {
        return NULL;
      }
    }

    /// Check for binary tag
    if (strcmp(BINARY_TAG, (char *)tag) == 0) {
      if (_get_binary_array(value, val_type, &ret_val, allocator) == RCUTILS_RET_OK) {
        return ret_val;
      } else {
        return NULL;
      }
    }

    /// YAML_NULL_TAG and YAML_TIMESTAMP_TAG are not supported
    return NULL;
  }

  if (style != YAML_SINGLE_QUOTED_SCALAR_STYLE &&
    style != YAML_DOUBLE_QUOTED_SCALAR_STYLE)
  {
    /// Check for bool
    if (_get_bool_value(value, val_type, &ret_val, allocator) != RCUTILS_RET_ERROR) {
      return ret_val;
    }

    /// Check for int
    if (_get_int_value(value, val_type, &ret_val, allocator) != RCUTILS_RET_ERROR) {
      return ret_val;
    }

    /// Check for float
    if (_get_float_value(value, val_type, &ret_val, allocator) != RCUTILS_RET_ERROR) {
      return ret_val;
    }
  }

  /// It is a string
  *val_type = DATA_TYPE_STRING;
  ret_val = rcutils_strdup(value, allocator);
  return ret_val;
}

///
/// Parse the value part of the <key:value> pair
///
rcutils_ret_t parse_value(
  const yaml_event_t event,
  const bool is_seq,
  const size_t node_idx,
  const size_t parameter_idx,
  data_types_t * seq_data_type,
  rcl_params_t * params_st)
{
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(seq_data_type, RCUTILS_RET_INVALID_ARGUMENT);
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(params_st, RCUTILS_RET_INVALID_ARGUMENT);

  rcutils_allocator_t allocator = params_st->allocator;
  RCUTILS_CHECK_ALLOCATOR_WITH_MSG(
    &allocator, "invalid allocator", return RCUTILS_RET_INVALID_ARGUMENT);

  if (0U == params_st->num_nodes) {
    RCUTILS_SET_ERROR_MSG("No node to update");
    return RCUTILS_RET_INVALID_ARGUMENT;
  }

  const size_t val_size = event.data.scalar.length;
  const char * value = (char *)event.data.scalar.value;
  yaml_scalar_style_t style = event.data.scalar.style;
  const yaml_char_t * const tag = event.data.scalar.tag;
  const uint32_t line_num = ((uint32_t)(event.start_mark.line) + 1U);

  RCUTILS_CHECK_FOR_NULL_WITH_MSG(
    value, "event argument has no value", return RCUTILS_RET_INVALID_ARGUMENT);

  if (style != YAML_SINGLE_QUOTED_SCALAR_STYLE &&
    style != YAML_DOUBLE_QUOTED_SCALAR_STYLE &&
    0U == val_size)
  {
    RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING("No value at line %d", line_num);
    return RCUTILS_RET_ERROR;
  }

  if (NULL == params_st->params[node_idx].parameter_values) {
    RCUTILS_SET_ERROR_MSG("Internal error: Invalid mem");
    return RCUTILS_RET_BAD_ALLOC;
  }

  rcl_variant_t * param_value = &(params_st->params[node_idx].parameter_values[parameter_idx]);

  if (tag != NULL) {
    if (RCUTILS_RET_OK != _validate_scalar_tag(tag)) {
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Unsupport tag \"%s\" at line %d", tag, line_num);
      return RCUTILS_RET_ERROR;
    }
  }

  // A plain null ("null", "Null", "NULL" or "~") says the parameter has no value. Leave it out,
  // as if the line was not there, rather than reading it as the string "null".
  if (!is_seq && NULL == tag && YAML_PLAIN_SCALAR_STYLE == style && _is_null_scalar(value)) {
    rcl_node_params_t * node_params = &(params_st->params[node_idx]);
    const bool no_value =
      NULL == param_value->bool_value && NULL == param_value->integer_value &&
      NULL == param_value->double_value && NULL == param_value->string_value &&
      NULL == param_value->byte_array_value && NULL == param_value->bool_array_value &&
      NULL == param_value->integer_array_value && NULL == param_value->double_array_value &&
      NULL == param_value->string_array_value;
    // Drop the name that was just added for this key. One that already has a value from an
    // earlier line keeps it.
    if (no_value && parameter_idx + 1U == node_params->num_params) {
      allocator.deallocate(node_params->parameter_names[parameter_idx], allocator.state);
      node_params->parameter_names[parameter_idx] = NULL;
      node_params->num_params--;
    }
    return RCUTILS_RET_OK;
  }

  data_types_t val_type;
  void * ret_val = get_value(value, style, tag, &val_type, allocator);
  if (NULL == ret_val) {
    RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
      "Error parsing value %s at line %d", value, line_num);
    return RCUTILS_RET_ERROR;
  }

  rcutils_ret_t ret = RCUTILS_RET_OK;
  switch (val_type) {
    case DATA_TYPE_UNKNOWN:
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Unknown data type of value %s at line %d\n", value, line_num);
      ret = RCUTILS_RET_ERROR;
      break;
    case DATA_TYPE_BOOL:
      if (!is_seq) {
        if (NULL != param_value->bool_value) {
          // Overwriting, deallocate original
          allocator.deallocate(param_value->bool_value, allocator.state);
        }
        param_value->bool_value = (bool *)ret_val;
      } else {
        if (DATA_TYPE_UNKNOWN == *seq_data_type) {
          *seq_data_type = val_type;
          if (NULL != param_value->bool_array_value) {
            allocator.deallocate(param_value->bool_array_value->values, allocator.state);
            allocator.deallocate(param_value->bool_array_value, allocator.state);
            param_value->bool_array_value = NULL;
          }
          param_value->bool_array_value =
            allocator.zero_allocate(1U, sizeof(rcl_bool_array_t), allocator.state);
          if (NULL == param_value->bool_array_value) {
            allocator.deallocate(ret_val, allocator.state);
            RCUTILS_SAFE_FWRITE_TO_STDERR("Error allocating mem\n");
            ret = RCUTILS_RET_BAD_ALLOC;
            break;
          }
        } else {
          if (*seq_data_type != val_type) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Sequence should be of same type. Value type 'bool' do not belong at line_num %d",
              line_num);
            allocator.deallocate(ret_val, allocator.state);
            ret = RCUTILS_RET_ERROR;
            break;
          }
        }
        ret = add_val_to_bool_arr(param_value->bool_array_value, ret_val, allocator);
        if (RCUTILS_RET_OK != ret) {
          if (NULL != ret_val) {
            allocator.deallocate(ret_val, allocator.state);
          }
        }
      }
      break;
    case DATA_TYPE_INT64:
      if (!is_seq) {
        if (NULL != param_value->integer_value) {
          // Overwriting, deallocate original
          allocator.deallocate(param_value->integer_value, allocator.state);
        }
        param_value->integer_value = (int64_t *)ret_val;
      } else {
        if (DATA_TYPE_UNKNOWN == *seq_data_type) {
          if (NULL != param_value->integer_array_value) {
            allocator.deallocate(param_value->integer_array_value->values, allocator.state);
            allocator.deallocate(param_value->integer_array_value, allocator.state);
            param_value->integer_array_value = NULL;
          }
          *seq_data_type = val_type;
          param_value->integer_array_value =
            allocator.zero_allocate(1U, sizeof(rcl_int64_array_t), allocator.state);
          if (NULL == param_value->integer_array_value) {
            allocator.deallocate(ret_val, allocator.state);
            RCUTILS_SAFE_FWRITE_TO_STDERR("Error allocating mem\n");
            ret = RCUTILS_RET_BAD_ALLOC;
            break;
          }
        } else {
          if (*seq_data_type != val_type) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Sequence should be of same type. Value type 'integer' do not belong at line_num %d",
              line_num);
            allocator.deallocate(ret_val, allocator.state);
            ret = RCUTILS_RET_ERROR;
            break;
          }
        }
        ret = add_val_to_int_arr(param_value->integer_array_value, ret_val, allocator);
        if (RCUTILS_RET_OK != ret) {
          if (NULL != ret_val) {
            allocator.deallocate(ret_val, allocator.state);
          }
        }
      }
      break;
    case DATA_TYPE_DOUBLE:
      if (!is_seq) {
        if (NULL != param_value->double_value) {
          // Overwriting, deallocate original
          allocator.deallocate(param_value->double_value, allocator.state);
        }
        param_value->double_value = (double *)ret_val;
      } else {
        if (DATA_TYPE_UNKNOWN == *seq_data_type) {
          if (NULL != param_value->double_array_value) {
            allocator.deallocate(param_value->double_array_value->values, allocator.state);
            allocator.deallocate(param_value->double_array_value, allocator.state);
            param_value->double_array_value = NULL;
          }
          *seq_data_type = val_type;
          param_value->double_array_value =
            allocator.zero_allocate(1U, sizeof(rcl_double_array_t), allocator.state);
          if (NULL == param_value->double_array_value) {
            allocator.deallocate(ret_val, allocator.state);
            RCUTILS_SAFE_FWRITE_TO_STDERR("Error allocating mem\n");
            ret = RCUTILS_RET_BAD_ALLOC;
            break;
          }
        } else {
          if (*seq_data_type != val_type) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Sequence should be of same type. Value type 'double' do not belong at line_num %d",
              line_num);
            allocator.deallocate(ret_val, allocator.state);
            ret = RCUTILS_RET_ERROR;
            break;
          }
        }
        ret = add_val_to_double_arr(param_value->double_array_value, ret_val, allocator);
        if (RCUTILS_RET_OK != ret) {
          if (NULL != ret_val) {
            allocator.deallocate(ret_val, allocator.state);
          }
        }
      }
      break;
    case DATA_TYPE_STRING:
      if (!is_seq) {
        if (NULL != param_value->string_value) {
          // Overwriting, deallocate original
          allocator.deallocate(param_value->string_value, allocator.state);
        }
        param_value->string_value = (char *)ret_val;
      } else {
        if (DATA_TYPE_UNKNOWN == *seq_data_type) {
          if (NULL != param_value->string_array_value) {
            if (RCUTILS_RET_OK != rcutils_string_array_fini(param_value->string_array_value)) {
              // Log and continue ...
              RCUTILS_SAFE_FWRITE_TO_STDERR("Error deallocating string array");
            }
            allocator.deallocate(param_value->string_array_value, allocator.state);
            param_value->string_array_value = NULL;
          }
          *seq_data_type = val_type;
          param_value->string_array_value =
            allocator.zero_allocate(1U, sizeof(rcutils_string_array_t), allocator.state);
          if (NULL == param_value->string_array_value) {
            allocator.deallocate(ret_val, allocator.state);
            RCUTILS_SAFE_FWRITE_TO_STDERR("Error allocating mem\n");
            ret = RCUTILS_RET_BAD_ALLOC;
            break;
          }
        } else {
          if (*seq_data_type != val_type) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Sequence should be of same type. Value type 'string' do not belong at line_num %d",
              line_num);
            allocator.deallocate(ret_val, allocator.state);
            ret = RCUTILS_RET_ERROR;
            break;
          }
        }
        ret = add_val_to_string_arr(param_value->string_array_value, ret_val, allocator);
        if (RCUTILS_RET_OK != ret) {
          if (NULL != ret_val) {
            allocator.deallocate(ret_val, allocator.state);
          }
        }
      }
      break;
    case DATA_TYPE_BYTE:
      if (is_seq) {
        RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Byte array must be encoded as a base64 string, not a sequence, "
        "cannot parse value %s at line %d\n",
        value, line_num);
        ret = RCUTILS_RET_ERROR;
        allocator.deallocate(ret_val, allocator.state);
      } else {
        // Overwriting, deallocate original
        if (NULL != param_value->byte_array_value) {
          if (NULL != param_value->byte_array_value->values) {
            allocator.deallocate(param_value->byte_array_value->values, allocator.state);
          }
          allocator.deallocate(param_value->byte_array_value, allocator.state);
          param_value->byte_array_value = NULL;
        }
        param_value->byte_array_value = (rcl_byte_array_t *)ret_val;
      }
      break;
    default:
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Unknown data type of value %s at line %d", value, line_num);
      ret = RCUTILS_RET_ERROR;
      allocator.deallocate(ret_val, allocator.state);
      break;
  }
  return ret;
}

rcutils_ret_t
_validate_namespace(const char * namespace_)
{
  int validation_result = 0;
  rmw_ret_t ret;
  ret = rmw_validate_namespace(namespace_, &validation_result, NULL);
  if (RMW_RET_OK != ret) {
    RCUTILS_SET_ERROR_MSG(rmw_get_error_string().str);
    return RCUTILS_RET_ERROR;
  }
  if (RMW_NAMESPACE_VALID != validation_result) {
    RCUTILS_SET_ERROR_MSG(rmw_namespace_validation_result_string(validation_result));
    return RCUTILS_RET_INVALID_ARGUMENT;
  }

  return RCUTILS_RET_OK;
}

rcutils_ret_t
_validate_nodename(const char * node_name)
{
  int validation_result = 0;
  rmw_ret_t ret;
  ret = rmw_validate_node_name(node_name, &validation_result, NULL);
  if (RMW_RET_OK != ret) {
    RCUTILS_SET_ERROR_MSG(rmw_get_error_string().str);
    return RCUTILS_RET_ERROR;
  }
  if (RMW_NODE_NAME_VALID != validation_result) {
    RCUTILS_SET_ERROR_MSG(rmw_node_name_validation_result_string(validation_result));
    return RCUTILS_RET_INVALID_ARGUMENT;
  }

  return RCUTILS_RET_OK;
}

rcutils_ret_t
_validate_name(const char * name, rcutils_allocator_t allocator)
{
  // special rules
  if (0 == strcmp(name, "/**") || 0 == strcmp(name, "/*")) {
    return RCUTILS_RET_OK;
  }

  rcutils_ret_t ret = RCUTILS_RET_OK;
  const char * separator_pos = strrchr(name, '/');
  char * node_name = NULL;
  char * absolute_namespace = NULL;
  if (NULL == separator_pos) {
    node_name = rcutils_strdup(name, allocator);
    if (NULL == node_name) {
      ret = RCUTILS_RET_BAD_ALLOC;
      goto clean;
    }
  } else {
    // substring namespace including the last '/'
    char * namespace_ = rcutils_strndup(name, ((size_t) (separator_pos - name)) + 1, allocator);
    if (NULL == namespace_) {
      ret = RCUTILS_RET_BAD_ALLOC;
      goto clean;
    }
    if (namespace_[0] != '/') {
      absolute_namespace = rcutils_format_string(allocator, "/%s", namespace_);
      allocator.deallocate(namespace_, allocator.state);
      if (NULL == absolute_namespace) {
        ret = RCUTILS_RET_BAD_ALLOC;
        goto clean;
      }
    } else {
      absolute_namespace = namespace_;
    }

    node_name = rcutils_strdup(separator_pos + 1, allocator);
    if (NULL == node_name) {
      ret = RCUTILS_RET_BAD_ALLOC;
      goto clean;
    }
  }

  if (absolute_namespace) {
    size_t i = 0;
    separator_pos = strchr(absolute_namespace + i + 1, '/');
    if (NULL == separator_pos) {
      ret = _validate_namespace(absolute_namespace);
      if (RCUTILS_RET_OK != ret) {
        goto clean;
      }
    } else {
      do {
        size_t len = ((size_t) (separator_pos - absolute_namespace)) - i;
        char * namespace_ = rcutils_strndup(absolute_namespace + i, len, allocator);
        if (NULL == namespace_) {
          ret = RCUTILS_RET_BAD_ALLOC;
          goto clean;
        }
        if (0 == strcmp(namespace_, "/")) {
          RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
            "%s contains repeated forward slash", absolute_namespace);
          allocator.deallocate(namespace_, allocator.state);
          ret = RCUTILS_RET_INVALID_ARGUMENT;
          goto clean;
        }
        if (0 != strcmp(namespace_, "/**") && 0 != strcmp(namespace_, "/*")) {
          ret = _validate_namespace(namespace_);
          if (RCUTILS_RET_OK != ret) {
            allocator.deallocate(namespace_, allocator.state);
            goto clean;
          }
        }
        allocator.deallocate(namespace_, allocator.state);
        i += len;
      } while (NULL != (separator_pos = strchr(absolute_namespace + i + 1, '/')));
    }
  }

  if (0 != strcmp(node_name, "*") && 0 != strcmp(node_name, "**")) {
    ret = _validate_nodename(node_name);
    if (RCUTILS_RET_OK != ret) {
      goto clean;
    }
  }

clean:
  if (absolute_namespace) {
    allocator.deallocate(absolute_namespace, allocator.state);
  }
  if (node_name) {
    allocator.deallocate(node_name, allocator.state);
  }
  return ret;
}

rcutils_ret_t
_validate_scalar_tag(const yaml_char_t * const tag)
{
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(tag, RCUTILS_RET_INVALID_ARGUMENT);

  if ((strcmp(YAML_BOOL_TAG, (char *)tag) == 0) ||
    (strcmp(YAML_STR_TAG, (char *)tag) == 0) ||
    (strcmp(YAML_INT_TAG, (char *)tag) == 0) ||
    (strcmp(YAML_FLOAT_TAG, (char *)tag) == 0) ||
    (strcmp("tag:yaml.org,2002:binary", (char *)tag) == 0))
  {
    return RCUTILS_RET_OK;
  }

  return RCUTILS_RET_ERROR;
}

rcutils_ret_t
_get_bool_value(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator)
{
  if ((0 == strcmp(value, "Y")) ||
    (0 == strcmp(value, "y")) ||
    (0 == strcmp(value, "yes")) ||
    (0 == strcmp(value, "Yes")) ||
    (0 == strcmp(value, "YES")) ||
    (0 == strcmp(value, "true")) ||
    (0 == strcmp(value, "True")) ||
    (0 == strcmp(value, "TRUE")) ||
    (0 == strcmp(value, "on")) ||
    (0 == strcmp(value, "On")) ||
    (0 == strcmp(value, "ON")))
  {
    *val_type = DATA_TYPE_BOOL;
    *ret_val = allocator.zero_allocate(1U, sizeof(bool), allocator.state);
    if (NULL == *ret_val) {
      return RCUTILS_RET_BAD_ALLOC;
    }
    *((bool *)*ret_val) = true;
    return RCUTILS_RET_OK;
  }

  if ((0 == strcmp(value, "N")) ||
    (0 == strcmp(value, "n")) ||
    (0 == strcmp(value, "no")) ||
    (0 == strcmp(value, "No")) ||
    (0 == strcmp(value, "NO")) ||
    (0 == strcmp(value, "false")) ||
    (0 == strcmp(value, "False")) ||
    (0 == strcmp(value, "FALSE")) ||
    (0 == strcmp(value, "off")) ||
    (0 == strcmp(value, "Off")) ||
    (0 == strcmp(value, "OFF")))
  {
    *val_type = DATA_TYPE_BOOL;
    *ret_val = allocator.zero_allocate(1U, sizeof(bool), allocator.state);
    if (NULL == *ret_val) {
      return RCUTILS_RET_BAD_ALLOC;
    }
    *((bool *)*ret_val) = false;
    return RCUTILS_RET_OK;
  }

  return RCUTILS_RET_ERROR;
}

rcutils_ret_t
_get_binary_array(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator)
{
  rcutils_uint8_array_t byte_array = rcutils_get_zero_initialized_uint8_array();

  if (RCUTILS_RET_OK != rcutils_decode_base64(value, &byte_array, &allocator)) {
    return RCUTILS_RET_ERROR;
  }

  // ret_val will be a rcl_byte_array_t*
  rcl_byte_array_t * dst = allocator.zero_allocate(1U, sizeof(rcl_byte_array_t), allocator.state);
  if (NULL == dst) {
    if (NULL != byte_array.buffer) {
      allocator.deallocate(byte_array.buffer, allocator.state);
    }
    return RCUTILS_RET_BAD_ALLOC;
  }

  // Transfer ownership of the decoded buffer to dst without extra allocation.
  dst->values = byte_array.buffer;
  dst->size = byte_array.buffer_length;

  *val_type = DATA_TYPE_BYTE;
  *ret_val = dst;
  return RCUTILS_RET_OK;
}

rcutils_ret_t
_get_int_value(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator)
{
  errno = 0;
  int64_t ival;
  char * endptr = NULL;

  ival = strtoll(value, &endptr, 0);
  if ((0 == errno) && (NULL != endptr)) {
    if (endptr != value) {
      if (('\0' != *value) && ('\0' == *endptr)) {
        *val_type = DATA_TYPE_INT64;
        *ret_val = allocator.zero_allocate(1U, sizeof(int64_t), allocator.state);
        if (NULL == *ret_val) {
          return RCUTILS_RET_BAD_ALLOC;
        }
        *((int64_t *)*ret_val) = ival;
        return RCUTILS_RET_OK;
      }
    }
  }

  return RCUTILS_RET_ERROR;
}

// Initialization of c_locale, used by strtod_locale_independent.
#ifdef _WIN32
static _locale_t c_locale = NULL;
static INIT_ONCE c_locale_once_flag = INIT_ONCE_STATIC_INIT;

BOOL CALLBACK init_c_locale(
  PINIT_ONCE init_once,
  PVOID parameter,
  PVOID *context)
{
  (void)init_once;
  (void)parameter;
  (void)context;
  c_locale = _create_locale(LC_NUMERIC, "C");
  return TRUE;
}
#else
static locale_t c_locale = 0;
static once_flag c_locale_once_flag = ONCE_FLAG_INIT;

static void init_c_locale(void)
{
  c_locale = newlocale(LC_NUMERIC_MASK, "C", 0);
}
#endif

///
/// Calls strtod with the default "C" locale.
/// \param[in] nptr the string to parse.
/// \param[out] endptr if not NULL, the location to store the end of the parsed string.
/// \return The parsed value if something was parsed.
/// \return 0. if no conversion could be performed.
/// \return 0. if an error occured, errno will be set, and if not NULL, endptr will be set to nptr.
///
static double strtod_locale_independent(const char *restrict nptr, char **restrict endptr)
{
#ifdef _WIN32
  InitOnceExecuteOnce(&c_locale_once_flag, init_c_locale, NULL, NULL);

  if (NULL == c_locale) {
    if (NULL != endptr) {
      *endptr = (char *)nptr;
    }
    return 0.;
  }

  return _strtod_l(nptr, endptr, c_locale);
#else
  call_once(&c_locale_once_flag, init_c_locale);

  if (0 == c_locale) {
    if (NULL != endptr) {
      *endptr = (char *)nptr;
    }
    return 0.;
  }

  locale_t old_locale = uselocale(c_locale);
  double result = strtod(nptr, endptr);
  uselocale(old_locale);
  return result;
#endif
}

rcutils_ret_t
_get_float_value(
  const char * const value,
  data_types_t * val_type,
  void ** ret_val,
  const rcutils_allocator_t allocator)
{
  errno = 0;
  double dval;
  char * endptr = NULL;
  const char * iter_ptr = NULL;

  if ((0 == strcmp(value, ".nan")) ||
    (0 == strcmp(value, ".NaN")) ||
    (0 == strcmp(value, ".NAN")) ||
    (0 == strcmp(value, ".inf")) ||
    (0 == strcmp(value, ".Inf")) ||
    (0 == strcmp(value, ".INF")) ||
    (0 == strcmp(value, "+.inf")) ||
    (0 == strcmp(value, "+.Inf")) ||
    (0 == strcmp(value, "+.INF")) ||
    (0 == strcmp(value, "-.inf")) ||
    (0 == strcmp(value, "-.Inf")) ||
    (0 == strcmp(value, "-.INF")))
  {
    for (iter_ptr = value; !isalpha(*iter_ptr); ) {
      iter_ptr += 1;
    }
    dval = strtod_locale_independent(iter_ptr, &endptr);
    if (*value == '-') {
      dval = -dval;
    }
  } else {
    dval = strtod_locale_independent(value, &endptr);
  }
  if ((0 == errno) && (NULL != endptr)) {
    if ((NULL != endptr) && (endptr != value)) {
      if (('\0' != *value) && ('\0' == *endptr)) {
        *val_type = DATA_TYPE_DOUBLE;
        *ret_val = allocator.zero_allocate(1U, sizeof(double), allocator.state);
        if (NULL == *ret_val) {
          return RCUTILS_RET_BAD_ALLOC;
        }
        *((double *)*ret_val) = dval;
        return RCUTILS_RET_OK;
      }
    }
  }

  return RCUTILS_RET_ERROR;
}

///
/// Parse the key part of the <key:value> pair
///
rcutils_ret_t parse_key(
  const yaml_event_t event,
  yaml_map_lvl_t * map_level,
  bool * is_new_map,
  size_t * node_idx,
  size_t * parameter_idx,
  namespace_tracker_t * ns_tracker,
  rcl_params_t * params_st)
{
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(map_level, RCUTILS_RET_INVALID_ARGUMENT);
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(params_st, RCUTILS_RET_INVALID_ARGUMENT);
  rcutils_allocator_t allocator = params_st->allocator;
  RCUTILS_CHECK_ALLOCATOR_WITH_MSG(
    &allocator, "invalid allocator", return RCUTILS_RET_INVALID_ARGUMENT);

  const size_t val_size = event.data.scalar.length;
  const char * value = (char *)event.data.scalar.value;
  const uint32_t line_num = ((uint32_t)(event.start_mark.line) + 1U);

  RCUTILS_CHECK_FOR_NULL_WITH_MSG(
    value, "event argument has no value", return RCUTILS_RET_INVALID_ARGUMENT);

  if (0U == val_size) {
    RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING("No key at line %d", line_num);
    return RCUTILS_RET_ERROR;
  }

  rcutils_ret_t ret = RCUTILS_RET_OK;
  switch (*map_level) {
    case MAP_UNINIT_LVL:
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Unintialized map level at line %d", line_num);
      ret = RCUTILS_RET_ERROR;
      break;
    case MAP_NODE_NAME_LVL:
      {
        /// Till we get PARAMS_KEY, keep adding to node namespace
        if (0 != strncmp(PARAMS_KEY, value, strlen(PARAMS_KEY))) {
          ret = add_name_to_ns(ns_tracker, value, NS_TYPE_NODE, allocator);
          if (RCUTILS_RET_OK != ret) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Internal error adding node namespace at line %d", line_num);
            break;
          }
        } else {
          if (0U == ns_tracker->num_node_ns) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "There are no node names before %s at line %d", PARAMS_KEY, line_num);
            ret = RCUTILS_RET_ERROR;
            break;
          }
          /// The previous key(last name in namespace) was the node name. Remove it
          /// from the namespace
          char * node_name_ns = rcutils_strdup(ns_tracker->node_ns, allocator);
          if (NULL == node_name_ns) {
            ret = RCUTILS_RET_BAD_ALLOC;
            break;
          }

          ret = _validate_name(node_name_ns, allocator);
          if (RCUTILS_RET_OK != ret) {
            allocator.deallocate(node_name_ns, allocator.state);
            break;
          }

          ret = find_node(node_name_ns, params_st, node_idx);
          allocator.deallocate(node_name_ns, allocator.state);
          if (RCUTILS_RET_OK != ret) {
            break;
          }

          /// Bump the map level to PARAMS
          (*map_level)++;
        }
      }
      break;
    case MAP_PARAMS_LVL:
      {
        char * parameter_ns = NULL;
        char * param_name = NULL;

        /// If it is a new map, the previous key is param namespace
        if (*is_new_map) {
          parameter_ns = params_st->params[*node_idx].parameter_names[*parameter_idx];
          if (NULL == parameter_ns) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Internal error creating param namespace at line %d", line_num);
            ret = RCUTILS_RET_ERROR;
            break;
          }
          ret = replace_ns(
            ns_tracker, parameter_ns, (ns_tracker->num_parameter_ns + 1U),
            NS_TYPE_PARAM, allocator);
          if (RCUTILS_RET_OK != ret) {
            RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
              "Internal error replacing namespace at line %d", line_num);
            ret = RCUTILS_RET_ERROR;
            break;
          }
          *is_new_map = false;
        }

        /// Add a parameter name into the node parameters
        parameter_ns = ns_tracker->parameter_ns;
        if (NULL == parameter_ns) {
          ret = find_parameter(*node_idx, value, params_st, parameter_idx);
          if (ret != RCUTILS_RET_OK) {
            break;
          }
        } else {
          ret = find_parameter(*node_idx, parameter_ns, params_st, parameter_idx);
          if (ret != RCUTILS_RET_OK) {
            break;
          }

          const size_t params_ns_len = strlen(parameter_ns);
          const size_t param_name_len = strlen(value);
          const size_t tot_len = (params_ns_len + param_name_len + 2U);

          param_name = allocator.zero_allocate(1U, tot_len, allocator.state);
          if (NULL == param_name) {
            ret = RCUTILS_RET_BAD_ALLOC;
            break;
          }

          memcpy(param_name, parameter_ns, params_ns_len);
          param_name[params_ns_len] = '.';
          memcpy((param_name + params_ns_len + 1U), value, param_name_len);
          param_name[tot_len - 1U] = '\0';

          if (NULL != params_st->params[*node_idx].parameter_names[*parameter_idx]) {
            // This memory was allocated in find_parameter(), and its pointer is being overwritten
            allocator.deallocate(
              params_st->params[*node_idx].parameter_names[*parameter_idx], allocator.state);
          }
          params_st->params[*node_idx].parameter_names[*parameter_idx] = param_name;
        }
      }
      break;
  }
  return ret;
}

///
/// Get events from parsing a parameter YAML file and process them
///
rcutils_ret_t parse_file_events(
  yaml_parser_t * parser,
  namespace_tracker_t * ns_tracker,
  rcl_params_t * params_st)
{
  int32_t done_parsing = 0;
  bool is_key = true;
  bool is_seq = false;
  uint32_t line_num = 0;
  data_types_t seq_data_type = DATA_TYPE_UNKNOWN;
  yaml_map_lvl_t map_level = MAP_NODE_NAME_LVL;
  uint32_t map_depth = 0U;
  bool is_new_map = false;

  RCUTILS_CHECK_ARGUMENT_FOR_NULL(parser, RCUTILS_RET_INVALID_ARGUMENT);
  RCUTILS_CHECK_ARGUMENT_FOR_NULL(params_st, RCUTILS_RET_INVALID_ARGUMENT);
  rcutils_allocator_t allocator = params_st->allocator;
  RCUTILS_CHECK_ALLOCATOR_WITH_MSG(
    &allocator, "invalid allocator", return RCUTILS_RET_INVALID_ARGUMENT);

  yaml_event_t event;
  size_t node_idx = 0;
  size_t parameter_idx = 0;
  rcutils_ret_t ret = RCUTILS_RET_OK;
  while (0 == done_parsing) {
    if (RCUTILS_RET_OK != ret) {
      break;
    }
    int success = yaml_parser_parse(parser, &event);
    if (0 == success) {
      RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
        "Error parsing a event near line %d", line_num);
      ret = RCUTILS_RET_ERROR;
      break;
    }

    line_num = ((uint32_t)(event.start_mark.line) + 1U);
    switch (event.type) {
      case YAML_STREAM_END_EVENT:
        done_parsing = 1;
        yaml_event_delete(&event);
        break;
      case YAML_SCALAR_EVENT:
        {
          /// Need to toggle between key and value at params level
          if (is_key) {
            ret = parse_key(
              event, &map_level, &is_new_map, &node_idx, &parameter_idx, ns_tracker, params_st);
            if (RCUTILS_RET_OK != ret) {
              break;
            }
            is_key = false;
          } else {
            /// It is a value
            if (map_level < MAP_PARAMS_LVL) {
              RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
                "Cannot have a value before %s at line %d", PARAMS_KEY, line_num);
              ret = RCUTILS_RET_ERROR;
              break;
            }
            if (0U == params_st->num_nodes) {
              RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
                "Cannot have a value before %s at line %d", PARAMS_KEY, line_num);
              yaml_event_delete(&event);
              return RCUTILS_RET_ERROR;
            }
            if (0U == params_st->params[node_idx].num_params) {
              RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
                "Cannot have a value before %s at line %d", PARAMS_KEY, line_num);
              yaml_event_delete(&event);
              return RCUTILS_RET_ERROR;
            }
            ret = parse_value(event, is_seq, node_idx, parameter_idx, &seq_data_type, params_st);
            if (RCUTILS_RET_OK != ret) {
              break;
            }
            if (!is_seq) {
              is_key = true;
            }
          }
        }
        break;
      case YAML_SEQUENCE_START_EVENT:
        if (is_key) {
          RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
            "Sequences cannot be key at line %d", line_num);
          ret = RCUTILS_RET_ERROR;
          break;
        }
        if (map_level < MAP_PARAMS_LVL) {
          RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
            "Sequences can only be values and not keys in params. Error at line %d\n", line_num);
          ret = RCUTILS_RET_ERROR;
          break;
        }
        is_seq = true;
        seq_data_type = DATA_TYPE_UNKNOWN;
        break;
      case YAML_SEQUENCE_END_EVENT:
        is_seq = false;
        is_key = true;
        break;
      case YAML_MAPPING_START_EVENT:
        map_depth++;
        is_new_map = true;
        is_key = true;
        /// Disable new map if it is PARAMS_KEY map
        if ((MAP_PARAMS_LVL == map_level) && ((map_depth - ns_tracker->num_node_ns) == 2U)) {
          is_new_map = false;
        }
        break;
      case YAML_MAPPING_END_EVENT:
        if (MAP_PARAMS_LVL == map_level) {
          if (ns_tracker->num_parameter_ns > 0U) {
            /// Remove param namesapce
            ret = rem_name_from_ns(ns_tracker, NS_TYPE_PARAM, allocator);
            if (RCUTILS_RET_OK != ret) {
              RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
                "Internal error removing parameter namespace at line %d", line_num);
              break;
            }
          } else {
            map_level--;
          }
        } else {
          if ((MAP_NODE_NAME_LVL == map_level) &&
            (map_depth == (ns_tracker->num_node_ns + 1U)))
          {
            /// Remove node namespace
            ret = rem_name_from_ns(ns_tracker, NS_TYPE_NODE, allocator);
            if (RCUTILS_RET_OK != ret) {
              RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
                "Internal error removing node namespace at line %d", line_num);
              break;
            }
          }
        }
        map_depth--;
        break;
      case YAML_ALIAS_EVENT:
        RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
          "Will not support aliasing at line %d\n", line_num);
        ret = RCUTILS_RET_ERROR;
        break;
      case YAML_STREAM_START_EVENT:
        break;
      case YAML_DOCUMENT_START_EVENT:
        break;
      case YAML_DOCUMENT_END_EVENT:
        break;
      case YAML_NO_EVENT:
        RCUTILS_SET_ERROR_MSG_WITH_FORMAT_STRING(
          "Received an empty event at line %d", line_num);
        ret = RCUTILS_RET_ERROR;
        break;
    }
    yaml_event_delete(&event);
  }
  return ret;
}

///
/// Get events from parsing a parameter YAML value string and process them
///
rcutils_ret_t parse_value_events(
  yaml_parser_t * parser,
  const size_t node_idx,
  const size_t parameter_idx,
  rcl_params_t * params_st)
{
  bool is_seq = false;
  data_types_t seq_data_type = DATA_TYPE_UNKNOWN;
  rcutils_ret_t ret = RCUTILS_RET_OK;
  bool done_parsing = false;
  while (RCUTILS_RET_OK == ret && !done_parsing) {
    yaml_event_t event;
    int success = yaml_parser_parse(parser, &event);
    if (0 == success) {
      RCUTILS_SET_ERROR_MSG("Error parsing an event");
      ret = RCUTILS_RET_ERROR;
      break;
    }
    switch (event.type) {
      case YAML_STREAM_END_EVENT:
        done_parsing = true;
        break;
      case YAML_SCALAR_EVENT:
        ret = parse_value(
          event, is_seq, node_idx, parameter_idx, &seq_data_type, params_st);
        break;
      case YAML_SEQUENCE_START_EVENT:
        is_seq = true;
        seq_data_type = DATA_TYPE_UNKNOWN;
        break;
      case YAML_SEQUENCE_END_EVENT:
        is_seq = false;
        break;
      case YAML_STREAM_START_EVENT:
        break;
      case YAML_DOCUMENT_START_EVENT:
        break;
      case YAML_DOCUMENT_END_EVENT:
        break;
      case YAML_NO_EVENT:
        RCUTILS_SET_ERROR_MSG("Received an empty event");
        ret = RCUTILS_RET_ERROR;
        break;
      case YAML_ALIAS_EVENT:
        RCUTILS_SET_ERROR_MSG("Aliasing not supported");
        ret = RCUTILS_RET_ERROR;
        break;
      case YAML_MAPPING_START_EVENT:
        RCUTILS_SET_ERROR_MSG("Mapping not supported in value parsing");
        ret = RCUTILS_RET_ERROR;
        break;
      case YAML_MAPPING_END_EVENT:
        RCUTILS_SET_ERROR_MSG("Mapping not supported in value parsing");
        ret = RCUTILS_RET_ERROR;
        break;
    }
    yaml_event_delete(&event);
  }
  return ret;
}

///
/// Find parameter entry index in node parameters' structure
///
rcutils_ret_t find_parameter(
  const size_t node_idx,
  const char * parameter_name,
  rcl_params_t * param_st,
  size_t * parameter_idx)
{
  assert(NULL != parameter_name);
  assert(NULL != param_st);
  assert(NULL != parameter_idx);

  assert(node_idx < param_st->num_nodes);

  rcl_node_params_t * node_param_st = &(param_st->params[node_idx]);
  for (*parameter_idx = 0U; *parameter_idx < node_param_st->num_params; (*parameter_idx)++) {
    if (0 == strcmp(node_param_st->parameter_names[*parameter_idx], parameter_name)) {
      // Parameter found.
      return RCUTILS_RET_OK;
    }
  }
  // Parameter not found, add it.
  rcutils_allocator_t allocator = param_st->allocator;
  // Reallocate if necessary
  if (node_param_st->num_params >= node_param_st->capacity_params) {
    if (RCUTILS_RET_OK != node_params_reallocate(
        node_param_st, node_param_st->capacity_params * 2, allocator))
    {
      return RCUTILS_RET_BAD_ALLOC;
    }
  }
  if (NULL != node_param_st->parameter_names[*parameter_idx]) {
    param_st->allocator.deallocate(
      node_param_st->parameter_names[*parameter_idx], param_st->allocator.state);
  }
  node_param_st->parameter_names[*parameter_idx] = rcutils_strdup(parameter_name, allocator);
  if (NULL == node_param_st->parameter_names[*parameter_idx]) {
    return RCUTILS_RET_BAD_ALLOC;
  }
  node_param_st->num_params++;
  return RCUTILS_RET_OK;
}

///
/// Find node entry index in parameters' structure
///
rcutils_ret_t find_node(
  const char * node_name,
  rcl_params_t * param_st,
  size_t * node_idx)
{
  assert(NULL != node_name);
  assert(NULL != param_st);
  assert(NULL != node_idx);

  for (*node_idx = 0U; *node_idx < param_st->num_nodes; (*node_idx)++) {
    if (0 == strcmp(param_st->node_names[*node_idx], node_name)) {
      // Node found.
      return RCUTILS_RET_OK;
    }
  }
  // Node not found, add it.
  rcutils_allocator_t allocator = param_st->allocator;
  // Reallocate if necessary
  if (param_st->num_nodes >= param_st->capacity_nodes) {
    if (RCUTILS_RET_OK != rcl_yaml_node_struct_reallocate(
        param_st, param_st->capacity_nodes * 2, allocator))
    {
      return RCUTILS_RET_BAD_ALLOC;
    }
  }
  param_st->node_names[*node_idx] = rcutils_strdup(node_name, allocator);
  if (NULL == param_st->node_names[*node_idx]) {
    return RCUTILS_RET_BAD_ALLOC;
  }
  rcutils_ret_t ret = node_params_init(&(param_st->params[*node_idx]), allocator);
  if (RCUTILS_RET_OK != ret) {
    allocator.deallocate(param_st->node_names[*node_idx], allocator.state);
    param_st->node_names[*node_idx] = NULL;
    return ret;
  }
  param_st->num_nodes++;
  return RCUTILS_RET_OK;
}
