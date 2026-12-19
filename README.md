<div align="center">
  <img src="docs/assets/img/logo.gif" width="300" alt="SeaLaunchSim"/>

  # SeaLaunchSim

  **An All-Domain Simulator for Sea-Surface Launch of Folding UAVs**

  **面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台**

  ROS 1 Noetic · Gazebo 11 · C++/Python

  **开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司**  
  **开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯**  
  **基于上海交通大学海洋学院NezhaSim开源平台开发**

  National Key Laboratory of Unmanned Aerial Vehicle Technology
</div>

---

## 平台简介

**SeaLaunchSim** 是面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台，服务“海面发射的折叠无人机发射过程智能控制及精细化模拟方法研究”。平台围绕折叠无人机**海面漂浮 — 跨介质出水 — 空中爬升/悬停 — 发射流程评估**，提供：

- **统一跨介质动力学**：浮力、浸没比、波浪力、阻尼/附加质量、跨介质螺旋桨推力与近水面效应；
- **波浪环境**：基于 Gerstner 波场的 `sealaunch_ocean_waves` 湖面/海面环境与波浪力探针；
- **发射过程控制**：位置/姿态控制、PSC 相位切换控制台、LEAP 实验接口与发射时序；
- **多域机器人模型**：SeaLaunch-Mini（跨介质四旋翼）、SeaLaunch-F（跨介质固定翼/复合构型）、SeaLaunch-Husky（陆-空-水下三域）、SeaLaunch-Beetle、SeaLaunch-Rocket 等；
- **硬件在环（HIL）**：PX4/MAVLink 接口与 HIL 启动文件；
- **ROS/Gazebo 工具链**：ROS topic/service 遥测、力与相位查询、GUI 与无头模式。

> 本平台基于上海交通大学海洋学院 **NezhaSim** 开源平台开发（BSD-3-Clause），并按本项目需求进行更名与适配；更名对照与保留的合规署名见 [REBRANDING.md](REBRANDING.md) 与 [NOTICE](NOTICE)。

## 快速开始

### 环境要求

- Ubuntu 20.04 + ROS Noetic（推荐在 WSL2 + WSLg 或原生 Ubuntu 中运行）
- Gazebo 11（`gazebo_ros`）
- `catkin_tools`、`rosdep`、`python3-pil.imagetk`（GUI 启动画面）
- GPU 不可用时可用软件渲染：`LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe`

### 构建

```bash
# 1. 获取仓库（目录名可按需调整；以下以 ~/sealaunch_ws 为例）
git clone https://github.com/ZhaobingJiang/SeaLaunchSim.git ~/sealaunch_ws
cd ~/sealaunch_ws

# 2. 安装系统依赖（如尚未安装 ROS Noetic / Gazebo 11，请先按官方文档安装）
rosdep update
rosdep install --from-paths src --ignore-src -r -y

# 3. 编译（跳过两个与本机无关的 HIL 包）
catkin config --skiplist rotors_hil_interface mavlink_sitl_gazebo
catkin build -j$(nproc)
source devel/setup.bash
```

> 本仓库在 `src/sealaunch_sim/` 下包含四个 ROS 包：`sealaunch_description`、`sealaunch_gazebo`、`sealaunch_plugins`、`sealaunch_gui`，以及 `third_party/` 中固定的上游依赖（详见 [src/sealaunch_sim/README.md](src/sealaunch_sim/README.md)）。

### 启动界面

```bash
source devel/setup.bash

# 湖面场景（GUI 可交互；默认暂停，点 Play 开始）
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch gui:=true paused:=false

# 波浪环境跨介质起飞（sealaunch_lake_waves_view）
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch world_name:=sealaunch_lake_waves_view gui:=true paused:=false

# 无头/服务器模式（仅 gzserver，验证用）
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch gui:=false paused:=false
```

WSLg 下如遇 OpenGL 段错误，请设置：

```bash
export LIBGL_ALWAYS_SOFTWARE=1
export GALLIUM_DRIVER=llvmpipe
```

#### 界面增强（HUD / 坐标标注 / 多天空主题）

`sealaunch_gui` 插件在 Gazebo 11 视口上叠加 SeaLaunchSim 品牌卡、天空主题标签、飞行状态卡与操作提示，并在机体上方以 3D 文字实时标注 `x / y / z` 坐标（跟随位姿每 33 ms 刷新）。每个案例默认一套天空主题，也可用环境变量覆盖：

```bash
# 湖面案例默认：晴空（clear）；可选 dawn / dusk / night
SEALAUNCH_THEME=clear bash GUI_Demo_Results/scripts/run_gui.sh

# 波浪案例默认：黄昏（dusk）
SEALAUNCH_THEME=dusk bash GUI_Demo_Results/scripts/run_wave_gui.sh
```

主题参数与实测截图见 [GUI_DEMO_CN.md](GUI_DEMO_CN.md) 第 5 节；`GUI_Demo_Results/SeaLaunchSim_HUD_*.png` 为实机截图。

#### 九场景与银河星空（可手动切换）

2026-12-18 新增 5 个海洋场景：海洋·晨曦 / 晴天 / 黄昏 / 星夜 / 银河；与 4 个湖面场景合成 9 个场景。在 Gazebo 窗口按 `1`–`9` 或点击 HUD 顶部胶囊即可切换（切换即重启世界）：

```bash
bash GUI_Demo_Results/scripts/run_scene.sh ocean_milky   # 海洋·银河
bash GUI_Demo_Results/scripts/run_scene.sh ocean_dawn    # 海洋·晨曦
```

说明与版权见 [GUI_Demo_Results/Ocean_Scenes_CN.md](GUI_Demo_Results/Ocean_Scenes_CN.md)；组图 `GUI_Demo_Results/SeaLaunchSim_海洋多场景_组图.png`。

#### 波浪实验室（无无人机，5 规则波 + 2 波谱）

纯海面场景：隐去无人机与坐标元素，选择 5 种规则波（Airy / Stokes 二阶 / Gerstner / 长涌浪 / 多向叠加）或 2 种不规则波谱（JONSWAP / P-M），3D 海面与 HUD 实时波面曲线同步更新：

```bash
bash GUI_Demo_Results/scripts/run_wave_lab.sh
```

说明见 [GUI_Demo_Results/Wave_Lab_CN.md](GUI_Demo_Results/Wave_Lab_CN.md)；组图 `GUI_Demo_Results/SeaLaunchSim_波浪实验室_组图.png`。

#### 浮筒波浪实验室（无无人机，7 种波浪 + 刚体浮筒）

在波浪实验室基础上隐去无人机与飞行坐标，加入一个竖直浮筒（r=0.20 m，L=1.0 m，m=85.87 kg，重心下移 0.20 m，GM=0.0483 m），随 5 种规则波与 2 种不规则波谱稳定漂浮；HUD 同时显示波面过程曲线与浮筒姿态：

```bash
bash GUI_Demo_Results/scripts/run_buoy_lab.sh
```

说明见 [GUI_Demo_Results/Buoy_Lab_CN.md](GUI_Demo_Results/Buoy_Lab_CN.md)；组图 `GUI_Demo_Results/SeaLaunchSim_浮筒波浪实验室_组图.png`，7 模型原始截图在 `GUI_Demo_Results/buoy_lab/`。

#### 浮筒 50 m 深释放上浮分析

用同一浮筒从水下 50 m、随机姿态释放，计算上浮动力学/运动学方程并绘制位移、速度、加速度曲线，直到顶面破水并在 Airy 波浪中随波升沉。Gazebo 实机 500 Hz 数据（28487 行）与独立 RK4 6-DOF 积分为互验；主曲线与姿态/轨迹、水面放大图在 `GUI_Demo_Results/buoy_rise/`：

```bash
python GUI_Demo_Results/scripts/simulate_buoy_rise.py --out GUI_Demo_Results/buoy_rise/buoy_rise_ode.csv --t-end 62 --dt 0.004
python GUI_Demo_Results/scripts/analyze_buoy_rise.py --csv GUI_Demo_Results/buoy_rise/buoy_rise_gazebo.csv --out-dir GUI_Demo_Results --tag 50m
```

主结果：初始 32.1°/−21.2° 倾斜释放，1.2 s 达到 99% 匀速（1.45 m/s），**34.27 s 顶面破水**，过冲至 z_com=+0.09 m 后在静平衡 −0.37 m 附近随 6 s 波浪升沉（末 10 s 峰峰值 0.62 m），roll/pitch 最终 −0.3°/−0.9°。完整方程、参数与随机姿态敏感性见 [GUI_Demo_Results/Buoy_Rise_Analysis_CN.md](GUI_Demo_Results/Buoy_Rise_Analysis_CN.md)。

Gazebo 实机视频（1920×1080，默认 P-M 不规则波谱，H_s≈1.13 m / T_p≈8.5 s）：`GUI_Demo_Results/SeaLaunchSim_浮筒50m释放_Gazebo实机_上浮全过程.mp4`（62 s，10 fps，fixed 广角全程记录 -50 m → 破水 → 随波漂浮）与 `..._相机跟拍.mp4`（22.35 s，17 fps，近水面相机跟拍段）；组图见 `SeaLaunchSim_浮筒50m释放_Gazebo实机_组图.png`。复现：`bash GUI_Demo_Results/scripts/run_rise_gui.sh`（自动设置 GPU/模型路径与跟拍 topic；建议先等 HUD 就绪再录屏）。此前的数据动画视频已废弃，不再交付。

#### 浮筒深释放 HUD v3（2026-12-19，当前）

**保留最早版「固定广角 / 相机跟拍」显示效果 + 子界面重新布局**：

- **固定广角（默认）**：世界固定机位 `(-4.5, -4.5, 0.50)` 只转向浮筒（最早 12:20 视频机位）；亮蓝 SkyX 水体、不按深度改背景/补光；深水为远处小浮筒，上浮逐渐变大，水面约 110 px 居中（绿岛/白云/海面）。
- **相机跟拍（`C` / 抽屉按钮）**：`(bx-4.5, by-4.5, max(0.50, bz+0.50))` 随浮筒平移、眼高 0.50 m；水面与最早跟拍片段同构图，浮筒居中。
- **子界面重排**：左侧 **波浪模型菜单 216×252 @ (10,140)**（两列 7 胶囊 + 当前波型读数，替代顶部胶囊行）；遥测 **360×620** @ (W−372,54)；品牌 520×122 @ (8,10)（2026-12-19 新署名版）；跟随状态卡 304×184（贴浮筒左侧）；波面参数卡 436×256 @ (14,H−268)；右上「面板」按钮 → **开关抽屉 300×226** @ (W−312,50)：`T` 遥测曲线、`F` 状态卡、`W` 波面与参数、`B` 品牌标题；`C` 相机 固定广角 ↔ 相机跟拍；`1–7`/点菜单切换波型（默认 P-M）。
- v2 的深蓝背景、SkyX 深度切换、三盏水下补光、青色水线环、近距 3/4 机位、相机插值已全部移除（回到最早显示）。
- 成片：`GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD_v3_固定广角_1080p.mp4`（57.06 s）、`..._HUD_v3_相机跟拍_1080p.mp4`（57.05 s）；组图 `GUI_Demo_Results/SeaLaunchSim_浮筒HUD_v3_组图.png`、`SeaLaunchSim_浮筒HUD_v3_交互_组图.png`；原始帧 `GUI_Demo_Results/hud_v3/`；设计/验收见 [GUI_Demo_Results/Buoy_HUD_v3_CN.md](GUI_Demo_Results/Buoy_HUD_v3_CN.md)。

#### 浮筒深释放 HUD 重设计 v2（2026-12-19，历史）

**固定广角 + 窄遥测 + 波面参数卡 + 可显隐子面板**：

- **固定广角（默认）**：恢复原 (-4.5,-4.5) 方位与 6.4 m 定距，随浮筒升降并近水面平滑抬高恢复 SkyX；-50 m 深水到水面全程可见，浮筒实拍约 100–120 px；近距跟拍（+3.30,+3.90,+1.55 m）保留为可选相机，`C` 或面板按钮切换。
- **右侧遥测 448×620**（约 31% 宽）：z、v_z/|v_h|、a_z/|a_h|、roll/pitch/yaw 四图，破水自动标记，60 s 滑动。
- **左下波面参数卡 436×256**：模型/谱公式、实时 η(0,t)、Hs/Tp/λ/a/scale/Δθ/主向/S、150 柱实时曲线；7 波型同步切换（默认 P-M）。
- **跟随状态卡 304×184**：`Camera::Project` 投影 + 平滑 + 箭头；高度、垂速、加速度、浸没比、姿态、浮力、水下/水上占比。
- **开关面板**（`P`/`Tab`/点“面板”）：`T` 遥测、`F` 状态卡、`W` 波面与参数、`B` 品牌标题；`C` 固定广角/近距跟拍；点击复选框/按钮与快捷键均实测。

```bash
bash GUI_Demo_Results/scripts/run_rise_gui.sh
```

成片 `GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD重设计_1080p.mp4`（58.6 s，25 fps，1080p），主组图 `GUI_Demo_Results/SeaLaunchSim_浮筒HUD重设计_组图.png`，开关面板组图 `GUI_Demo_Results/SeaLaunchSim_浮筒HUD_开关面板_组图.png`，原始截帧 `GUI_Demo_Results/hud_v2/`。数据来自 5 个 50 Hz Gazebo topic `buoy/telemetry/{position,velocity,acceleration,attitude,aux}`；完整设计、数据契约、复现、验收与已知限制见 [GUI_Demo_Results/Buoy_HUD_CN.md](GUI_Demo_Results/Buoy_HUD_CN.md)。波浪实验室 / 浮筒波浪实验室自动隐藏遥测面板，保留品牌卡、胶囊与波面参数卡（面板中 T/F 与相机按钮灰显“仅浮筒场景”；回归通过）。

#### 典型案例

```bash
# SeaLaunch-Mini 海面漂浮 → 跨介质出水 → 悬停（本仓库 GUI 演示案例）
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch gui:=true paused:=false
# 另一个终端：发布目标高度 z=2.0 m 指令并记录遥测
python3 GUI_Demo_Results/scripts/run_demo.py

# 波浪环境同流程
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch world_name:=sealaunch_lake_waves_view gui:=true paused:=false

# SeaLaunch-F / Husky / HIL / PSC
roslaunch sealaunch_gazebo sealaunch_f.launch
roslaunch sealaunch_gazebo sealaunch_mini_psc_trial.launch
roslaunch sealaunch_gazebo sealaunch_husky/sealaunch_husky.launch
roslaunch sealaunch_gazebo sealaunch_husky/sealaunch_husky_UGV_UAV_UUV.launch
roslaunch sealaunch_gazebo sealaunch_f_hitl.launch
```

> 说明：`sealaunch_mini` 的机体 DAE/STL 默认从 `/root/sealaunch_meshes/` 读取（沿用上游部署方式）。如未创建该目录，请执行：
>
> ```bash
> sudo mkdir -p /root/sealaunch_meshes
> sudo cp -r src/sealaunch_sim/sealaunch_description/sealaunch_mini/meshes/* /root/sealaunch_meshes/
> ```
>
> 也可在 xacro 中改为 `$(find sealaunch_description)/sealaunch_mini/meshes/...`（见“已知事项”）。

## 目录结构

```text
.
├── docs/                         # 项目文档站（index / architecture / robots / tutorials / installation）
├── GUI_Demo_Results/             # 界面启动与两个案例的截图、组图、GIF/MP4、遥测数据与脚本
├── GUI_DEMO_CN.md                # 界面启动与案例复现说明
├── INSTALL_VERIFICATION_CN.md    # 安装与验证记录
├── NOTICE / REBRANDING.md        # 上游署名与更名对照
└── src/sealaunch_sim/
    ├── sealaunch_description/    # URDF/Xacro、网格、贴图
    ├── sealaunch_gazebo/         # world、launch、模型、启动画面、脚本
    ├── sealaunch_plugins/        # C++ Gazebo 插件（流体动力/波浪/相位/电机等）
    ├── docs/tutorials/           # 7 篇分步教程
    ├── third_party/              # 固定的上游依赖
    └── sealaunch.repos           # vcstool 清单
```

## 核心 ROS 接口（SeaLaunch-Mini 示例）

| 类型 | 名称 | 用途 |
|---|---|---|
| Topic | `/sealaunch_mini/ground_truth/pose` | 世界系位姿 |
| Topic | `/sealaunch_mini/command/pose` | 位置目标（`geometry_msgs/PoseStamped`） |
| Topic | `/sealaunch_mini/transmedia/phase` | 相位切换状态 |
| Service | `/sealaunch_mini/transmedia/get_phase_sample` | 查询相位/浸没比/水面高度 |
| Service | `/sealaunch_mini/get_hydrodynamics_forces` | 查询浮力、波浪力、阻尼、附加质量等 |
| Service | `/sealaunch_mini/transmedia/set_phase` | 切换介质相位 |

更多机器人、世界与接口见 [docs/](docs/index.html) 与 [src/sealaunch_sim/README.md](src/sealaunch_sim/README.md)。

## 验证材料

- [GUI_DEMO_CN.md](GUI_DEMO_CN.md)：GUI 界面启动、湖面场景起飞与波浪环境起飞的复现步骤；
- [GUI_Demo_Results/README.md](GUI_Demo_Results/README.md)：截图、组图、动态图/视频、遥测曲线与数据说明；
- [INSTALL_VERIFICATION_CN.md](INSTALL_VERIFICATION_CN.md)：安装、构建、无头验证与 GUI 验证记录。

## 已知事项

- `sealaunch_mini` 的 `sealaunch_mini_base.xacro` 仍保留上游 `/root/sealaunch_meshes/...` 绝对路径；首次部署请按“快速开始”复制网格目录，或改为 `$(find sealaunch_description)/...` 相对路径（修改后无需重新编译，重启 launch 即可）。
- 本机通过 WSL2 + WSLg 运行 GUI；纯软件渲染下实时率约 0.6–1.0，不影响功能验证。
- `Edit ▸ Reset World` 会触发 Gazebo 的 `Reset` 路径（含 IMU 断言崩溃风险），演示中请用“重启 launch”代替 Reset。
- 上游论文中的“NezhaSim2”多后端版本不属于本 ROS 1/Gazebo 11 分支，相关占位内容已从文档中移除。

## 上游论文与引用

本平台基于以下上游工作；引用原方法时请保留原论文引用：

```bibtex
@article{wang2026nezhasim,
  author  = {Wang, Jiaqing and Hu, Ruixuan and Bai, Yulin and Wang, Dongping and Zhou, Hexiong and Zeng, Zheng},
  title   = {NezhaSim: Bridging Air, Land and Ocean Through {ROS}},
  journal = {IEEE Transactions on Automation Science and Engineering},
  year    = {2026},
  doi     = {10.1109/TASE.2026.3755737}
}
```

本项目层面的署名：

- **开发单位**：无人飞行器技术全国重点实验室（National Key Laboratory of Unmanned Aerial Vehicle Technology） & 南京欧帕提亚信息科技有限公司；
- **开发者**：昌敏、江召兵、蔡金延、王亮、杨旭凯；
- **开源平台归因**：基于上海交通大学海洋学院NezhaSim开源平台开发。

## 许可

BSD 3-Clause。原版权与许可文本保留在 [LICENSE](LICENSE) 和 [src/sealaunch_sim/LICENSE](src/sealaunch_sim/LICENSE)；衍生说明见 [NOTICE](NOTICE)。
