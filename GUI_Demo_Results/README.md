# SeaLaunchSim 图形界面启动与案例演示

更新日期：2026-12-18（按 SeaLaunchSim 品牌重跑）  
环境：Windows 11 + WSL2（`NezhaSim-Ubuntu20.04`，Ubuntu 20.04.6 LTS）+ ROS Noetic + Gazebo 11.15.1 + WSLg 1.0.65  
工作区：`/root/sealaunch_ws`（指向本仓库根目录；`source devel/setup.bash`）  
界面：Gazebo 11 图形界面（`gzclient`），WSLg 下以 `msrdc.exe` 窗口显示；软件渲染 `LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe`。

## 1. 启动界面

```bash
# 湖面场景（默认暂停；脚本中带 paused:=false）
source /root/sealaunch_ws/devel/setup.bash
bash GUI_Demo_Results/scripts/run_gui.sh

# 波浪场景（Gerstner 波浪场）
bash GUI_Demo_Results/scripts/run_wave_gui.sh
```

`run_gui.sh` 等价于：

```bash
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch \
  world_name:=sealaunch_lake_view gui:=true paused:=false
```

`run_wave_gui.sh` 等价于：

```bash
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch \
  world_name:=sealaunch_lake_waves_view gui:=true paused:=false
```

说明：

- 首次启动约 15–25 s；`gzclient` 通过 `msrdc.exe` 显示为 `[WARN:COPY MODE] Gazebo (NezhaSim-Ubuntu20.04)` 窗口（窗口标题中的发行版名保留旧称）。
- 相机使用 `track_visual` 跟随 `sealaunch_mini`；画面提示 `Press Escape to exit Follow mode`，退出跟随会导致视角不再自动跟踪。
- `Edit ▸ Reset World` 会走 Gazebo Reset 路径并触发 IMU 断言崩溃，演示中请用“结束进程后重新 launch”代替 Reset。
- 停止场景：`bash GUI_Demo_Results/scripts/stop_sim.sh`（或 `Ctrl+C` 结束 launch 终端）。

## 2. 案例一：湖面跨介质起飞

```bash
# 终端 A（或后台）
bash GUI_Demo_Results/scripts/run_gui.sh
# 终端 B：抓 14 s GUI 帧 + 10 s 起飞遥测（1.5 s 后开始发指令）
bash GUI_Demo_Results/scripts/demo_run.sh
```

`run_demo.py` 通过 `/sealaunch_mini/command/pose` 下发 `z = 2.0 m` 悬停目标；`ground_truth/pose`、`transmedia/get_phase_sample`、`get_hydrodynamics_forces` 记录遥测。

实测结果（2026-12-18）：

| 指标 | 数值 |
| --- | --- |
| 初始状态 | z = −0.089 m，浮力 9.335 N，浸没比 0.962，SURFACE |
| 进入 ABOVE | t ≈ 0.72 s（z ≈ 0.02 m） |
| 爬升到 z > 1.9 m | t ≈ 4.10 s |
| 最终悬停高度 | z = 1.937 m（目标 2.0 m） |
| 水平漂移 | −0.033 m |
| 采样 | 178 点 / 10.0 s |
| GUI 抓帧 | 93 帧（1428×819，约 6.6 fps，14 s） |

产物（`GUI_Demo_Results/`）：

- `SeaLaunchSim_界面与案例_组图.png`：水面待机 / 跨介质出水 / 垂直爬升 / 空中悬停 四联图
- `SeaLaunchSim_起飞遥测曲线.png`：高度、浮力、浸没比曲线
- `SeaLaunchSim_GUI_界面与起飞.mp4`（8.13 s，1440×826，0.85 MB）
- `SeaLaunchSim_GUI_起飞动态图.gif`（8.13 s，1080×620，5.05 MB）
- `work/demo_takeoff.csv`：逐点遥测

## 3. 案例二：波浪环境跨介质起飞

```bash
bash GUI_Demo_Results/scripts/run_wave_gui.sh
# 另开终端
bash GUI_Demo_Results/scripts/demo_wave.sh
```

波浪场：`sealaunch_lake_waves_view.world` + `libsealaunch_wavefieldmodel_plugin.so`（Gerstner 波）。同样下发 `z = 2.0 m` 起飞指令。

实测结果（2026-12-18；与上一版相位不同，数值为本次实测）：

| 指标 | 数值 |
| --- | --- |
| 初始状态 | z = −0.246 m，波面 −0.152 m，浮力 9.73 N，浸没比 0.982 |
| 波面升沉范围 | −0.364 m ~ +0.287 m |
| 进入 ABOVE | t ≈ 0.78 s |
| 波浪力峰值 | −10.08 N（t ≈ 0.94 s，z ≈ +0.04 m，浸没比 0.17） |
| 爬升到 z > 1.9 m | t ≈ 4.36 s |
| 最终悬停高度 | z = 1.937 m；水平漂移 −0.033 m |
| 采样 | 159 点 / 10.1 s |
| GUI 抓帧 | 89 帧（1428×819，约 6.4 fps，14 s） |

产物：

- `SeaLaunchSim_波浪环境案例_组图.png`
- `SeaLaunchSim_波浪环境_遥测曲线.png`
- `SeaLaunchSim_GUI_波浪环境_起飞.mp4`（9.12 s，1440×826，1.11 MB）
- `SeaLaunchSim_GUI_波浪环境_动态图.gif`（9.06 s，1080×620，6.5 MB）
- `work/demo_wave.csv`：逐点遥测

## 4. 抓帧与后处理脚本

| 脚本 | 作用 |
| --- | --- |
| `scripts/run_gui.sh` / `run_wave_gui.sh` | 启动湖面 / 波浪 GUI 场景 |
| `scripts/demo_run.sh` / `demo_wave.sh` | 抓帧 + 遥测编排（先抓帧，1.5 s 后发指令） |
| `scripts/capture_xwd.sh` | 用 `xwininfo` 找主 Gazebo 窗口，`xwd` 连续抓帧 |
| `scripts/run_demo.py` | 下发 2.0 m 起飞指令，记录 CSV |
| `scripts/postprocess.py` / `postprocess_wave.py` | 叠加标题条、生成组图与遥测曲线 |
| `scripts/stop_sim.sh` | 结束 `roslaunch` / `gzserver` / `gzclient` 进程 |

抓帧说明：WSLg 下 `msrdc.exe` 窗口无法用 Windows GDI 抓取（得到黑屏）；用 X11 `xwd -id <window>` 抓真实 Gazebo 窗口，再用 ffmpeg 转 PNG。`postprocess*.py` 会先以 200×36 标题条覆盖 Follow-mode 提示的渲染残影。ffmpeg 编码在 Windows 端执行：

```powershell
ffmpeg -framerate 6.64 -start_number 40 -i work/proc_png/f_%04d.png ^
  -vf "scale=1440:826:flags=lanczos,format=yuv420p" -c:v libx264 -preset slow -crf 19 ^
  -movflags +faststart SeaLaunchSim_GUI_界面与起飞.mp4
```

## 5. 界面增强（HUD / 三维坐标 / 多天空主题）

`sealaunch_gui` 插件在 Gazebo 视口上叠加：

- 左上品牌卡：`SeaLaunchSim 面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台` + 开发单位 `无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司` + 开发者 `昌敏、江召兵、蔡金延、王亮、杨旭凯` + `基于上海交通大学海洋学院NezhaSim开源平台开发`（2026-12-19 起，中英文）。
- 右上天空主题标签：晴空 / 晨曦 / 黄昏 / 星夜（当前主题高亮，只读展示）。
- 左下状态卡：场景名、主题、`飞行状态 实时监测`、`坐标标注于机体上方 · 目标 z = 2.0 m`。
- 右下操作提示；机体上方黄色 3D 文字实时显示 `x / y / z`（由 Ogre `MovableText` 渲染，随位姿每 33 ms 更新）。

每个案例一套主题，通过环境变量选择；`run_gui.sh` 默认 `clear`（湖面晴空），`run_wave_gui.sh` 默认 `dusk`（波浪黄昏），可覆盖为 `dawn` / `night`：

```bash
SEALAUNCH_THEME=clear bash GUI_Demo_Results/scripts/run_gui.sh        # 湖面晴空
SEALAUNCH_THEME=dusk  bash GUI_Demo_Results/scripts/run_wave_gui.sh   # 波浪黄昏
SEALAUNCH_THEME=night bash GUI_Demo_Results/scripts/run_gui.sh        # 星夜（可选）
```

说明：WSLg 下原生 QLabel 首次绘制后不刷新（重建控件有旧像素残留），因此主题标签为只读、主题在启动时固定，保证 HUD 与天空一致；坐标由 3D 文字实时更新，不受该限制。实机截图见产物清单 `SeaLaunchSim_HUD_*.png`。

## 6. 产物清单

| 文件 | 说明 |
| --- | --- |
| `SeaLaunchSim_界面与案例_组图.png` | 湖面案例四联图（1700×1340） |
| `SeaLaunchSim_起飞遥测曲线.png` | 湖面高度/浮力/浸没比曲线（2520×1380） |
| `SeaLaunchSim_GUI_界面与起飞.mp4` | 湖面案例实机视频 |
| `SeaLaunchSim_GUI_起飞动态图.gif` | 湖面案例动图 |
| `SeaLaunchSim_波浪环境案例_组图.png` | 波浪案例四联图 |
| `SeaLaunchSim_波浪环境_遥测曲线.png` | 波浪高度/波面/浮力/波浪力/浸没比曲线 |
| `SeaLaunchSim_GUI_波浪环境_起飞.mp4` | 波浪案例实机视频 |
| `SeaLaunchSim_GUI_波浪环境_动态图.gif` | 波浪案例动图 |
| `SeaLaunchSim_浮筒HUD_v3_组图.png`、`SeaLaunchSim_浮筒HUD_v3_交互_组图.png` | 浮筒 HUD v3：最早固定广角/相机跟拍显示 + 子界面重排实机验收组图（2026-12-19） |
| `SeaLaunchSim_浮筒50m_HUD_v3_固定广角_1080p.mp4`、`SeaLaunchSim_浮筒50m_HUD_v3_相机跟拍_1080p.mp4` | 浮筒 50 m 深释放实机录屏（57 s / 1080p / 新品牌卡） |
| `SeaLaunchSim_HUD_湖面晴空_水面.png`、`SeaLaunchSim_HUD_湖面晴空_起飞.png` | 湖面晴空主题 HUD + 三维坐标标注 |
| `SeaLaunchSim_HUD_波浪黄昏_水面.png`、`SeaLaunchSim_HUD_波浪黄昏_悬停.png` | 波浪黄昏主题 HUD + 三维坐标标注 |
| `SeaLaunchSim_波浪实验室_组图.png`、`wave_lab/01_airy.png` … `07_pm.png` | 波浪实验室 7 种波型实机截图与组图（无无人机） |
| `Wave_Lab_CN.md` | 波浪实验室说明：5 规则波 + 2 波谱、切换方式、服务与实现、已知限制 |
| `work/demo_takeoff.csv`、`work/demo_wave.csv` | 遥测原始数据 |
| `scripts/smoke_test.sh` | 45 s 无头冒烟验证脚本 |
| `docs/assets/img/demo_*.png` | 文档站使用的同版截图与组图 |

## 7. 备注

- 仓库根目录 `GUI_DEMO_CN.md` 为本说明；`docs/` 为静态文档站；`work/` 中的逐帧中间文件可重新生成，仓库中保留遥测 CSV（运行日志由脚本重新生成）。
- `NezhaSim-Ubuntu20.04` 是 WSL 发行版名，属于本机环境标识，保留不变；窗口标题中的旧发行版名同理。
