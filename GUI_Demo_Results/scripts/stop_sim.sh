#!/bin/bash
# Stop SeaLaunchSim GUI/headless processes started by roslaunch.
pkill -INT -f "roslaunch sealaunch_gazebo" 2>/dev/null
sleep 2
pkill -TERM -f "gzserver" 2>/dev/null
pkill -TERM -f "gzclient" 2>/dev/null
pkill -TERM -f "rosmaster" 2>/dev/null
pkill -TERM -f "rosout" 2>/dev/null
sleep 1
pkill -KILL -f "roslaunch sealaunch_gazebo" 2>/dev/null
pkill -KILL -f "gzserver" 2>/dev/null
pkill -KILL -f "gzclient" 2>/dev/null
pkill -KILL -f "rosmaster" 2>/dev/null
ps aux | grep -E "roslaunch|gzserver|gzclient|rosmaster" | grep -v grep || true
