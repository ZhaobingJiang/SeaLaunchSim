#!/bin/bash
# Launch one SeaLaunchSim scene: a world + sky theme + HUD display name.
# Usage: run_scene.sh <scene-id>
#   lake_clear | lake_dawn | lake_dusk | lake_night
#   ocean_dawn | ocean_sunny | ocean_dusk | ocean_starry | ocean_milky
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
WORK="$DEMO_DIR/work"
mkdir -p "$WORK"
WS="${SEALAUNCH_WS:-/root/sealaunch_ws}"
SCENE="${1:-lake_clear}"

case "$SCENE" in
  lake_clear)   WORLD=sealaunch_lake_view;        THEME=clear; NAME="湖面跨介质起飞" ;;
  lake_dawn)    WORLD=sealaunch_lake_view;        THEME=dawn;  NAME="湖面晨曦跨介质起飞" ;;
  lake_dusk)    WORLD=sealaunch_lake_view;        THEME=dusk;  NAME="湖面黄昏跨介质起飞" ;;
  lake_night)   WORLD=sealaunch_lake_view;        THEME=night; NAME="湖面星夜跨介质起飞" ;;
  ocean_dawn)   WORLD=sealaunch_ocean_view;       THEME=dawn;  NAME="海洋晨曦跨介质起飞" ;;
  ocean_sunny)  WORLD=sealaunch_ocean_view;       THEME=clear; NAME="海洋晴天跨介质起飞" ;;
  ocean_dusk)   WORLD=sealaunch_ocean_view;       THEME=dusk;  NAME="海洋黄昏跨介质起飞" ;;
  ocean_starry) WORLD=sealaunch_ocean_view;       THEME=night; NAME="海洋星夜跨介质起飞" ;;
  ocean_milky)  WORLD=sealaunch_ocean_milky_view; THEME=milky; NAME="海洋银河跨介质起飞" ;;
  *)
    echo "run_scene.sh: unknown scene '$SCENE'" >&2
    exit 2
    ;;
esac

source /opt/ros/noetic/setup.bash
source "$WS/devel/setup.bash"
export DISPLAY="${DISPLAY:-:0}"
export WAYLAND_DISPLAY="${WAYLAND_DISPLAY:-wayland-0}"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/mnt/wslg/runtime-dir}"
export PULSE_SERVER="${PULSE_SERVER:-unix:/mnt/wslg/PulseServer}"
export GAZEBO_MODEL_PATH="$GAZEBO_MODEL_PATH:$WS/src/sealaunch_sim/third_party/uuv_simulator-noetic/uuv_gazebo_worlds/models"
export GAZEBO_MODEL_DATABASE_URI=""
export GAZEBO_RESOURCE_PATH="$GAZEBO_RESOURCE_PATH:$WS/src/sealaunch_sim/third_party/uuv_simulator-noetic/uuv_gazebo_worlds"
# WSLg uses Mesa D3D12 (GL 3.1), which can crash gzclient; llvmpipe is stable.
if [ "${SEALAUNCH_GUI_HW:-0}" != "1" ]; then
  export LIBGL_ALWAYS_SOFTWARE=1
  export GALLIUM_DRIVER=llvmpipe
fi
# Scene state is passed to the HUD plugin for the active scene and its buttons.
export SEALAUNCH_SCENE_ID="$SCENE"
export SEALAUNCH_THEME="$THEME"
export SEALAUNCH_SCENE_NAME="$NAME"
export SEALAUNCH_WORLD="$WORLD"
export SEALAUNCH_SWITCH_SCRIPT="$SCRIPT_DIR/switch_scene.sh"
export SEALAUNCH_WS="$WS"
export SEALAUNCH_HUD_DIR="$WS/src/sealaunch_sim/sealaunch_gui/media"
LOG="${SEALAUNCH_LOG:-$WORK/gui_launch.log}"
echo "=== run_scene $(date +%T) id=$SCENE world=$WORLD theme=$THEME name=$NAME ===" >> "$LOG"
exec roslaunch sealaunch_gazebo sealaunch_mini_lake.launch \
  world_name:="$WORLD" gui:=true paused:=false >> "$LOG" 2>&1
