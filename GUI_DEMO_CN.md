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

## 5. 界面增强：Ogre HUD、三维坐标标注、九场景与银河星空

2026-12-18 新增独立 GUI 插件包 `sealaunch_gui`（`libsealaunch_gui.so`），由 launch 通过 `--gui-client-plugin` 加载。HUD 全部由 **Ogre 2D overlay** 渲染的预渲染 PNG 卡片 + **Gazebo 原生 3D `MovableText`** 实时坐标组成，**不创建原生 Qt 子窗口**；关键前提是 `cam->OgreViewport()->setOverlaysEnabled(true)`（Gazebo 默认关闭）。WSLg/Mesa llvmpipe 下原生子窗口在移动/多次重建后会变黑或留下残影，Ogre overlay 位于同一 GL 表面，稳定无残影。

**HUD 布局**

- 左上：品牌卡（`SEALAUNCHSIM`、`SeaLaunchSim 面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台`、开发单位 `无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司`、开发者 `昌敏、江召兵、蔡金延、王亮、杨旭凯`、`基于上海交通大学海洋学院NezhaSim开源平台开发` 及英文实验室名）。
- 顶部：`场景切换` 标题 + 9 个场景胶囊（湖面·晴空/晨曦/黄昏/星夜，海洋·晨曦/晴天/黄昏/星夜/银河），当前场景高亮。
- 左下：状态卡（`SeaLaunch-Mini · <场景名> · 主题：<主题>`，飞行状态：水面待机/跨介质出水/爬升/悬停，提示“三维坐标实时标注于机体上方”）。
- 右下：`1–9 或点击胶囊切换 | 左键旋转 · 中键平移 · 滚轮缩放`。
- 机体上方：`MovableText` 黄色实时三维坐标 `x = … m  y = … m  z = … m`（0.062 m 字高，每 33 ms 随位姿更新）。

**九场景手动切换**

| 键 | 场景 ID | 顶部胶囊 | 天空 / 光照 |
| --- | --- | --- | --- |
| 1 | `lake_clear` | 湖面·晴空 | SkyX 11 h |
| 2 | `lake_dawn` | 湖面·晨曦 | SkyX 6.33 h |
| 3 | `lake_dusk` | 湖面·黄昏 | SkyX 19 h |
| 4 | `lake_night` | 湖面·星夜 | SkyX 22 h |
| 5 | `ocean_dawn` | 海洋·晨曦 | SkyX 6.33 h，暖金晨云 + 海岛剪影 |
| 6 | `ocean_sunny` | 海洋·晴天 | SkyX 11 h，蓝海绿岛 + 亮云 |
| 7 | `ocean_dusk` | 海洋·黄昏 | SkyX 19 h，落日暖云 |
| 8 | `ocean_starry` | 海洋·星夜 | SkyX 22 h，星点 + 月光海面 |
| 9 | `ocean_milky` | 海洋·银河 | 自定义 ESO 银河全景天球（关闭 SkyX） |

- 切换方式：键盘 `1`–`9`、点击顶部场景胶囊、或命令行 `bash GUI_Demo_Results/scripts/run_scene.sh <scene-id>` / `switch_scene.sh <scene-id>`；切换会重启 Gazebo 世界，HUD 按环境变量 `SEALAUNCH_SCENE_ID` / `SEALAUNCH_THEME` / `SEALAUNCH_SCENE_NAME` 自动高亮并加载对应天空/水色/灯光。
- 原有 `run_gui.sh`（湖面晴空）与 `run_wave_gui.sh`（波浪黄昏）保留；`sealaunch_ocean_view.world` 承载 4 个 SkyX 海洋主题，`sealaunch_ocean_milky_view.world` 叠加 `model://sealaunch_sky` 银河天球（半径 450 m）与 `model://sealaunch_island` 海岛。
- 详细说明、实现参数、验证记录与贴图版权见 `GUI_Demo_Results/Ocean_Scenes_CN.md`。

**实测截图（`GUI_Demo_Results/`）**

- `SeaLaunchSim_海洋_01_晨曦.png`、`SeaLaunchSim_海洋_02_晴天.png`、`SeaLaunchSim_海洋_03_黄昏.png`、`SeaLaunchSim_海洋_04_星夜.png`、`SeaLaunchSim_海洋_05_银河.png`：五个海洋场景实机截图（含 HUD、场景胶囊高亮、三维坐标）。
- `SeaLaunchSim_海洋多场景_组图.png`：五场景 + 切换说明组图（1700×1790）。
- `SeaLaunchSim_HUD_湖面晴空_水面.png`、`SeaLaunchSim_HUD_湖面晴空_起飞.png`、`SeaLaunchSim_HUD_波浪黄昏_水面.png`、`SeaLaunchSim_HUD_波浪黄昏_悬停.png`：湖面/波浪案例 HUD 截图。
- `SeaLaunchSim_湖面_HUD.png`、`pill_click_test.png`：湖面 HUD 对照与鼠标点击胶囊切换验证截图。

**验证**：`sealaunch_gui` 多次增量构建成功（含 OgreOverlay 全量 2m50s）；湖面 1–4、海洋 5–9 场景切换全部实测成功（键盘与鼠标点击均验证）；`takeoff_live.sh` 实测悬停 `z = 1.937 m`；xwd 抓图核验 HUD 无黑块/残影。Gazebo Follow 模式提示 `Press Escape to exit Follow mode` 固定显示在窗口左上，属 Gazebo 原生提示。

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
| `SeaLaunchSim_HUD_湖面晴空_水面.png`、`SeaLaunchSim_HUD_湖面晴空_起飞.png` | 湖面晴空主题 HUD + 三维坐标标注实机截图 |
| `SeaLaunchSim_HUD_波浪黄昏_水面.png`、`SeaLaunchSim_HUD_波浪黄昏_悬停.png` | 波浪黄昏主题 HUD + 三维坐标标注实机截图 |
| `SeaLaunchSim_海洋_0*.png`、`SeaLaunchSim_海洋多场景_组图.png` | 5 个海洋场景实机截图与组图（2026-12-18 新增） |
| `SeaLaunchSim_湖面_HUD.png`、`pill_click_test.png` | 湖面 HUD 对照、鼠标点击胶囊切换验证 |
| `Ocean_Scenes_CN.md` | 海洋多场景 / 银河星空 / 切换方式 / 贴图版权说明 |
| `SeaLaunchSim_波浪实验室_组图.png`、`wave_lab/01_airy.png` … `07_pm.png` | 波浪实验室 7 种波型实机截图与组图（2026-12-18 新增） |
| `Wave_Lab_CN.md` | 波浪实验室说明：5 规则波 + 2 波谱、切换方式、服务与实现、已知限制 |
| `work/demo_takeoff.csv`、`work/demo_wave.csv` | 遥测原始数据 |
| `docs/assets/img/demo_*.png` | 文档站使用的同版截图与组图 |

## 7. 波浪实验室（2026-12-18 新增）

隐去无人机元素的纯海面场景，用于生成与观察不同类型波浪：

```bash
bash GUI_Demo_Results/scripts/run_wave_lab.sh
```

- 5 种规则波：线性 Airy、Stokes 二阶、Gerstner 摆线、长涌浪、多向规则叠加；
- 2 种不规则波谱：JONSWAP、Pierson–Moskowitz（3 分量离散近似）；
- 在 Gazebo 窗口按 `1`–`7` 或点击 HUD 顶部胶囊切换；2026-12-19 起 HUD 为紧凑版：品牌卡 + 单行波型胶囊 + 左下 456×180“实时波面过程”小窗（模型名称与参数并入小窗标题行），3D 海面通过 `/gazebo/set_wave_parameters` 立即改变波高/周期/陡度/方向；
- 世界 `sealaunch_wave_lab.world` 只含岛屿与海面（`/gazebo/get_world_properties` 确认无无人机模型），HUD 不显示飞行状态与三维坐标。

详细参数表、实现与验证记录见 `GUI_Demo_Results/Wave_Lab_CN.md`，组图见 `GUI_Demo_Results/SeaLaunchSim_波浪实验室_组图.png`。

## 8. 浮筒波浪实验室（无无人机 · 7 种波浪 · 刚体浮筒）

2026-12-19 新增：在波浪实验室基础上**完全隐去无人机与飞行坐标**，只保留海洋、岛屿、天空与一个竖直浮筒；5 种规则波 + 2 种不规则波谱可手动切换，HUD 实时绘制波面过程曲线，浮筒在 7 种波浪下稳定漂浮、随波起伏不倾倒。

- 启动：`bash GUI_Demo_Results/scripts/run_buoy_lab.sh`（或 `roslaunch sealaunch_gazebo sealaunch_buoy_lab.launch paused:=false`）；世界 `sealaunch_buoy_lab.world`，HUD 复用 Wave Lab 插件；
- 浮筒：`r=0.20 m, L=1.0 m, m=85.87 kg`，重心在底面上方 0.30 m（GM=0.0483 m）；浮力按浸没长度积分、Morison 阻力/附加质量/线性阻尼与 Gerstner 波场耦合（`sealaunch_buoy_hydro_plugin.cc`）；
- 波浪：规则波（线性 Airy / Stokes 二阶 / Gerstner / 长涌浪 / 多向叠加）+ 不规则波谱（JONSWAP / P–M，3 分量近似）；键 `1`–`7` 或点击胶囊切换；
- 实测：7 个模型均切换成功；浮筒直立随波升沉，Gerstner 陡波下轻微横摇后自恢复；浮筒姿态/浸没比遥测发布在 Gazebo transport 话题 `/gazebo/sealaunch_buoy_lab/buoy/state`；
- 组图：`GUI_Demo_Results/SeaLaunchSim_浮筒波浪实验室_组图.png`；7 模型原始截图：`GUI_Demo_Results/buoy_lab/buoy_w1..w7.png`；详细说明：`GUI_Demo_Results/Buoy_Lab_CN.md`；
- 2026-12-19 HUD v2 重设计后，浮筒波浪实验室自动隐藏遥测/跟随卡，保留品牌卡、胶囊与 436×256 波面参数卡（原模型信息卡并入波面参数卡）；`run_buoy_lab.sh` 回归正常，截图 `GUI_Demo_Results/hud_v2/regression_buoylab_pm.png`；波浪实验室回归 `GUI_Demo_Results/hud_v2/regression_wavelab_pm.png` 与 `..._panel.png`。

## 9. 浮筒 50 m 深释放 HUD 重设计（v3 当前，2026-12-19）

**v3（当前）= 保留最早版「固定广角 / 相机跟拍」显示效果 + 子界面重新布局。**

- **固定广角（默认）**：世界固定机位 `(-4.5, -4.5, 0.50)` 每帧只转向浮筒质心（最早版 12:20 视频的机位与亮蓝 SkyX 水体）；深水浮筒是远处小剪影，上浮逐渐变大，水面约 110 px 居中、绿岛/白云/海面宽景。
- **相机跟拍（`C` / 抽屉按钮）**：同机位跟随浮筒 `(bx-4.5, by-4.5, max(0.50, bz+0.50))`，眼高不低于 0.50 m；水面构图与最早跟拍片段一致、浮筒全程居中。
- 移除 v2 的深蓝背景 / SkyX 深度开关 / 三盏水下补光 / 青色水线环 / 近距 3/4 机位 / 相机插值：画面不改色、不补光，完全用回最早版 SkyX 显示。
- **子界面重排**（GL 视口 1388×689 本地坐标）：
  - 品牌卡 520×122 @ (8,10)（2026-12-19 新署名版）；左侧 **「波浪模型」菜单 216×252 @ (10,140)**：两列 7 胶囊（Stokes 2 阶/Gerstner、长涌浪/多向叠加、线性 Airy/当前波型读数、P-M 谱/JONSWAP）+ 分组标签 + 操作提示（替代 v2 顶部单行胶囊行）。
  - 遥测 448→**360×620** @ (W−372,54)（z / v_z,|v_h| / a_z,|a_h| / roll,pitch,yaw 四图 + 破水标记 + 60 s 滑动全保留）。
  - 跟随状态卡 304×184（`Camera::Project` + 0.30 平滑 + 箭头，贴浮筒左侧/右侧，y 夹在 [56,H−198]）。
  - 实时波面过程卡 436×256 @ (14,H−268) 不变；「面板」按钮 78×32 右上，**开关抽屉 300×226 @ (W−312,50)**：`T` 遥测曲线 / `F` 浮筒状态卡 / `W` 实时波面与参数 / `B` 品牌标题，相机按钮 固定广角 ↔ 相机跟拍（`C`）；`1–7` 或点左侧菜单切波型（默认 P-M）。
- 成片：`GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD_v3_固定广角_1080p.mp4`（57.06 s）/ `..._HUD_v3_相机跟拍_1080p.mp4`（57.05 s），1920×1080；组图 `SeaLaunchSim_浮筒HUD_v3_组图.png`、`SeaLaunchSim_浮筒HUD_v3_交互_组图.png`；原始帧 `GUI_Demo_Results/hud_v3/`；设计/验收/复现见 `GUI_Demo_Results/Buoy_HUD_v3_CN.md`。
- 实测：Run A 固定广角全程（t=17.1 s z=−25.33 m / t=41.2 s z=−0.37 m 等）与键盘显隐、Stokes/P-M 切换；Run B `C` 切相机跟拍 + xdotool 点击胶囊/面板/checkbox/相机按钮；全部通过。

### v2（历史，2026-12-19；布局与相机已由 v3 取代）

针对 `sealaunch_buoy_rise_video` 重写 `sealaunch_wavegui_plugin.cc`：QPainter 动态绘制 Ogre 纹理 + 静态 PNG 胶囊/面板按钮；**默认固定广角**（原 (-4.5,-4.5) 方位、6.4 m 定距，随浮筒升降，近水面平滑抬高并恢复 SkyX），近距跟拍（+3.30,+3.90,+1.55 m）为可选；右侧 **448×620** 四图遥测面板（z、v_z/|v_h|、a_z/|a_h|、roll/pitch/yaw，破水自动标记，60 s 滑动）；304×184 跟随浮筒状态卡（Camera::Project + 平滑 + 箭头，高度/垂速/加速度/浸没比/姿态/浮力/水下-水上占比条）；左下 **436×256 波面参数卡**（模型/谱公式、实时 η(0,t)、Hs/Tp/λ/a/scale/Δθ/主向/S、150 柱曲线）；品牌卡 400×90 + 单行 7 胶囊；新增 **开关面板**（`P`/`Tab`/点“面板”：`T` 遥测、`F` 状态卡、`W` 波面与参数、`B` 品牌；`C` 固定广角/近距跟拍；复选框/按钮鼠标点击与快捷键均实测）。

- 启动：`bash GUI_Demo_Results/scripts/run_rise_gui.sh`（自动设置 WSLg 环境与 `SEALAUNCH_FOLLOW_TOPIC`）。
- 固定广角：方位 (-4.5,-4.5)、6.4 m 定距、26° 垂直 FOV；垂直偏移水下 +0.85 m → 水面 +1.55 m（相机 z≥0.62 m）；相机每帧 15% 插值平滑；world 已删 `<track_visual>`。
- 可见性：深水关 SkyX、深蓝背景 `<background>0.015 0.065 0.12 1</background>` + `<fog>`；三盏水下补光（key/rim/point）；青色水线环（R=0.48 m，无碰撞，随浮筒与波面）；浮筒水下暗/水上亮，-47.4 m 到水面全程约 100–120 px 清晰；34.3 s 破水后自动恢复天空/绿岛/海面，HUD 状态“水下上浮 → 跨介质出水 → 水面漂浮”。
- 遥测：`/gazebo/sealaunch_buoy_rise_video/buoy/telemetry/{position,velocity,acceleration,attitude,aux}`，50 Hz，`gazebo::msgs::Vector3d`（aux: 浸没比/浮力/质量）。
- 成片：`GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD重设计_1080p.mp4`（58.6 s / 25 fps / 1080p）；主组图 `SeaLaunchSim_浮筒HUD重设计_组图.png`；开关面板组图 `SeaLaunchSim_浮筒HUD_开关面板_组图.png`；原始帧与交互/回归截图 `GUI_Demo_Results/hud_v2/`；设计/数据契约/复现/验收/已知限制见 `GUI_Demo_Results/Buoy_HUD_CN.md`。
- 回归：波浪实验室最终版（`wavelab_new1.png`、`wavelab_new_panel.png`）：P-M 正常、点“面板”打开，T/F 灰显“仅浮筒场景”、相机灰显，W/B 可用；浮筒波浪实验室 `buoylab_new1.png`：启动正常、默认 P-M、浮筒随波漂浮；湖面/海洋九场景脚本未改。
- 录屏说明：xwd 抓 Gazebo 窗口（1428×819，约 13 fps），成片片头/片尾为 PIL 信息卡，实机段仅缩放裁切与 25 fps 封装；深水画面上缘亮带为从水下看到的波面底面；Gazebo 自带世界坐标轴在个别帧/视角会透出，不属 HUD 绘制。

## 10. 备注

- 仓库根目录 `GUI_DEMO_CN.md` 为本说明；`docs/` 为静态文档站；`work/` 中的逐帧中间文件可重新生成，仓库中保留遥测 CSV（运行日志由脚本重新生成）。
- `NezhaSim-Ubuntu20.04` 是 WSL 发行版名，属于本机环境标识，保留不变；窗口标题中的旧发行版名同理。
