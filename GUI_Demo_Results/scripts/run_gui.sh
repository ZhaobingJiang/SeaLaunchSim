#!/bin/bash
# Launch SeaLaunchSim's SeaLaunch-Mini lake scene with the Gazebo GUI (WSLg / X11).
# Default: lake_clear. Other lake scenes: lake_dawn | lake_dusk | lake_night.
# All run-time settings (paths, llvmpipe, scene env) live in run_scene.sh.
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec bash "$SCRIPT_DIR/run_scene.sh" "${1:-lake_clear}"
