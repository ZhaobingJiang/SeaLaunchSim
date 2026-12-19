#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Run one SeaLaunch-Mini lake/wave takeoff while logging pose, phase and hydrodynamics."""
import csv
import math
import os
import time

import rospy
from geometry_msgs.msg import Pose, PoseStamped
from sealaunch_plugins.srv import GetPhaseSample, HydrodynamicsForces

OUT = os.environ.get("OUT_CSV", "demo_takeoff.csv")
DURATION = 10.0
PUB_RATE = 20.0

rospy.init_node("sealaunch_demo_recorder", anonymous=True)

state = {"x": 0.0, "y": 0.0, "z": 0.0, "stamp": 0.0, "got": False}


def pose_cb(msg):
    p = msg.position
    state["x"] = p.x
    state["y"] = p.y
    state["z"] = p.z
    state["stamp"] = time.time()
    state["got"] = True


rospy.Subscriber("/sealaunch_mini/ground_truth/pose", Pose, pose_cb, queue_size=20)

rospy.wait_for_service("/sealaunch_mini/transmedia/get_phase_sample", timeout=10.0)
rospy.wait_for_service("/sealaunch_mini/get_hydrodynamics_forces", timeout=10.0)
phase_srv = rospy.ServiceProxy("/sealaunch_mini/transmedia/get_phase_sample", GetPhaseSample)
force_srv = rospy.ServiceProxy("/sealaunch_mini/get_hydrodynamics_forces", HydrodynamicsForces)
pub = rospy.Publisher("/sealaunch_mini/command/pose", PoseStamped, queue_size=10)

# Let subscribers connect and record an initial static sample.
time.sleep(2.0)

rows = []
t0 = time.time()
next_pub = t0
while not rospy.is_shutdown():
    now = time.time()
    dt = now - t0
    if dt >= DURATION:
        break
    # Setpoint: float for first 0.6 s, then climb to z=2.0 m.
    target_z = 2.0 if dt >= 0.6 else -0.08
    if now >= next_pub:
        msg = PoseStamped()
        msg.header.stamp = rospy.Time.now()
        msg.header.frame_id = "world"
        msg.pose.position.x = 0.0
        msg.pose.position.y = 0.0
        msg.pose.position.z = target_z
        msg.pose.orientation.w = 1.0
        pub.publish(msg)
        next_pub += 1.0 / PUB_RATE
    row = {"wall_t": round(now, 3), "sim_t": round(state["stamp"], 3),
           "x": round(state["x"], 4), "y": round(state["y"], 4), "z": round(state["z"], 4),
           "target_z": target_z}
    try:
        p = phase_srv()
        row.update({"surface_z": round(p.surface_z, 4),
                    "z_over_l": round(p.z_over_l, 4), "phase": p.phase_name})
    except Exception as e:
        row["phase"] = "ERR:" + str(e)
    try:
        f = force_srv()
        row.update({"buoyancy_z": round(f.buoyancy_z, 3), "wave_z": round(f.wave_z, 3),
                    "damping_z": round(f.damping_z, 3), "heave_z": round(f.heave_z, 3),
                    "submersion_ratio": round(f.submersion_ratio, 4),
                    "force_sim_time": round(f.sim_time, 3)})
    except Exception as e:
        row["force_err"] = str(e)
    rows.append(row)
    time.sleep(0.05)

# Stop publishing; keep the final setpoint held by the controller.
fields = ["wall_t", "sim_t", "x", "y", "z", "target_z", "surface_z", "z_over_l", "phase",
          "buoyancy_z", "wave_z", "damping_z", "heave_z", "submersion_ratio", "force_sim_time"]
with open(OUT, "w", newline="") as fh:
    w = csv.DictWriter(fh, fieldnames=fields, extrasaction="ignore")
    w.writeheader()
    for r in rows:
        w.writerow(r)

zs = [r["z"] for r in rows]
phases = []
for r in rows:
    ph = r.get("phase")
    if ph and ph not in phases:
        phases.append(ph)
print("DONE rows=%d duration=%.1fs got_pose=%s z_start=%.3f z_end=%.3f z_max=%.3f phases=%s" % (
    len(rows), time.time() - t0, state["got"], zs[0] if zs else float("nan"), zs[-1] if zs else float("nan"),
    max(zs) if zs else float("nan"), ",".join(phases)))
