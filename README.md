# EDG NetFT ROS 2

ROS 2 Jazzy package for ATI force/torque sensors connected through an ATI Netbox. The package installs the `netft_node` executable and publishes live force/torque data for EDG experiments.

## Supported Platform

- Ubuntu 24.04
- ROS 2 Jazzy Jalisco
- ATI Netbox force/torque sensor interface

## Network Setup

Recommended ATI network settings for EDG use:

```text
IPv4
IP Address: 192.168.1.100
Netmask: 24
Gateway: blank
```

The default sensor IP used by the EDG launch files is:

```text
192.168.1.42
```

## Build

From the ROS 2 workspace root:

```bash
cd ~/ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select edg_netft_ros2
source install/setup.bash
```

## Run

Run the NetFT node directly:

```bash
ros2 run edg_netft_ros2 netft_node 192.168.1.42
```

The node publishes:

```text
/netft_data
/netft_ready
/diagnostics
```

`/netft_data` is published as `geometry_msgs/msg/WrenchStamped` by default.

## Notes

This package is based on the ROS `netft_utils` package and has been ported for ROS 2 Jazzy use in the EDG UR10 workspace.
