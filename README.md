# erdc\_filter\_chains

This package is a collection of nodes and nodelets that service a `filters::FilterChain` for message types from `sensor_msgs` package.
See https://github.com/ros/filters to read more about the `filters` package.

The task of each node in filter_chains_erdc is very simple: load the filter chain, subscribe `~input` topic, and publish the filtered messages to `~output` topic.

The size of message queues is configured via `~input_queue_size` and `~output_queue_size`, both defaulting to 10 messages.

The namespaces from which the filters load are the following:

| Message Type | Namespace | Nodelet Name |
|--------------|-----------|--------------|
| CompressedImage | `~image_filter_chain` | `filter_chains_erdc/compressedimage_filter_chain` |
| Image | `~image_filter_chain` | `filter_chains_erdc/image_filter_chain` |
| ImageAndInfo | `~image_and_info_filter_chain` | `filter_chains_erdc/imageandinfo_filter_chain` |
| Imu | `~imu_filter_chain` | `filter_chains_erdc/imu_filter_chain` |
| Joy | `~joy_filter_chain` | `filter_chains_erdc/joy_filter_chain` |
| LaserScan | `~laserscan_filter_chain` | `filter_chains_erdc/laserscan_filter_chain` |
| MagneticField | `~magnetic_field_filter_chain` | `filter_chains_erdc/magneticfield_filter_chain` |
| MultiEchoLaserScan | `~scan_filter_chain` | `filter_chains_erdc/multiecholaserscan_filter_chain` |
| NavSatFix | `~nav_sat_fix_filter_chain` | `filter_chains_erdc/navsatfix_filter_chain` |
| PointCloud | `~pointcloud_filter_chain` | `filter_chains_erdc/pointcloud_filter_chain` |
| PointCloud2 | `~pointcloud2_filter_chain` | `filter_chains_erdc/pointcloud2_filter_chain` |
| Range | `~range_filter_chain` | `filter_chains_erdc/range_filter_chain` |
| RelativeHumidity | `~humidity_filter_chain` | `filter_chains_erdc/relativehumidity_filter_chain` |
| Temperature | `~temperature_filter_chain` | `filter_chains_erdc/temperature_filter_chain` |

## Provided filters

This package also provides a few high-level filters.

### filter_chains_erdc/ChangeHeader/$MESSAGE_TYPE

This filter allows changing the contents of the header of sensor messages. You can use it for example to correct the `frame_id` of a sensor, or adjust the timestamp of its messages.

#### Parameters

- `frame_id_prefix` (string): Add this prefix to `header.frame_id`
- `frame_id_suffix` (string): Add this suffix to `header.frame_id`
- `frame_id` (string): Replace `header.frame_id`with this value (prefix and suffix are then ignored)
- `stamp` (double): Set `header.stamp` to this value (double value is converted to `ros::Time`)
- `stamp_relative` (double): Add this value to `header.stamp` (double value is converted to `ros::Duration`)

## Where to get other filters

If you are looking for other implementations of sensor filters, you will probably be disappointed, as they are really scarce. I don't know why it is the case, because filter chains are the most efficient data processing path ROS offers, yet most people chose to write nodelets instead.

There is, however, one noteworthy exception:

### `laser_filters` compatibility

The `LaserScan` filter chain node is compatible with the `scan_to_scan_node` from `laser_filters` package (it can load the same filters using the same config).

## Why ROS filters?

The simple answer is - performance. ROS filters are the most efficient way to run a chain of processors on sensor data. Passing the message from one filter to another is as simple as doing a C++ object copy.

If you use separate nodes, passing a message requires serializing it and sending via a local (or, even worse, remote TCP) socket to the other node. So you have copying, (de)serializing and sending via the network stack.

