#!/bin/bash
# Publish a 20 Hz position setpoint (z = 2.0 m) for 12 s and print telemetry samples.
set +u
WS="${SEALAUNCH_WS:-/root/sealaunch_ws}"
source /opt/ros/noetic/setup.bash
source "$WS/devel/setup.bash"
timeout 12 rostopic pub -r 20 /sealaunch_mini/command/pose geometry_msgs/PoseStamped \
  '{header: {frame_id: world}, pose: {position: {x: 0.0, y: 0.0, z: 2.0}, orientation: {w: 1.0}}}' \
  > /tmp/sealaunch_pub.log 2>&1 &
sleep 4
echo "=== odom hz ==="
timeout 3 rostopic hz /sealaunch_mini/odometry_sensor1/odometry 2>&1 | tail -4
echo "=== motor_speed sample ==="
timeout 3 rostopic echo -n 1 /sealaunch_mini/command/motor_speed 2>&1 | head -30
echo "=== pose sample ==="
timeout 3 rostopic echo -n 1 /sealaunch_mini/ground_truth/pose 2>&1 | head -8
wait
