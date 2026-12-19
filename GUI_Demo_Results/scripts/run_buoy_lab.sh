#!/bin/bash
# Launch the SeaLaunchSim Buoy Wave Lab: ocean wave generation with a
# free-floating vertical buoy (no UAV).  7 selectable wave models (5 regular +
# 2 irregular spectra) on the Wave Lab HUD; live eta(x,t) chart and 3D surface.
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
WORK="$DEMO_DIR/work"
mkdir -p "$WORK"
WS="${SEALAUNCH_WS:-/root/sealaunch_ws}"

source /opt/ros/noetic/setup.bash
source "$WS/devel/setup.bash"
export DISPLAY="${DISPLAY:-:0}"
export WAYLAND_DISPLAY="${WAYLAND_DISPLAY:-wayland-0}"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/mnt/wslg/runtime-dir}"
export PULSE_SERVER="${PULSE_SERVER:-unix:/mnt/wslg/PulseServer}"
export GAZEBO_MODEL_PATH="$WS/src/sealaunch_sim/sealaunch_gazebo/models:$WS/src/sealaunch_sim/third_party/asv_wave_sim/asv_wave_sim_gazebo/world_models:$WS/src/sealaunch_sim/third_party/uuv_simulator-noetic/uuv_gazebo_worlds/models:$GAZEBO_MODEL_PATH"
export GAZEBO_RESOURCE_PATH="$GAZEBO_RESOURCE_PATH:$WS/src/sealaunch_sim/third_party/uuv_simulator-noetic/uuv_gazebo_worlds"
export GAZEBO_MODEL_DATABASE_URI=""
if [ "${SEALAUNCH_GUI_HW:-0}" != "1" ]; then
  export LIBGL_ALWAYS_SOFTWARE=1
  export GALLIUM_DRIVER=llvmpipe
fi
export SEALAUNCH_WAVE_LAB=1
export SEALAUNCH_WS="$WS"
export SEALAUNCH_HUD_DIR="$WS/src/sealaunch_sim/sealaunch_gui/media"
LOG="${SEALAUNCH_LOG:-$WORK/buoy_lab.log}"
echo "=== run_buoy_lab $(date +%T) ===" >> "$LOG"
exec roslaunch sealaunch_gazebo sealaunch_buoy_lab.launch paused:=false >> "$LOG" 2>&1
