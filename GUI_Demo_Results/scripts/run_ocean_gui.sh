#!/bin/bash
# Launch a SeaLaunchSim ocean scene with the Gazebo GUI.
# Default: ocean_sunny. Other scenes: ocean_dawn | ocean_dusk | ocean_starry | ocean_milky
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec bash "$SCRIPT_DIR/run_scene.sh" "${1:-ocean_sunny}"
