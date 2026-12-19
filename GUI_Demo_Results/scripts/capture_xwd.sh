#!/usr/bin/env bash
# Capture the Gazebo GUI window under WSLg/X11 as an XWD image sequence.
# Usage: capture_xwd.sh [seconds] [frame_dir]
set +u
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
export DISPLAY="${DISPLAY:-:0}"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/mnt/wslg/runtime-dir}"
SECS=${1:-14}
OUTDIR=${2:-$DEMO_DIR/work/xwd_frames}
# Match the main Gazebo window; the splash/tool window has a lowercase "gazebo" title.
WID=$(xwininfo -root -tree 2>/dev/null | awk '/"Gazebo":/ {print $1; exit}')
if [ -z "$WID" ]; then
  echo "ERROR: Gazebo X window not found (is the GUI running?)"
  exit 1
fi
echo "CAPTURE WID=$WID SECS=$SECS OUTDIR=$OUTDIR"
rm -rf "$OUTDIR"
mkdir -p "$OUTDIR"
start=$(date +%s)
end=$((start + SECS))
i=0
while [ "$(date +%s)" -lt "$end" ]; do
  n=$(printf "%04d" "$i")
  xwd -id "$WID" -silent -out "$OUTDIR/f_$n.xwd" || echo "xwd failed at $i"
  i=$((i + 1))
done
echo "CAPTURE_DONE frames=$i"
