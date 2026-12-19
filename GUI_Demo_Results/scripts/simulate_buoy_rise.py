#!/usr/bin/env python3
"""6-DOF numerical integration of the SeaLaunchSim buoy released 50 m below
the free surface with a random attitude.

The model mirrors sealaunch_buoy_hydro_plugin.cc:
  * vertical cylinder, bottom-centre link origin, COM 0.30 m above bottom
  * partial-submergence buoyancy at the centre of buoyancy
  * 8-strip Morison drag with wave orbital velocity from the Gerstner field
  * added mass 0.5 m, added inertia, linear/angular damping
  * single Gerstner wave (a=0.28 m, T=6 s, direction +x, q=0.05)
"""
import argparse
import math
import numpy as np
import pandas as pd

RHO, G, R, L, LC, M = 1025.0, 9.81, 0.20, 1.0, 0.30, 85.87
I_BODY = np.diag([8.015, 8.015, 1.717])
MA = 0.5 * M
IA = 0.5 * MA * (L * L / 12.0 + R * R / 4.0)
CD, D, NSTRIP = 0.9, 2.0 * R, 8
C_LIN, C_ANG = 25.0, 6.0
WEIGHT = M * G
F_LIM, T_LIM = 8.0 * WEIGHT, 250.0
# default Airy wave of the buoy lab
WAMP, WPERIOD, WDIR, WQ, WPHASE = 0.28, 6.0, np.array([1.0, 0.0]), 0.05, 0.0
WOMEGA = 2.0 * math.pi / WPERIOD
WK = WOMEGA * WOMEGA / G


def rpy2R(roll, pitch, yaw):
    cr, sr = math.cos(roll), math.sin(roll)
    cp, sp = math.cos(pitch), math.sin(pitch)
    cy, sy = math.cos(yaw), math.sin(yaw)
    Rx = np.array([[1, 0, 0], [0, cr, -sr], [0, sr, cr]])
    Ry = np.array([[cp, 0, sp], [0, 1, 0], [-sp, 0, cp]])
    Rz = np.array([[cy, -sy, 0], [sy, cy, 0], [0, 0, 1]])
    return Rz @ Ry @ Rx


def R2rpy(Rm):
    # ZYX (yaw-pitch-roll), matching Gazebo's Euler() convention
    sy = -Rm[2, 0]
    sy = min(1.0, max(-1.0, sy))
    pitch = math.asin(sy)
    roll = math.atan2(Rm[2, 1], Rm[2, 2])
    yaw = math.atan2(Rm[1, 0], Rm[0, 0])
    return roll, pitch, yaw


def expmap(w, dt):
    th = np.linalg.norm(w) * dt
    if th < 1e-12:
        return np.eye(3)
    k = w / np.linalg.norm(w)
    K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]])
    return np.eye(3) + math.sin(th) * K + (1 - math.cos(th)) * (K @ K)


def wave_at(x, y, z, t):
    dx, dy = WDIR / np.linalg.norm(WDIR)
    theta = WK * (dx * x + dy * y) - WOMEGA * t + WPHASE
    eta = WAMP * math.cos(theta)
    a = WAMP * WQ
    atten = math.exp(WK * min(0.0, z))
    vf = np.array([a * WOMEGA * dx * math.cos(theta),
                   a * WOMEGA * dy * math.cos(theta),
                   a * WOMEGA * math.sin(theta)])
    vf *= atten
    return eta, vf


def clamp_norm(v, lim):
    n = np.linalg.norm(v)
    return v * (lim / n) if n > lim else v


def forces(r_c, v_c, Rm, w, t):
    axis = Rm[:, 2]
    r_b = r_c - LC * axis
    eta, _ = wave_at(r_c[0], r_c[1], 0.0, t)
    _, vf_c = wave_at(r_c[0], r_c[1], r_c[2], t)
    sub = float(np.clip((eta - r_b[2]) / max(axis[2], 1e-6), 0.0, L))
    F = np.zeros(3)
    tau = np.zeros(3)
    fb = RHO * G * math.pi * R * R * sub
    F[2] += fb
    cb = r_b + axis * (0.5 * sub)
    tau += np.cross(cb - r_c, np.array([0.0, 0.0, fb]))
    # strip drag
    ds = L / NSTRIP
    fd_z = 0.0
    for j in range(NSTRIP):
        s = (j + 0.5) * ds
        p = r_b + axis * s
        vp = v_c + np.cross(w, p - r_c)
        _, vf = wave_at(p[0], p[1], p[2], t)
        vr = vp - vf
        dF = -0.5 * RHO * CD * D * ds * np.linalg.norm(vr) * vr
        F += dF
        tau += np.cross(p - r_c, dF)
        fd_z += dF[2]
    # linear / angular damping
    F += -C_LIN * (v_c - vf_c)
    tau += -C_ANG * w
    F = clamp_norm(F, F_LIM)
    tau = clamp_norm(tau, T_LIM)
    return F, tau, dict(r_b=r_b, eta=eta, sub=sub, fb=fb, fd_z=fd_z)


def deriv(state, t):
    r_c = state[0:3]
    v_c = state[3:6]
    Rm = state[6:15].reshape(3, 3)
    w = state[15:18]
    F, tau, aux = forces(r_c, v_c, Rm, w, t)
    a = (F - np.array([0.0, 0.0, WEIGHT])) / (M + MA)
    Iw = Rm @ I_BODY @ Rm.T
    alpha = np.linalg.solve(Iw + IA * np.eye(3), tau - np.cross(w, Iw @ w))
    dR = expmap(w, 1.0) @ Rm
    return np.concatenate([v_c, a, dR.reshape(9), alpha]), aux


def rk4(state, t, dt):
    k1, a1 = deriv(state, t)
    k2, _ = deriv(state + 0.5 * dt * k1, t + 0.5 * dt)
    k3, _ = deriv(state + 0.5 * dt * k2, t + 0.5 * dt)
    k4, _ = deriv(state + dt * k3, t + dt)
    nxt = state + (dt / 6.0) * (k1 + 2 * k2 + 2 * k3 + k4)
    # re-orthonormalise R
    Q, _ = np.linalg.qr(nxt[6:15].reshape(3, 3))
    nxt[6:15] = Q.reshape(9)
    return nxt


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--t-end", type=float, default=62.0)
    ap.add_argument("--dt", type=float, default=0.002)
    ap.add_argument("--roll", type=float, default=0.56)
    ap.add_argument("--pitch", type=float, default=-0.37)
    ap.add_argument("--yaw", type=float, default=0.65)
    ap.add_argument("--z0", type=float, default=-50.0)
    args = ap.parse_args()
    Rm = rpy2R(args.roll, args.pitch, args.yaw)
    r_c = np.array([0.0, 0.0, args.z0]) + Rm @ np.array([0.0, 0.0, LC])
    state = np.concatenate([r_c, np.zeros(3), Rm.reshape(9), np.zeros(3)])
    rows = []
    steps = int(round(args.t_end / args.dt))
    for k in range(steps + 1):
        t = k * args.dt
        if k % 5 == 0:  # 100 Hz output
            r_c = state[0:3]
            v_c = state[3:6]
            Rm = state[6:15].reshape(3, 3)
            w = state[15:18]
            F, tau, aux = forces(r_c, v_c, Rm, w, t)
            a = (F - np.array([0.0, 0.0, WEIGHT])) / (M + MA)
            r_b = aux["r_b"]
            roll, pitch, yaw = R2rpy(Rm)
            rows.append([t, r_b[0], r_b[1], r_b[2], r_c[2], v_c[0], v_c[1], v_c[2],
                         a[0], a[1], a[2], roll, pitch, yaw, aux["sub"], aux["eta"],
                         aux["fb"], aux["fd_z"], F[0], F[1], F[2]])
        if k < steps:
            state = rk4(state, t, args.dt)
    cols = "t,x_bottom,y_bottom,z_bottom,z_com,vx,vy,vz,ax,ay,az,roll,pitch,yaw,sub_ratio,eta,buoyancy_z,drag_z,force_x,force_y,force_z".split(",")
    pd.DataFrame(rows, columns=cols).to_csv(args.out, index=False, float_format="%.6f")
    print("wrote", args.out, "rows", len(rows))


if __name__ == "__main__":
    main()
