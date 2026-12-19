#!/usr/bin/env bash
# Coordinated SeaLaunch-Mini WAVES takeoff run: capture GUI frames + telemetry.
# Prerequisites: wave GUI scene is running (run_wave_gui.sh).
set +u
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
WORK="$DEMO_DIR/work"
mkdir -p "$WORK"
WS="${SEALAUNCH_WS:-/root/sealaunch_ws}"
source /opt/ros/noetic/setup.bash
source "$WS/devel/setup.bash"
export DISPLAY="${DISPLAY:-:0}"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/mnt/wslg/runtime-dir}"

export OUT_CSV="$WORK/demo_wave.csv"
bash "$SCRIPT_DIR/capture_xwd.sh" 14 "$WORK/xwd_wave" > "$WORK/capture_wave.log" 2>&1 &
CAP_PID=$!
sleep 1.5
python3 "$SCRIPT_DIR/run_demo.py" | tee "$WORK/run_demo_wave.log"
wait "$CAP_PID"
cat "$WORK/capture_wave.log"
