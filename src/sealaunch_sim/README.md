<div align="center">
  <img src="sealaunch_gazebo/mesh/logo.gif" width="220" alt="SeaLaunchSim"/>

  # SeaLaunchSim Core (ROS 1 / Gazebo 11)

  **面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台** — ROS 1 Noetic / Gazebo 11 implementation  
  **开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司**  
  **开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯**  
  **基于上海交通大学海洋学院NezhaSim开源平台开发**  
  National Key Laboratory of Unmanned Aerial Vehicle Technology
</div>

---

## 概述

本目录是 SeaLaunchSim 的 ROS 1 / Gazebo 11 核心工作区，面向海面发射折叠无人机的跨介质全流程仿真：海面漂浮、跨介质出水、空中爬升与悬停。包含四个 ROS 包、跨介质流体动力/波浪/相位插件、SeaLaunch 系列机器人模型、湖面/波浪/海洋场景与 GUI/无头 launch。

> 本工作区基于上海交通大学海洋学院 NezhaSim 开源平台开发并适配；上游署名与许可见仓库根目录 `NOTICE` 与 `LICENSE`，更名对照见 `REBRANDING.md`。

## 包结构

| 包 | 内容 |
|---|---|
| [`sealaunch_description`](sealaunch_description/) | URDF/Xacro 机器人模型、网格、贴图与共享 Xacro 宏库；模型约定见其 [README](sealaunch_description/README.md)。 |
| [`sealaunch_gazebo`](sealaunch_gazebo/) | Gazebo world、模型、launch、启动画面与控制/工具脚本。 |
| [`sealaunch_plugins`](sealaunch_plugins/) | C++ Gazebo 插件：统一流体动力、浮力、波浪场、跨介质阻力、电机模型、相位切换、MAVLink 桥接等。 |
| [`sealaunch_gui`](sealaunch_gui/) | GUI 插件：品牌/状态 HUD、天空主题（`SEALAUNCH_THEME`）与机体上方 3D 坐标标注（`MovableText`）。 |

## 环境要求

- Ubuntu 20.04 + ROS Noetic
- Gazebo 11（`gazebo_ros`）
- `catkin_tools`、`rosdep`
- GUI 启动画面：`python3-pil.imagetk`（WSLg 下另需 `x11-apps`/`xwd` 等可选工具）

## 构建

本工作区提供四个 SeaLaunch ROS 包与 `third_party/` 中固定的上游依赖。ROS Noetic 的 UUV 移植版已随仓库提供，其余仓库为子模块/固定版本；版本记录在 [`sealaunch.repos`](sealaunch.repos)。

```bash
# 1. 进入工作空间（示例：~/sealaunch_ws）
cd ~/sealaunch_ws

# 2. 安装依赖
rosdep install --from-paths src --ignore-src -r -y

# 3. 编译（跳过与本机无关的两个 HIL 包）
catkin config --skiplist rotors_hil_interface mavlink_sitl_gazebo
catkin build -j$(nproc)
source devel/setup.bash
```

## 快速启动

```bash
source devel/setup.bash

# 湖面场景（SeaLaunch-Mini 跨介质四旋翼；默认暂停）
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch world_name:=sealaunch_lake_waves_view

# SeaLaunch-F 跨介质固定翼/复合构型
roslaunch sealaunch_gazebo sealaunch_f.launch
roslaunch sealaunch_gazebo sealaunch_f_hitl.launch     # PX4 / MAVLink HIL

# Husky 多域（陆 + 空 + 水下）
roslaunch sealaunch_gazebo sealaunch_husky/sealaunch_husky.launch
roslaunch sealaunch_gazebo sealaunch_husky/sealaunch_husky_UGV_UAV_UUV.launch

# ROV 探照灯与海洋场景
roslaunch sealaunch_gazebo spotlight/rexrov_lake.launch
roslaunch sealaunch_gazebo ocean_world.launch
```

> `sealaunch_mini` 机体网格默认从 `/root/sealaunch_meshes/` 读取，首次部署请复制网格：
> `sudo mkdir -p /root/sealaunch_meshes && sudo cp -r src/sealaunch_sim/sealaunch_description/sealaunch_mini/meshes/* /root/sealaunch_meshes/`

## 教程

`docs/tutorials/` 提供从首次启动到 HIL 的分步教程：

1. [Getting started](docs/tutorials/01-getting-started.md) — 首次启动、Gazebo 与 ROS 图
2. [Worlds & robots](docs/tutorials/02-worlds-and-robots.md) — 选择机器人与场景
3. [Transmedium take-off](docs/tutorials/03-transmedium-takeoff.md) — 发布跨介质起飞指令
4. [Triple-domain Husky](docs/tutorials/04-triple-domain-husky.md) — 陆-空-水下三域模型
5. [Underwater control](docs/tutorials/05-underwater-control.md) — 推进器发现与控制
6. [Inspecting forces](docs/tutorials/06-inspecting-forces.md) — 力与相位接口
7. [Hardware-in-the-loop](docs/tutorials/07-hardware-in-the-loop.md) — PX4 硬件在环（进阶）

## 机器人模型

| 模型 | 域 | 说明 |
|---|---|---|
| `sealaunch_mini` | 空 + 水下 | 跨介质四旋翼，Xacro 约定参考模型 |
| `sealaunch_mini_cam` | 空 + 水下 | 带机载相机的 `sealaunch_mini` |
| `sealaunch_f` / `sealaunch_f_mav` | 空 + 水下 | SeaLaunch-F；`_mav` 增加 PX4/MAVLink 接口 |
| `sealaunch_husky` / `sealaunch_husky1` | 陆 + 空 + 水下 | Husky UGV 承载 UAV/UUV 载荷 |
| `sealaunch_rocket` | 空 + 水下 | 火箭式跨介质体 |
| `rexrov_spotlight` / `spotlight` | 水下 | 带关节探照灯的 RexROV |
| `iris` | 空 | 上游 RotorS 参考四旋翼 |
| `sealaunch_gantry_distance` / `sealaunch_gantry_velocity` | 试验台 | 力/参数辨识用约束龙门架 |
| `sealaunch_beetle` | 空 + 水下 | 实验模型（网格不完整） |

共享 Xacro 位于 `sealaunch_description/common/`（UAV 宏）与 `sealaunch_description/underwater_components/`（UUV 传感器/片段宏）。

## 主要接口（`sealaunch_mini`）

- 位姿：`/sealaunch_mini/ground_truth/pose`（`geometry_msgs/Pose`）
- 目标：`/sealaunch_mini/command/pose`（`geometry_msgs/PoseStamped`）
- 相位：`/sealaunch_mini/transmedia/get_phase_sample`、`/sealaunch_mini/transmedia/set_phase`
- 水动力：`/sealaunch_mini/get_hydrodynamics_forces`（浮力、波浪力、阻尼、附加质量、浸没比）
- 控制：`/sealaunch_mini/lee_position_controller_node`、`/sealaunch_mini/odometry_sensor1/odometry`

## 上游与许可

本项目基于上海交通大学海洋学院 NezhaSim 开源平台开发（IEEE TASE 2026, DOI 10.1109/TASE.2026.3755737）并作更名与适配，原 BSD-3-Clause 许可与署名保留于 `LICENSE`、`NOTICE`。
