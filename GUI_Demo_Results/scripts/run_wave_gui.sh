#!/bin/bash
# Launch SeaLaunchSim's lake WAVES scene with the Gazebo GUI.
# Default: lake_dusk (the golden-hour wave case). Also: lake_clear | lake_dawn | lake_night.
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec bash "$SCRIPT_DIR/run_scene.sh" "${1:-lake_dusk}"
