#!/bin/bash
# Restart the running SeaLaunchSim simulation in another scene.
# Called by the Gazebo HUD plugin (top scene buttons or keys 1-9):
#   1 lake_clear   2 lake_dawn   3 lake_dusk   4 lake_night
#   5 ocean_dawn   6 ocean_sunny 7 ocean_dusk  8 ocean_starry  9 ocean_milky
# The old roslaunch is stopped and the new scene is started detached via run_scene.sh
# so it survives when the old gzclient (which spawned this script) exits.
set +e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
WORK="$DEMO_DIR/work"
mkdir -p "$WORK"
SCENE="${1:-lake_clear}"
LOG="$WORK/switch.log"
WS="${SEALAUNCH_WS:-/root/sealaunch_ws}"

case "$SCENE" in
  lake_clear|lake_dawn|lake_dusk|lake_night|ocean_dawn|ocean_sunny|ocean_dusk|ocean_starry|ocean_milky) ;;
  *) echo "switch_scene.sh: unknown scene '$SCENE'" >> "$LOG"; exit 2 ;;
esac

echo "=== switch_scene $(date +%T) -> $SCENE ===" >> "$LOG"

# Stop the current simulation. Do not match this script or run_scene.sh.
pkill -INT -f "roslaunch sealaunch_gazebo" 2>/dev/null
sleep 2
pkill -TERM -f "gzserver" 2>/dev/null
pkill -TERM -f "gzclient" 2>/dev/null
pkill -TERM -f "rosmaster" 2>/dev/null
sleep 1
pkill -KILL -f "roslaunch sealaunch_gazebo" 2>/dev/null
pkill -KILL -f "gzserver" 2>/dev/null
pkill -KILL -f "gzclient" 2>/dev/null
pkill -KILL -f "rosmaster" 2>/dev/null

# Wait until the old processes are gone, then start the new scene detached.
for i in $(seq 1 40); do
  if ! pgrep -f "gzclient|gzserver|roslaunch sealaunch_gazebo" > /dev/null 2>&1; then
    break
  fi
  sleep 0.25
done
sleep 0.5

setsid nohup env SEALAUNCH_WS="$WS" SEALAUNCH_SCENE_ID="$SCENE" \
  bash "$SCRIPT_DIR/run_scene.sh" "$SCENE" \
  >> "$WORK/scene_runner.log" 2>&1 < /dev/null &
echo "launched $SCENE, pid $!" >> "$LOG"
