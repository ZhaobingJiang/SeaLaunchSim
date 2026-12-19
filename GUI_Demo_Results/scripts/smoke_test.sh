#!/bin/bash
# SeaLaunchSim headless smoke test (ROS 1 / Gazebo 11)
# Runs the lake scene without GUI, waits for startup, and checks ROS graph.
set +u
source /opt/ros/noetic/setup.bash
WS=${SEALAUNCH_WS:-/root/sealaunch_ws}
source "$WS/devel/setup.bash"
LOG=${SMOKE_LOG:-$WS/GUI_Demo_Results/work/smoke_launch.log}
mkdir -p "$(dirname "$LOG")"

cleanup() {
  kill "$LPID" 2>/dev/null || true
  sleep 2
  pkill -f gzserver 2>/dev/null || true
  pkill -f gzclient 2>/dev/null || true
  pkill -f rosmaster 2>/dev/null || true
}
pkill -f gzserver 2>/dev/null || true
pkill -f gzclient 2>/dev/null || true
pkill -f rosmaster 2>/dev/null || true
sleep 2

cd "$WS" || exit 1
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch gui:=false paused:=false > "$LOG" 2>&1 &
LPID=$!
sleep 45

echo "== nodes =="; rosnode list 2>&1 | sort
echo "== topics =="; rostopic list 2>&1 | grep -E 'sealaunch_mini' | head -12
echo "== services =="; rosservice list 2>&1 | grep -E 'sealaunch_mini' | grep -E 'transmedia|hydro' | head -8
echo "== errors =="; grep -E 'ERROR|Failed to load plugin|not found|Segmentation' "$LOG" | head -8
cleanup
echo "SMOKE_DONE"
