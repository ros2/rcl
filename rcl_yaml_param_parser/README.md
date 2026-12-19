# ROS 2 rcl YAML parameter parser

Parse a YAML parameter file and populate the C data structure.

Features are described in detail at [http://docs.ros2.org](http://docs.ros2.org/latest/api/rcl_yaml_param_parser/index.html)

The data structure params_st will then be used during node initialization

YAML parameter file should follow the yaml syntax shown below

NOTE: It only supports canonical int and float types

```
<node_namespace_string>:  # optional
  <node1_name>:
    ros__parameters:
      <field_name>: <field_value>
      <parameter_namespace_string>:   # optional
        <field1_name>: <field1_value>
        <field2_name>: <field2_value>
  <node2_name>:
    ros__parameters:
      <field_name>: <field_value>
      <parameter_namespace_string>:   # optional
        <field1_name>: <field1_value>
        <field2_name>: <field2_value>
```

## Anchors and aliases

A node of the file can be given a name with an anchor (`&name`), and be used again with an alias (`*name`).
An alias is replaced by a copy of the node that carries the anchor, which can be a value, a sequence, or a mapping such as a parameter namespace or all the parameters of a node.

```
lidar_front:
  ros__parameters: &lidar
    frames: &frames ["lidar", "base"]
    other_frames: *frames
    driver: &driver
      rate: 10.0
    backup_driver: *driver
lidar_rear:
  ros__parameters: *lidar
```

- An anchor must be defined before the aliases that refer to it, and only once in a document.
- An alias cannot refer to a node that it is part of.
- The node that carries an anchor is read like any other node, an anchor inside `ros__parameters` also defines the parameters it is written on.
- All the aliases of a file together can add 100000 events at most, where an event is a key, a value, or the start or the end of a sequence or of a mapping.

## Merge keys

The value of the key `<<` is merged into the mapping that the key is part of, as defined for YAML 1.1 in [Merge Key Language-Independent Type](https://yaml.org/type/merge.html).
The value is a mapping, usually an alias, or a sequence of mappings.

```
lidar_front:
  ros__parameters: &lidar
    id: 1
    driver: &driver
      rate: 10.0
      gain: 2.0
lidar_rear:
  ros__parameters:
    <<: *lidar
    id: 2
    driver:
      <<: *driver
      gain: 4.0
```

- A key of the mapping overrides the same key of a merged mapping, wherever the merge key is in the mapping.
- In a sequence of mappings, a key of a mapping overrides the same key of the mappings that come after it.
- A key that is overridden is replaced with its whole value: in the example above, `lidar_rear` would have no `driver.rate` if its `driver` did not merge `*driver` itself.
- A quoted `"<<"` is an ordinary key.

This package depends on C libyaml.

## Quality Declaration

This package claims to be in the **Quality Level 1** category, see the [Quality Declaration](./QUALITY_DECLARATION.md) for more details.
