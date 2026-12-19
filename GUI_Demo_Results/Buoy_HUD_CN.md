# 浮筒 50 m 深释放 HUD 重设计 v2（固定广角 + 可显隐子面板）【历史】

> **v3 更新（2026-12-19，当前）**：已恢复最早版固定广角 / 相机跟拍显示效果并重新布局子界面，见 `GUI_Demo_Results/Buoy_HUD_v3_CN.md`。本文以下为 v2 历史记录，其中的相机机位与布局数值已过时。
> SeaLaunchSim · 开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司 · 开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯 · 基于上海交通大学海洋学院NezhaSim开源平台开发 · 2026-12-19
> 对应需求：固定广角显示；实时波面面板加入完整波浪参数与信息；右侧面板收窄；布局重设计；各子面板可手动显隐并新增开关面板。

## 1. 交付物

| 类型 | 路径（相对仓库根） |
|---|---|
| 主组图（4 阶段实机） | `GUI_Demo_Results/SeaLaunchSim_浮筒HUD重设计_组图.png` |
| 开关面板组图（3 控制状态） | `GUI_Demo_Results/SeaLaunchSim_浮筒HUD_开关面板_组图.png` |
| 1080p 实机录屏（58.6 s） | `GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD重设计_1080p.mp4` |
| 原始截帧（1428×819） | `GUI_Demo_Results/hud_v2/`（`f_0016.png`、`f_0150.png`、`f_0400.png`、`f_0600.png` 等） |
| 交互验证截图 | `GUI_Demo_Results/hud_v2/`（面板全显、复选框隐藏、相机切换、全隐、波浪/浮筒实验室回归） |
| 设计文档 | 本文件 |

网页预览：`docs/index.html`「浮筒 50 m 深释放 · HUD 重设计实机验收（v2）」；教程：`docs/tutorials.html` 第 9 节。

---

## 2. 需求 → 实现对照

| 需求 | 实现 |
|---|---|
| 浮筒显示换回“原来的固定广角” | **默认相机 = 原固定广角构图**：保留原机位方位 (-4.5, -4.5)、6.4 m 定距、宽 FOV（26° 垂直）；机位随浮筒升降保持恒定取景。近水面时平滑抬升机位（水下 +0.85 m → 水面 +1.55 m），避免水/浪遮镜头，天空以 `SkyX` 淡入恢复。旧“近距跟拍”仍保留为可选模式（`C` 或面板按钮）。 |
| 实时波浪过程面板加入波浪参数与信息 | 左下 **436×256 波面参数卡**：模型名/类别/谱公式、实时 `η(0,t)`、8 项参数（有效波高 Hs、谱峰周期 Tp、波长 λ、振幅 a、尺度 scale、方向扩散 Δθ、主方向、陡度 S）、150 柱实时波面过程曲线（±40 m、±0.9 m）。7 种波型切换时 3D 海面、参数与曲线同步更新。 |
| 右侧面板窄一些，不覆盖大部分前端 | 遥测面板由 640×736 收窄为 **448×620**（约 31% 画面宽），右对齐；四图（z、v_z/|v_h|、a_z/|a_h|、roll/pitch/yaw）压缩排版但仍保留全历史与破水标记。默认宽景下浮筒位于 3D 区中右、遥测面板不会压住浮筒。 |
| 重新设计布局，各内嵌界面正确显示 | 见 §3：品牌卡、单行 7 模型胶囊+分组标签+开关按钮、右侧遥测、跟随浮筒状态卡、左下波面参数卡、开关面板全部互不遮挡；点击/键盘命中实测。 |
| 手动隐藏/显示各子面板，开发开关面板 | **开关面板**（`P`/`Tab`/点“面板”）：遥测曲线 `T`、浮筒状态卡 `F`、实时波面与参数 `W`、品牌标题 `B`；相机二选（固定广角/近距跟拍，`C`）。选项为 checkbox 按钮，点击/快捷键均可；状态实时高亮。面板全局显隐，显示时 300×226，固定广角下位于左侧（不挡跟随卡），近距跟拍下自动移到上方。 |
| 保留既有功能 | 7 波型键 1–7 与点击胶囊、浮筒遥测、破水标记、波形/姿态/速度/加速度曲线均保留；波浪实验室、浮筒波浪实验室、湖面/海洋九场景脚本保持可用。 |

---

## 3. 布局（HUD 本地坐标，GL 视口 1388×689）

```
 品牌卡 400×90 @ (34,16)                          [波浪实验室][Stokes 2阶]...[P-M][JONSWAP][面板]
 ┌───────────────────────────┐                     ┌────────────────────────────┐
 │ SeaLaunchSim              │                     │ 浮筒深释放 · 实时遥测       │
 │ 面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台 │ 高度/垂速/加速度 三个大数 │ 448×620
 │ 无人飞行器技术全国重点实验室 │                     │ ①z(t) ②v_z/|v_h| ③a_z/|a_h|  │ 右对齐
 └───────────────────────────┘                     │ ④roll/pitch/yaw             │
 ┌─────────────────────┐                           │ 破水标记 + 数据源/50 Hz      │
 │ 浮筒实时状态 304×184 │──▶ 浮筒 (Camera::Project)  └────────────────────────────┘
 └─────────────────────┘
 ┌───────────────────────────────┐
 │ 实时波面过程 η(x,t) 436×256     │
 │ 模型/谱 + 8 参数 + 曲线         │
 └───────────────────────────────┘
 面板开关 300×226 @ (34,182)（固定广角时）/ (460,84)（近距跟拍时）
```

- 遥测面板：`x=920, y=12, w=448, h=620`。三列大数（z、v_z、a_z），下方 4 张 400×112 曲线图：z(t)、v_z/|v_h|、a_z/|a_h|、roll/pitch/yaw；最后一图 3 条姿态共用 −45..45° 轴。曲线为 60 s 滑动窗口（t > 65 s 后自动滚动），破水线在 z(t) 上自动标出（首次 z_com > 0，本次 34.30 s）。
- 跟随状态卡：`304×184`，含 12 项信息：高度 z、垂速、垂向加速度、浸没比、roll/pitch/yaw、水下/水上百分比、浮力、水下/水上占比条、阶段徽标。位置由 `Camera::Project` 把浮筒世界坐标投影到视口，再按左右方向贴边（默认浮筒左侧），X 方向一阶平滑；小箭头指向浮筒。
- 小屏适配：当 `W < 1024` 时隐藏遥测/跟随/品牌，只保留胶囊、波面卡与面板按钮，避免窄屏重叠。
- 字体：`/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc` / `NotoSansCJK-Bold.ttc`；中文用 `QFont::setPixelSize` 直接栅格化（无 QSS/缩放）。

## 4. 相机：固定广角（默认）+ 近距跟拍（可选）

| 模式 | 机位 | 特点 |
|---|---|---|
| **固定广角（默认）** | 方位 (-4.5,-4.5) → 距浮筒 6.4 m；水平距离按 4.5√2≈6.36 m；垂直偏移水下 +0.85 m → 水面 +1.55 m（相机 z 目标 ≥ +0.62 m）；朝向浮筒（目标偏下 0.10 m 给上方留天空）。 | 原宽景构图：海面、绿岛、白云/天空完整可见；浮筒约 100–120 px，深水到水面全程居中清晰；为原固定广角机位加“随浮筒升降 + 近水面平滑抬高”。 |
| 近距跟拍（可选） | 浮筒 +(3.30, 3.90, 1.55) m，3/4 近距，目标偏下 0.20 m；浮筒落在左侧 3D 区中心（约 x=0.56·左区宽）。 | 看浮筒细节；遥测面板可独立显隐。用 `C` 或开关面板切换，默认仍为固定广角。 |

- world 中已移除 `<track_visual>`（否则 Gazebo 相机被钉死、与 HUD 抢控制）。
- 相机位置每帧平滑（15% 插值），避免浮筒升沉时画面抖动。
- 天空：相机 z > 0.02 m 时 `SkyX` mode=1（天空可见），水下 mode=0（深蓝背景，不受灰雾干扰）；近水面平滑过渡。world 另加 `<fog>` 与深蓝 `<background>0.015 0.065 0.12 1</background>`。

## 5. 可见性改造（world / model 层）

仅改 `sealaunch_buoy_rise_video.world` 与 `models/sealaunch_buoy`（不影响其它场景）：

- 删除 `<track_visual>`；三盏水下补光（key `(0.30,0.33,0.37)` 等、rim、point）随深度照亮浮筒；浮筒/水线环材质带轻微 emissive，保证深水不发黑。
- 青色水线环 `sealaunch_waterline_ring`：半径 0.48 m、无碰撞、随浮筒 50 Hz 同步水平位置与波面高度（`z = max(buoy_z, wave_eta)` 附近），提示“水线”；水面以上亮、以下暗。
- 浮筒本体：橙/白/蓝高对比配色；深水关 SkyX 后用深蓝背景；近水面恢复天空。实测 -47.4 m 到水面全程可见（见主组图）。
- 说明：固定广角在深水从下方看会看到波面底面（画面上缘亮带）；这是水下仰视海面的真实视图，不是天空残留。个别帧 Gazebo 自带世界坐标轴红/绿线会透过海面显示，属 Gazebo GUI 叠加层，不影响数据/逻辑。

## 6. 波浪参数与波面卡

- 数据源：`/gazebo/set_wave_parameters` 服务（GUI 调用后立即更新 3D Gerstner 海面）；HUD 以同一组参数、3 分量 Gerstner 公式实时计算 `η(x,t)`，并在 `x=0` 处显示 `η(0,t)`；3 分量 `z = Σ a_i cos(k_i·x − ω_i t + φ_i)`。
- 参数行（2 列 × 4 行 + 主方向/陡度，7 模型共用字段）：
  - 规则波：`amplitude`、`period`、`wavelength`、`direction`、`steepness`；派生 `H = 2a`（Airy/Stokes/Gerstner/多向/长涌浪）；谱模型额外 `number`（3 分量）、`scale`、`angle`（方向扩散 Δθ）、`Tp`、`λp`、`Hs`、`主方向`。
  - 不规则波：`P-M`（默认）：`Hs = 4√(a0)`、`Tp`、`λp = gTp²/2π`、`scale`、`angle=Δθ`、`main direction`、`steepness`；`JONSWAP` 同字段，标题显示谱公式。
- 标题徽标：`规则波 / 不规则波谱` + 副标（单分量·经典正弦波 / 单分量·二阶非线性 / 单分量·摆线波（陡峭波峰） / 单分量·长周期涌浪 / 三分量·方向谱 / 3 分量离散·充分成长风浪谱 / 3 分量离散·JONSWAP 谱）。
- 波形：150 根 `4×2` 柱，±40 m、±0.9 m 自适应；右上角显示 `η(0,t)` 实时值；随波型切换即时重绘。

## 7. 交互与快捷键

| 操作 | 作用 |
|---|---|
| `P` / `Tab` / 点击“面板” | 打开/关闭开关面板（全局显隐） |
| `T` / 面板“遥测曲线” | 显示/隐藏右侧遥测面板（仅浮筒场景） |
| `F` / 面板“浮筒状态卡” | 显示/隐藏跟随浮筒的状态卡（仅浮筒场景） |
| `W` / 面板“实时波面与参数” | 显示/隐藏左下波面参数卡 |
| `B` / 面板“品牌标题” | 显示/隐藏左上品牌卡 |
| `C` / 面板相机按钮 | 固定广角 ↔ 近距跟拍（仅浮筒场景） |
| `1`–`7` / 点击顶部胶囊 | 切换波浪模型（1 Stokes 2阶、2 Gerstner、3 长涌浪、4 多向叠加、5 线性 Airy、6 P-M 默认、7 JONSWAP） |
| 面板 × | 关闭开关面板 |

- 开关面板打开时优先响应：复选框行、相机按钮、面板按钮、关闭 ×；点击面板空白区仅吞掉事件，不误触发背后胶囊。
- 非浮筒场景（波浪实验室 / 浮筒波浪实验室 / 湖面/海洋）：不显示遥测/跟随卡与相机按钮（面板中显示“仅浮筒场景”灰显），保留 `W`、`B`、`P` 与 1–7 切换；`run_buoy_lab.sh` 同理（无 FOLLOW_TOPIC）。

## 8. 数据契约（遥测，50 Hz）

浮筒插件 `sealaunch_buoy_hydro_plugin.cc` 发布（world 名 `sealaunch_buoy_rise_video`）：

- `/gazebo/sealaunch_buoy_rise_video/buoy/telemetry/position`（`Point`：x,y,z 为浮筒质心世界坐标）
- `.../velocity`（`Vector3`：线性速度；HUD 取 v_z 与 √(vx²+vy²)）
- `.../acceleration`（`Vector3`：`WorldLinearAccel`；HUD 取 a_z 与 √(ax²+ay²)）
- `.../attitude`（`Vector3`：roll/pitch/yaw，度）
- `.../aux`（`Vector3`：x=浸没比 0–1，y=浮力 N，z=总质量 kg）
- 旧 `/sealaunch_buoy_rise_video/buoy/state` 保留兼容；`buoy/telemetry/*` 为 50 Hz、无丢失观测，HUD 接收计数用于测试。

HUD 状态机：`z_com <= -0.05` 且 `sub < 0.92` → “跨介质出水”；`z_com > -0.05` → “水面漂浮”；否则“水下上浮”。本次破水事件（`z_com > 0`）在 34.30 s，屏显状态在 34.3 s 切为“跨介质出水”，约 35.0 s 后“水面漂浮”。

## 9. 构建 / 启动 / 录屏

```bash
# 1) 构建（WSL）
cd /root/sealaunch_ws && source /opt/ros/noetic/setup.bash
catkin build sealaunch_gui --no-deps
# 2) 启动（建议单独一条 WSL 命令；脚本已写入软件渲染/WSLg/模型路径/FOLLOW_TOPIC 等环境变量）
setsid nohup bash GUI_Demo_Results/scripts/run_rise_gui.sh \
  > /tmp/rise_hud_run.log 2>&1 < /dev/null &
# 3) 等约 35 s 首帧就绪后截屏（WSL 内 xwd；agent-desktop 截图在 WSLg 下会黑盒，验收一律用 xwd）
bash /mnt/d/NezhaSim_setup/capx.sh           # 自动定位 Gazebo 窗口并 xwd -id
ffmpeg -y -i hud_xwd.xwd hud.png
```

- 录屏：`D:\NezhaSim_setup\rec_hud_v2.sh`（WSL 内 xwd 13 fps 抓帧 + 时间轴记录 `unpause`），片段 `/tmp/hud_v2_rec`；Windows ffmpeg 编码。
- 成片：`hud_v2_video_intro.png`（3 s）+ 实机 `f0016..f0699`（52.6 s，13→25 fps）+ `hud_v2_video_outro.png`（3 s），H.264 CRF18、1920×1080、25 fps、58.6 s。
- 截图：`D:\NezhaSim_setup\hud_v2_*.png`（`hud_v2_1..6` 布局迭代、`hud_v2_panel`、`hud_v2_clickpanel`、`hud_v2_clicktoggle2`、`hud_v2_clickcamera`、`hud_v2_allhidden`、`hud_v2_panel_final` 等）。

## 10. 验收记录（2026-12-19）

| 项 | 结果 |
|---|---|
| 构建 | `catkin build sealaunch_gui --no-deps` 成功；`sealaunch_gui` 无编译警告/错误 |
| 50 m 深释放固定广角 | `run_rise_gui.sh` 启动成功；首帧约 8–10 s；-47.4 m ~ 水面全程浮筒橙/白/蓝约 100–120 px 居中清晰；34.9 s 恢复天空/海面/绿岛；末段随波升沉四图连续 |
| 波面参数卡 | 7 波型信息完整；实测 P-M（默认）、Gerstner（键 2）切换后 3D、胶囊高亮、参数、曲线同步更新 |
| 显隐开关 | 面板按钮鼠标点击成功；`P`、`T`、`F`、`W`、`B`、`C` 快捷键均实测；checkbox 鼠标点击（遥测行）实测；全部隐藏后仅剩胶囊+面板+宽景，恢复默认成功 |
| 相机切换 | `C` 与面板“近距跟拍”按钮实测；固定广角为默认；面板在近距模式下自动上移，不遮浮筒中心 |
| 回归 | 波浪实验室（最终版）：启动、面板点击、T/F 灰显“仅浮筒场景”、W/B 可用、P-M 正常；浮筒波浪实验室：启动、默认 P-M、浮筒随波漂浮正常；湖面/海洋脚本未改 |
| 已知限制 | ① P-M 大波谷时浮筒仅顶部露出，属物理现象；② Gazebo 自带世界坐标轴红/绿/蓝线在部分视角/帧透出，未纳入 HUD 控制；③ 固定广角深水时上缘为从水下看到的海面亮带；④ `run_rise_gui.sh` 启动首帧约 8–10 s；⑤ 录屏为 xwd 逐帧抓取（13 fps）→25 fps，动作较实时略慢。 |

## 11. 文件改动

- `src/sealaunch_sim/sealaunch_gui/src/sealaunch_wavegui_plugin.cc`：HUD v2（固定广角+近距跟拍、窄遥测、波面参数卡、跟随卡、开关面板、显隐/相机/键鼠交互、SkyX 自动切换、平滑相机、`t=0` 锚点缓存）。
- `src/sealaunch_sim/sealaunch_gui/media/`：`brand_wave.png`(400×90)、`wave_title.png`(92×32)、`wave_group_reg/spec.png`、`wave_pill_*`(96×32)、`panel_btn_0/1.png`、`panel_check_0/1.png`；不再使用旧 info/plot/bar 资源（保留文件兼容历史）。
- `src/sealaunch_sim/sealaunch_gui/scripts/make_wave_assets.py`：生成上述资源。
- `src/sealaunch_sim/sealaunch_gazebo/worlds/sealaunch_buoy_rise_video.world`、`models/sealaunch_buoy/model.sdf`、`sealaunch_waterline_ring`：可见性（3 盏补光、水线环、材质、去 track_visual、SkyX 开关由 HUD 控制）。
- `src/sealaunch_sim/sealaunch_plugins/src/sealaunch_buoy_hydro_plugin.cc`：5 个 50 Hz 遥测 topic、CSV；动力学未改动（漂移/升沉与旧版一致）。
- `GUI_Demo_Results/`：v2 组图 2 张、1080p 成片、`hud_v2/` 原始帧与交互/回归截图；`docs/index.html`、`docs/tutorials.html`、`README.md`、`GUI_DEMO_CN.md` 同步。

> 历史说明：v1 HUD（3/4 近距全程跟拍、640 px 遥测、456×180 小波面窗）已被本版取代；旧版截图/视频已从交付索引移除。
