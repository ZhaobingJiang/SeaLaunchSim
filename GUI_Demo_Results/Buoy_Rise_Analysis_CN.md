# 浮筒 50 m 深释放上浮动力学 / 运动学计算

> 对象：SeaLaunchSim 浮筒波浪实验室中的竖直圆柱浮筒（`sealaunch_buoy`，r = 0.20 m，L = 1.00 m，m = 85.87 kg，质心距底面 0.30 m）。
> 工况：底面初始位于 z = −50.00 m，初速度、初角速度均为 0；释放姿态为随机抽样姿态
> roll = 32.09°、pitch = −21.20°、yaw = 37.24°（0.56 / −0.37 / 0.65 rad）。
> 环境：淡水密度 ρ = 1025 kg/m³（按海水取值），g = 9.81 m/s²；Airy/Gerstner 单波
> a = 0.28 m、T = 6.0 s、λ = 56.22 m；SDF 输入 steepness = 0.05，经波浪场归一化
> q = min(1, 0.05/(k·a)) = 1、来向 +x。
> 数据：Gazebo 11 实机 6-DOF 仿真，500 Hz 日志（`GUI_Demo_Results/buoy_rise/`），2026-12-19。

## 1. 主要结果

| 指标 | 数值 |
|---|---|
| 释放质心高度 z_com(0) | −49.763 m（底面 −50.000 m，姿态倾斜使质心抬高 0.237 m） |
| 顶面到达自由液面（开始露头）t_emerge | **34.27 s**（z_com = −0.769 m，v_z = 1.675 m/s） |
| 完全浸没匀速段 v_terminal（15–25 s 平均） | **1.450 m/s** |
| 实测最大上浮速度 v_z,max | 1.676 m/s（34.28 s，刚好在破水前） |
| 达到 99% 匀速的时间 | 1.2 s |
| 初始垂向加速度理论值 | 3.27 m/s²（F_net = 421.2 N ÷ 有效质量 128.8 kg） |
| 平滑后垂向加速度峰值 | 3.83 m/s²（0.27 s，含姿态扶正与附加质量瞬态） |
| 破水后最大过冲 z_com,max | +0.090 m（35.09 s，相对静平衡 −0.367 m 过冲约 0.46 m） |
| 末 10 s 质心平均高度 z_com | −0.342 m；标准差 0.225 m；峰峰值 0.624 m |
| 末 10 s 升沉主周期 | 6.02 s（与波浪周期 6.00 s 一致，随波升沉） |
| 末态浸没比 | 0.695（静平衡理论值 2/3 = 0.667） |
| 姿态 | roll 32.09° → −0.32°；pitch −21.20° → −0.94°；yaw 自由缓慢旋转（初值 37.2°） |
| 水平漂移 | 最大 0.281 m（35.48 s）；末值 0.191 m |

**阶段划分**
1. **0–1.2 s 起动段**：浮力 1263.6 N − 重力 842.4 N = 421.2 N；全浸没附加质量 42.935 kg；垂向速度由 0 快速升至约 1.45 m/s，同时初始 32° 横滚 / −21° 纵倾在浮心—重心恢复力矩作用下迅速扶正。
2. **1.2–34.0 s 匀速上浮段**：阻力（Morison 条带阻力 + 线性阻尼）与净浮力平衡，v_z ≈ 1.45 m/s；由于修正了波浪轨道速度的深度衰减 exp(kz)，50 m 深处波浪扰动可忽略，上浮近似等速；质心升高约 49 m。
3. **34.27 s 破水**：运动方向顶面（z_top = z_bottom + L·a_z）先穿出自由液面，浸没比由 1 开始下降；此时浮力尚未立即减小，垂向速度在 34.28 s 达到峰值 1.68 m/s。
4. **34.3–57.0 s 水面运动**：浮力随浸没长度快速下降，形成强恢复力；浮筒先过冲到 z_com ≈ +0.09 m，随后在静平衡 z_com ≈ −0.367 m 附近做衰减升沉，最终叠加在 6 s 波浪升沉上（末 10 s 峰峰值 0.62 m）。roll/pitch 分别以约 0.4°/0.9° 的残余幅值随波微摆；yaw 无恢复力矩而自由转动。

## 2. 坐标系与运动学

取世界系 z 轴向上，静水面 z = 0。

- 浮筒底面中心 r_B；体轴 a = R e_z（圆柱对称轴、指向顶面）；质心偏置 l_c = 0.30 m。
- 质心：r_C = r_B + l_c a；浮筒底面：r_B = r_C − l_c a。
- 刚体姿态 R ∈ SO(3)，角速度 ω；运动学：

  `ṙ_C = v_C`，`Ṙ = [ω]× R`，`v(p) = v_C + ω × (p − r_C)`

- 浮心（浸没段形心）：r_Buoy = r_B + (L_sub/2) a。
- 顶面高度：z_top = z_B + L a_z，a_z = (R e_z)·e_z = cosφ cosθ（roll φ、pitch θ）。
- 记录量中的 `roll/pitch/yaw` 由 `WorldPose().Rot().Euler()` 给出；`z_com` 为 Gazebo 的 `WorldInertialPose`。

## 3. 动力学方程（6-DOF）

### 3.1 平动

`(m + m_a) a_C = F_g + F_b + F_D + F_damp`

其中 `m = 85.87 kg`，附加质量 `m_a = 0.5 m = 42.935 kg`（全浸没段），有效质量 128.805 kg。

### 3.2 转动

`(I_w + I_a I_3) α + ω × (I_w ω) = τ_b + τ_D + τ_damp`

- 体惯性 `I_body = diag(8.015, 8.015, 1.717) kg·m²`（SDF 给定）；
- `I_w = R I_body Rᵀ`；
- 附加转动惯量 `I_a = 0.5 m_a (L²/12 + r²/4) = 2.004 kg·m²`。

### 3.3 重力与浮力

`F_g = (0, 0, −mg)`

自由液面高度 η(x,y,t) 取在质心正上方（与插件一致）：

`θ = k(d_x x + d_y y) − ωt + φ`，`η = a cosθ`

`k = ω²/g = 0.1118 m⁻¹`，`ω = 2π/T = 1.0472 rad/s`，`d = (1, 0)`，`a = 0.28 m`。

浸没长度与排水体积：

`L_sub = clip((η − z_B) / a_z, 0, L)`，`V_sub = π r² L_sub`

`F_b = (0, 0, ρ g π r² L_sub)`，`τ_b = (r_Buoy − r_C) × F_b`

全浸没时 `L_sub = 1.0 m`：`F_b = 1263.6 N`，净浮力 421.2 N；静浮平衡：

`L_sub,eq = m/(ρ π r²) = 0.6667 m`，`z_com,eq = 0.30 − 0.6667 = −0.3667 m`。

初稳性高：`GM = KB + BM − KG = 0.333 + r²/(4×0.667) − 0.30 = 0.0483 m > 0`，故小倾角下可自扶正；但 GM 仅 4.8 cm，大倾角释放可能先侧卧（见 §5）。

### 3.4 阻力：8 条带 Morison 公式

沿浸没段取 8 个条带，`Δs = L/8`，`s_j = (j+0.5)Δs`，`p_j = r_B + s_j a`：

`v_j = v_C + ω × (p_j − r_C)`

`v_f,j = e^{k z_j} a q ω (d_x cosθ_j, d_y cosθ_j, sinθ_j)`，q = 1（深水轨道速度，按 exp(kz) 衰减；50 m 深处仅剩 0.37%）

`ΔF_D,j = −½ ρ C_D D Δs · |v_j − v_f,j| (v_j − v_f,j)`，`D = 2r = 0.4 m`，`C_D = 0.9`

`F_D = Σ_j ΔF_D,j`，`τ_D = Σ_j (p_j − r_C) × ΔF_D,j`

### 3.5 附加质量、线性/角阻尼

`F_add = −m_a a_C`（已并入左端有效质量）；`τ_add = −I_a α`（并入左端有效转动惯量）

`F_damp = −c_L (v_C − v_f,C)`，`c_L = 25 N·s/m`

`τ_damp = −c_ω ω`，`c_ω = 6 N·m·s/rad`

力/力矩限幅：`|F| ≤ 8mg = 6739 N`，`|τ| ≤ 250 N·m`。

### 3.6 匀速上浮解析校核

全浸没、竖直匀速时：

`ρgπr²L − mg = c_L v + ½ρ C_D D L v²`

即 `421.2 = 25 v + 184.5 v²` → **v = 1.44 m/s**；与 15–25 s 仿真实测 1.450 m/s 一致。

## 4. 数值实现与验证

### 4.1 Gazebo 实机

- 世界：`src/sealaunch_sim/sealaunch_gazebo/worlds/sealaunch_buoy_rise_view.world`（由 `sealaunch_buoy_lab.world` 拷贝，世界名改为 `sealaunch_buoy_rise_view`，浮筒 `<pose>` 改为 `0 0 -50 0.56 -0.37 0.65`，其余波浪/岛屿/材质相同）。
- 插件新增 CSV 高频日志：`SEALAUNCH_BUOY_LOG=/tmp/buoy_rise.csv`（或模型 SDF `<log_csv>`），500 Hz、28487 行、21 列，见 `buoy_rise/buoy_rise_gazebo.csv`。
- 运行（无头、无界面，仅物理）：

```bash
source /opt/ros/noetic/setup.bash && source /root/sealaunch_ws/devel/setup.bash
SEALAUNCH_BUOY_LOG=/tmp/buoy_rise.csv \
  timeout -s INT 85 roslaunch sealaunch_gazebo sealaunch_buoy_lab.launch \
  world_name:=sealaunch_buoy_rise_view gui:=false paused:=false
```

- 启动到 56.97 s（57 s 仿真）耗时约 85 s 墙钟，覆盖破水后约 22.7 s 水面运动。
- 附：把插件 `FluidVelocity` 的波浪轨道速度补上 `exp(kz)` 深度衰减后重跑；若不衰减，50 m 深处仍会叠加 ±0.28 m/s 的 6 s 周期伪振荡。

### 4.2 独立 6-DOF 数值积分对照

`GUI_Demo_Results/scripts/simulate_buoy_rise.py` 用同一组方程（RK4，dt = 4 ms）独立积分，用于核对 Gazebo 结果与随机姿态影响：

| 工况 | 初始 roll/pitch | 露头时间 | 15–25 s v_z | 末态 roll/pitch | 末段 z_com |
|---|---|---|---|---|---|
| Gazebo（A，主曲线） | 32.1° / −21.2° | 34.27 s | 1.450 m/s | −0.3° / −0.9° | −0.342 m |
| ODE A | 32.1° / −21.2° | 34.34 s | 1.445 m/s | 0.0° / 0.0° | −0.316 m |
| ODE B（大倾角） | 65.9° / 29.8° | 78.96 s | 侧卧段 v_z ≈ 0.64 m/s | 0.0° / 0.0° | −0.40 m |
| ODE C（大倾角） | −48.7° / −35.5° | 78.74 s | 侧卧段 v_z ≈ 0.64 m/s | 0.0° / 0.0° | −0.40 m |

- A 工况 ODE 与 Gazebo 的露头时间差 0.07 s、匀速段速度差 0.005 m/s、末段平均高度差 0.026 m，验证了方程与实现对同一物理模型的一致性。
- B/C 说明“随机姿态”会显著影响过程：初始倾角超过约 60° 时，浮筒先转成近似横卧上浮（阻力大、速度约 0.64 m/s、露头时间约 79 s），到达水面后才重新扶正；因此工程上需限制释放姿态或增大 GM/加配重，避免侧卧上浮。A 工况（32°/−21°）代表可自扶正的常规释放姿态。

## 5. 曲线说明

1. `GUI_Demo_Results/SeaLaunchSim_浮筒50m上浮_位移速度加速度.png`
   - (上) 底面/质心垂向位移与自由液面 η(t)；红虚线为顶面破水 34.27 s。
   - (中) 垂向速度 v_z、水平速度 √(vx²+vy²)；点线为 1.45 m/s 匀速段。
   - (下) 垂向/水平加速度；加速度由日志速度中心差分 + 11 点滑动平均求得（Gazebo `WorldLinearAccel` 在第 1 步有 4.9 m/s² 的启动尖峰，已滤除；理论初始值 3.27 m/s²）。
2. `SeaLaunchSim_浮筒50m上浮_水面运动放大.png`
   - 28.5–57.0 s 近水面段放大：破水 → 第一次过冲 → 衰减 → 6 s 波浪随动升沉。
3. `SeaLaunchSim_浮筒50m上浮_姿态与轨迹.png`
   - 姿态角、水平漂移轨迹、浸没比、浮力/阻力；`yaw` 因无恢复力矩线性慢转，`roll/pitch` 在 2 s 内扶正并在水面保持 <1° 微摆。

## 6. 说明与适用边界

- 浮力按“在质心平面处的自由液面 η”计算浸没长度，未做波浪坡度修正；50 m 深处 η 的垂向影响可忽略，近水面误差为厘米级。
- 阻力为半经验 Morison 条带阻力 + 线性阻尼，未包含涡激振动、飞溅、砰击；`C_D = 0.9`、`c_L = 25`、`c_ω = 6` 与浮筒实验室调参一致。
- 静平衡吃水 0.667 m、干舷 0.333 m；因此“浮出水面”定义为**顶面开始露出自由液面**（50 m 全浸没 → 部分浸没），浮筒不会整体跃离水面；最终以约 0.695 浸没比随波浮沉。
- 随机释放姿态：主曲线为 Gazebo 中随机抽样的一组（32°/−21°/37°）；大倾角敏感性用同一 6-DOF ODE 补充（B/C）。实际随机释放建议同时检查倾角分布。

## 7. 复现与文件

```bash
python GUI_Demo_Results/scripts/simulate_buoy_rise.py \
  --out GUI_Demo_Results/buoy_rise/buoy_rise_ode.csv --t-end 62 --dt 0.004
python GUI_Demo_Results/scripts/analyze_buoy_rise.py \
  --csv GUI_Demo_Results/buoy_rise/buoy_rise_gazebo.csv \
  --out-dir GUI_Demo_Results --tag 50m
```

- 原始数据：`GUI_Demo_Results/buoy_rise/buoy_rise_gazebo.csv`（28487 行 × 21 列）、`buoy_rise_ode.csv`。
- 脚本：`scripts/simulate_buoy_rise.py`、`scripts/analyze_buoy_rise.py`；CSV 日志在 `src/sealaunch_sim/sealaunch_plugins/src/sealaunch_buoy_hydro_plugin.cc`（`SEALAUNCH_BUOY_LOG`）。

## 8. 视频：上浮过程与水面波浪场景

> 2026-12-19 更新：按用户要求，视频只使用 Gazebo 实机画面，不再使用上浮数据动画。默认波型改为 **P-M 不规则波谱**（H_s≈1.13 m，T_p≈8.5 s，3 分量），规则波优先二阶 Stokes、不规则波优先 P-M；模型顺序为 Stokes 2 阶 / Gerstner / 长涌浪 / 多向叠加 / 线性 Airy / P-M 谱 / JONSWAP。

成片（均 1920×1080，H.264，无音轨）：

| 文件 | 时长 / 帧率 | 拍摄方式 |
|---|---|---|
| `SeaLaunchSim_浮筒50m释放_Gazebo实机_上浮全过程.mp4` | 62.0 s / 10 fps | 固定广角全程记录：释放（z_com≈-49.8 m）→ 上浮 → 顶面破水（约 34.3 s）→ P-M 波中漂浮；HUD 显示 P-M 曲线与波形 |
| `SeaLaunchSim_浮筒50m释放_Gazebo实机_相机跟拍.mp4` | 22.35 s / 17 fps | 近水面相机跟拍：浮筒出水 → 过冲 → 随波升沉，浮筒保持在画面中部 |

组图：`SeaLaunchSim_浮筒50m释放_Gazebo实机_组图.png`（6 帧：释放、水下匀速、接近水面、破水、过冲/漂浮、跟拍近景）。

复现：

```bash
# 启动（含环境变量、模型路径、SEALAUNCH_FOLLOW_TOPIC 跟拍 topic）
bash GUI_Demo_Results/scripts/run_rise_gui.sh
# 录屏：xwd -id <Gazebo窗口id> 逐帧抓取，ffmpeg 将 xwd 序列转为 1920x1080 MP4（详见 Ocean_Scenes_CN / 本次会话记录）
```

- 视频为 Gazebo 11 实机窗口 `xwd` 逐帧抓取（1428×819，未合成虚构画面），仅做等比缩放与深蓝边条适配 16:9。
- 50 m 上浮的位移/速度/加速度曲线与动力学分析仍来自既有 Airy 规则波（H=0.56 m、T=6.0 s）500 Hz 数据；新视频展示默认 P-M 海况下的实际运动，二者工况不同，数值不可逐点直接对照。
- 周期与稳定性结论在 P-M 海况下同样成立：顶面破水、过冲、随后在静平衡 −0.37 m 附近随波起伏，roll/pitch 收敛到 0° 附近不倾倒。
- 浮筒参数：r=0.20 m，L=1.0 m，m=85.87 kg；浮力随浸没长度变化，Morison 阻力 + 附加质量 + 线性阻尼 + Gerstner 波场。
