# SeaLaunchSim 安装与验证记录（Windows / WSL2）

日期：2026-12-18  
仓库路径：`D:\项目\昌敏-漂浮式无人机\2026年度开放基金-无人飞行器技术全国重点实验室\NezhaSim-An-All-Domain-Simulator`  
上游仓库：<https://github.com/panzerjagerWang/NezhaSim-An-All-Domain-Simulator>  
更名说明：本仓库按项目建议书要求，由上海交通大学 **NezhaSim** 代码库更名并适配为 **SeaLaunchSim**；原始版权、BSD-3-Clause 许可与论文引用保留在 `NOTICE`、`LICENSE` 与 `REBRANDING.md`。

## 1. 获取与安装

- 上游源码通过 `gh-proxy.com` 镜像下载 `main` 分支归档（约 215 MB），解压到本目录；子模块 `asv_wave_sim`、`uuv_simulator-noetic`、`mav_comm`、`rotors_simulator` 等从 GitHub 镜像补齐。
- 因本机为 Windows，采用 **WSL2 + Ubuntu 20.04**（发行版名 `NezhaSim-Ubuntu20.04`，根文件系统 `D:\WSL\NezhaSim-Ubuntu20.04\ext4.vhdx`）：
  - ROS Noetic + Gazebo 11.15.1 + `catkin_tools` + `rosdep` 依赖；
  - 工作区软链 `/root/sealaunch_ws` → 本仓库；
  - 模型网格拷贝到 `/root/sealaunch_meshes`（xacro 通过 `SEALAUNCH_MESH_ROOT` 默认指向该目录，避免中文路径导致的 DAE 解码问题）。
- Python 依赖：`numpy`、`matplotlib`、`Pillow`（含 `python3-pil.imagetk` 供 Gazebo 启动画面使用）。

## 2. 构建

```bash
source /opt/ros/noetic/setup.bash
cd /root/sealaunch_ws
catkin config --skiplist rotors_hil_interface mavlink_sitl_gazebo
catkin build -j6
```

更名后全量重建结果（2026-12-18）：

- **All 56 packages succeeded**，0 failed，耗时 **23 min 51.2 s**；
- 生成 15 个核心插件库：`libsealaunch_buoyant_object_plugin.so`、`libsealaunch_mavlink_interface_plugin.so`、`libsealaunch_motor_model_plugin.so`、`libsealaunch_phase_switch_plugin.so`、`libsealaunch_robot_state_plugin.so`、`libsealaunch_step_timer_plugin.so`、`libsealaunch_surface_plugin.so`、`libsealaunch_terrain_detector_plugin.so`、`libsealaunch_transmedia_drag_plugin.so`、`libsealaunch_underwater_object_plugin.so`、`libsealaunch_unified_hydrodynamics_plugin.so`、`libsealaunch_wavefieldmodel_plugin.so`、`libsealaunch_wavefield_plugin.so`、`libsealaunch_wave_probe_plugin.so`、`libsealaunch_wheel_efficiency_plugin.so`。
- 构建日志：`D:\NezhaSim_setup\rebrand_build.log`（仓库外）。

## 3. 无头冒烟验证

`GUI_Demo_Results/scripts/smoke_test.sh`（45 s，无 GUI）：启动 `sealaunch_mini_lake.launch gui:=false paused:=false`，日志写到 `GUI_Demo_Results/work/smoke_launch.log`。

- 节点就绪：`/gazebo`、`/sealaunch_mini/lee_position_controller_node` 等；
- 话题就绪：`/sealaunch_mini/ground_truth/pose`、`/sealaunch_mini/odometry_sensor1/odometry`、`/sealaunch_mini/transmedia/phase`、`/sealaunch_mini/command/pose`；
- 服务就绪：`/sealaunch_mini/get_hydrodynamics_forces`、`/sealaunch_mini/transmedia/get_phase_sample`；
- 唯一报错为无害的 `GetModelState: model [lake] does not exist`（启动瞬间世界模型尚未生成，稍后恢复）。

## 4. GUI 验证（WSLg）

WSLg 版本 1.0.65，`DISPLAY=:0`，`xdpyinfo` 1440×900；Mesa D3D12 仅 GL 3.1，`gzclient` 需 `LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe` 才能稳定运行。

- 湖面案例：`sealaunch_lake_view`，SeaLaunch-Mini 从 z = −0.089 m 漂浮 → 0.72 s 进入 ABOVE → 4.10 s 达到 z > 1.9 m → 稳定悬停 1.937 m，水平漂移 −0.033 m；178 采样点 / 10.0 s；93 帧 GUI 抓帧。
- 波浪案例：`sealaunch_lake_waves_view`（Gerstner 波），z = −0.246 m → 0.78 s 进入 ABOVE → 4.36 s 达到 z > 1.9 m → 稳定 1.937 m；波浪力峰值 −10.08 N（t ≈ 0.94 s）；159 采样点 / 10.1 s；89 帧 GUI 抓帧。
- 图像/视频/遥测产物与复现命令见 `GUI_Demo_Results/README.md` 与 `GUI_DEMO_CN.md`。

## 5. 改名验证

- 源码、xacro、world、launch、CMake、package.xml、头文件、脚本、文档与品牌资源中，`NezhaSim` → `SeaLaunchSim`、`Nezha` → `SeaLaunch`、`Nezha Lab` → 无人飞行器技术全国重点实验室。
- 实验室英文署名统一为：**National Key Laboratory of Unmanned Aerial Vehicle Technology / 无人飞行器技术全国重点实验室**。
- 2026-12-19 品牌更新：中文平台全称改为 **面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台**；开发单位为 **无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司**；开发者为 **昌敏、江召兵、蔡金延、王亮、杨旭凯**；logo 最底端与文档页脚加入 **基于上海交通大学海洋学院NezhaSim开源平台开发**。新 logo（1024 方形 + 512 GIF）与 HUD 品牌卡（`brand_wave.png` 520×122、`brand.png` 436×105）由 `GUI_Demo_Results/scripts/make_logo_brand.py` 重生成，`catkin build sealaunch_gui --no-deps` 与 GUI 实拍复查通过（实拍样张 `GUI_Demo_Results/hud_v3/brand_2026-12-19_hud.png`）。
- 构建验证：56 个包全部通过；无头与 GUI 两个案例均用新命名重新运行通过。
- 保留旧称的位置（有意保留，属合规/历史记录）：`NOTICE`、`LICENSE`、`REBRANDING.md`、根 README 的“上游来源”与论文引用、本文档与旧版备份；`NezhaSim-Ubuntu20.04` 为本机 WSL 发行版名，未改。`docs/` 页脚与 logo 已改为“基于上海交通大学海洋学院NezhaSim开源平台开发”。
- 模型贴图 `sealaunch_tex1.png` / `sealaunch_tex1_reverse.png` 已替换为实验室新署名，`docs/assets/img/` 与 `GUI_Demo_Results/` 中全部案例截图/视频均为新品牌重跑版。

## 6. 已知问题与处理

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| `catkin build` 报 `GTestTargets.cmake` 在 Anaconda 下 | WSL 继承了 Windows `PATH` | `/etc/wsl.conf` 写 `appendWindowsPath=false`，重进 WSL |
| `gzclient` 启动段错误 | WSLg Mesa D3D12 与 Gazebo 11 不兼容 | `LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe` |
| 机体不可见 / 贴图丢失 | 中文仓库路径导致 DAE 纹理路径解码失败 | 网格拷贝到 `/root/sealaunch_meshes`，xacro 使用 `SEALAUNCH_MESH_ROOT` |
| `Reset World` 后 gzserver 崩溃 | Gazebo Reset 触发 IMU 断言 | 用重启 launch 代替 Reset |
| `set -u` 下 source ROS 报 `ROS_DISTRO: unbound variable` | ROS setup 脚本未定义变量 | 脚本用 `set +u` |
| Windows GDI 抓 WSLg 窗口为黑屏 | `msrdc.exe` 为远程桌面窗口 | 用 X11 `xwd` 抓 Gazebo 窗口 |
