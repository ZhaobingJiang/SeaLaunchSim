# 浮筒 50 m 深释放 HUD v3：恢复最早显示效果 + 子界面重新布局

> SeaLaunchSim · 开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司 · 开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯 · 基于上海交通大学海洋学院NezhaSim开源平台开发 · 2026-12-19
> 对应需求：「保留最早的浮体上浮过程中固定广角和相机跟拍的显示效果，在此基础上重新布局子界面。」

## 1. 交付物

| 类型 | 路径（相对仓库根） |
|---|---|
| 主组图（4 阶段实机） | `GUI_Demo_Results/SeaLaunchSim_浮筒HUD_v3_组图.png` |
| 交互组图（显隐 / 波型联动） | `GUI_Demo_Results/SeaLaunchSim_浮筒HUD_v3_交互_组图.png` |
| 固定广角全程录屏（57.06 s / 1080p） | `GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD_v3_固定广角_1080p.mp4` |
| 相机跟拍全程录屏（57.05 s / 1080p） | `GUI_Demo_Results/SeaLaunchSim_浮筒50m_HUD_v3_相机跟拍_1080p.mp4` |
| 实拍原始截帧（1428×819） | `GUI_Demo_Results/hud_v3/` |
| 设计文档 | 本文件（v2 历史见 `GUI_Demo_Results/Buoy_HUD_CN.md`） |

网页预览：`docs/index.html`「浮筒 50 m 深释放 · HUD v3」；教程：`docs/tutorials.html` 第 9 节。

## 2. “最早显示效果”是什么、怎么恢复

最早版 = 2026-12-19 12:20 交付的两段 Gazebo 实机视频：

- `SeaLaunchSim_浮筒50m释放_Gazebo实机_上浮全过程.mp4`（固定广角，62 s）
- `SeaLaunchSim_浮筒50m释放_Gazebo实机_相机跟拍.mp4`（相机跟拍，22.35 s）

两段视频的公共特征：机位在水的**上方 0.50 m**（世界 `(-4.5, -4.5, 0.50)`），始终看向浮筒质心；镜头只随浮筒的视线转向（look-at），摄像机本身保持世界固定。深水是一整片亮蓝的 SkyX 水体，浮筒只是远处的小剪影；上浮到水面时约 110 px、居中，背景是原版的绿岛 / 白云 / 海面。没有深蓝背景、水下补光、水线环或近距 3/4 机位。

| 项目 | 最早（v1）→ v3 恢复 | v2（已被 v3 取代） |
|---|---|---|
| 固定广角机位 | 世界固定 `(-4.5, -4.5, 0.50)`，只看向浮筒；深水浮筒很小，随上浮逐渐变大；水面约 110 px 居中 | 随浮筒升降 `(bx−4.5, by−4.5, bz+0.85→1.55)`，全程 100–120 px |
| 相机跟拍 | 相对浮筒 `(-4.5, -4.5, +0.50)`，look-at 浮筒质心；眼高 `max(0.50, bz + 0.50)` 保持在水面以上（bz<0 时 z=0.50，bz>0 时 z=0.50+bz） | 近距 3/4 `(+3.30, +3.90, +1.55)`，目标左偏 |
| 天空 / 背景 | **不改动**：始终用 world 原 SkyX（深水亮蓝；水面白云 / 绿岛 / 海面） | 按深度切换 SkyX / 深蓝背景 / 雾 |
| 水下补光 / 水线环 | 已移除，恢复原材质 | 三盏补光（key / rim / point）+ 青色水线环 R=0.48 m |
| 相机平滑 | 每帧直接设置位姿（无插值） | 每帧 15% 插值 |

`UpdateCamera()`（`sealaunch_wavegui_plugin.cc`）：

```cpp
if (cameraMode_ == 0) {            // 固定广角（默认）
  pos    = ignition::math::Vector3d(-4.5, -4.5, 0.50);
  target = ignition::math::Vector3d(bx, by, bz);
} else {                           // 相机跟拍
  const double camZ = std::max(0.50, bz + 0.50);
  pos    = ignition::math::Vector3d(bx - 4.5, by - 4.5, camZ);
  target = ignition::math::Vector3d(bx, by, bz);
}
// yaw = atan2(dir.Y, dir.X);  pitch = -asin(dir.Z);  cam->SetWorldPose(Pose3d(pos, Quaterniond(0, pitch, yaw)));
```

- `sealaunch_buoy_rise_video.world`：删除 v2 的深蓝 `<background>`、`SkyX` 强制开关、三盏水下补光、青色 `sealaunch_waterline_ring`；不写 `<track_visual>`（相机由 HUD 每帧控制，避免与 Gazebo 跟随相机抢控制）。
- 浮筒本体、Gerstner 波场、6-DOF 动力学、遥测话题（5 个 50 Hz `buoy/telemetry/*`）均未改动。
- 实测对应：Run A `f_05`（t=17.1 s, z=−25.33 m）= 亮蓝水体 + 中央小浮筒；`f_12`（t=41.2 s, z=−0.37 m）= 最早版绿岛/白云/海面宽景；Run B `f_14`（t=48.2 s, z=−0.37 m）= 相机跟拍水面构图，浮筒居中。

## 3. 子界面重新布局（HUD 本地坐标，GL 视口 1388×689）

| 子界面 | v2 位置 | v3 新布局 |
|---|---|---|
| 品牌卡 520×122（2026-12-19 新署名版；v3 初版 400×90） | @ (34,16) | @ (8,10)，与左侧波浪菜单同列 |
| 波浪模型 | 顶部单行 7 胶囊 + 分组标签 | **左侧「波浪模型」菜单 216×252 @ (10,140)**：两列 7 枚胶囊 — Stokes 2 阶 / Gerstner、长涌浪 / 多向叠加、线性 Airy /「当前波型」读数、P-M 谱 / JONSWAP；有 规则波 / 不规则波谱 分组标签和底部操作提示 |
| 「面板」按钮 | 顶部右侧 | 右上角 78×32 @ (W−12−78, 10) |
| 遥测面板 | 448×620 @ (W−12−448, 12) | **360×620 @ (W−12−360, 54)**（窄 88 px）；z / v_z,|v_h| / a_z,|a_h| / roll,pitch,yaw 四图、破水标记、60 s 滑动全部保留 |
| 跟随状态卡 304×184 | @ (12,58) | 尺寸不变；默认贴浮筒左侧（投影位置 − 54 px 箭头间距），y 夹到 [56, H−198]；X 方向 0.30 平滑；也可按投影自动翻到右侧 |
| 实时波面过程 436×256 | @ (14, H−268) | 不变 |
| 开关面板 300×226 | @ (34,182) | 改为**右上角抽屉** @ (W−12−300, 50)：点「面板」/`P`/`Tab` 展开在遥测上方；4 个 checkbox（遥测曲线 / 浮筒状态卡 / 实时波面与参数 / 品牌标题）+ 相机「固定广角 / 相机跟拍」+ 快捷键提示 |

- 中部 3D 区 x≈250–1016（766 px）不设常驻面板；水面漂浮时浮筒在 GL 视野中央（≈x 694），跟随卡在左、遥测在右，三者互不遮挡。
- 小屏 W<1024 仍隐藏遥测/跟随卡/品牌，保留波浪菜单、波面卡与「面板」按钮。
- 相机按钮文案：`近距跟拍` → `相机跟拍`。

## 4. 交互

| 操作 | 作用 |
|---|---|
| 「面板」/ `P` / `Tab` | 打开/关闭右上抽屉 |
| `T` / 抽屉「遥测曲线」 | 显隐右侧遥测 |
| `F` / 抽屉「浮筒状态卡」 | 显隐跟随浮筒状态卡（仅浮筒场景） |
| `W` / 抽屉「实时波面与参数」 | 显隐左下波面参数卡 |
| `B` / 抽屉「品牌标题」 | 显隐左上品牌卡 |
| `C` / 抽屉相机按钮 | 固定广角 ↔ 相机跟拍（仅浮筒场景） |
| `1`–`7` / 点左侧波浪模型胶囊 | 切换波型：1 Stokes 2 阶、2 Gerstner、3 长涌浪、4 多向叠加、5 线性 Airy、6 P-M（默认）、7 JONSWAP |
| 抽屉 × | 关闭抽屉 |

- 抽屉打开时优先响应其内部：checkbox 行、相机按钮、面板按钮、关闭 ×；抽屉空白区吞掉事件，不误触背后控件。
- 非浮筒场景（波浪实验室 / 浮筒波浪实验室 / 湖面/海洋）：不显示遥测、状态卡与相机按钮（抽屉内灰显「仅浮筒场景」），保留 `W`、`B`、`P` 与 1–7 波浪菜单。
- 波浪参数与波形数据契约同 v2（`/gazebo/set_wave_parameters`；150 柱、±40 m、±0.9 m、`η(0,t)`）；遥测话题与 50 Hz 契约同 v2。

## 5. 验收记录（2026-12-19 16:24–16:32，Gazebo 11 / WSLg / xwd 1428×819）

- **Run A（固定广角全程 + 键盘 UI）**：暂停启动 → 取消暂停 → 每 3 s 采一帧共 20 帧；`f_05` t=17.1 s z=−25.33 m、`f_12` t=41.2 s z=−0.37 m、`f_18` t≈59 s 仍在漂浮；破水 t=34.30 s、z_max=0.32 m（遥测）。期间 `Tab` 开抽屉、`T/W/F/B` 显隐、`1` Stokes 2 阶 / `6` P-M、`C` 切换均正常。截图：`hud_v3/04_panel_drawer_open.png`、`05_telemetry_hidden.png`、`06_model_stokes2.png` 等。
- **Run B（相机跟拍 + 鼠标点击）**：`C` 切到相机跟拍后全程（深水与 `f_05` 一致；`f_14` t=48.2 s z=−0.372 m 水面浮筒居中约 110 px）；xdotool 鼠标点击实测：Gerstner capsule → P-M capsule → 「面板」→「相机跟拍」→「固定广角」→ × → 抽屉内「遥测曲线」checkbox 关/开 → × → `C` 相机切换。截图：`hud_v3/07_toggle_telemetry_click.png`、`08_panel_click_open.png`、`09_deep_camera_follow.png`、`10_float_camera_follow.png`。
- **无回归**：波浪实验室 / 浮筒波浪实验室沿用 v2 回归结论（非浮筒场景自动隐藏遥测/跟随卡，波浪菜单照常可用）。

## 6. 录屏与复现

- 录屏：WSL 内循环 `xwd -id $WID` → Python(PIL 7) 解码 XWD（Gazebo 窗口为 24bpp 3 字节/像素 BGR，`bytes_per_line=5712`，行尾填充）→ PNG；Windows ffmpeg 缩放 1920×1102 → 居中裁 1920×1080 → H.264 CRF18 yuv420p faststart。实测 `固定广角` 505 帧/57.09 s = 8.85 fps，`相机跟拍` 526 帧/57.04 s = 9.22 fps（编码帧率取实测值，播放时长=真实时长）。
- 说明：WSLg 下 `ffmpeg -f x11grab` 抓到的根窗口为全黑，不能用来录屏；`xwd -id` 抓窗口才可以。
- 构建：WSL 内 `source /opt/ros/noetic/setup.bash && cd /root/sealaunch_ws && catkin build sealaunch_gui`（`/root/sealaunch_ws/src` 直接挂接本仓库 `src/`）。
- 启动：`bash GUI_Demo_Results/scripts/run_rise_gui.sh`（与 v2 相同；`SEALAUNCH_FOLLOW_TOPIC` 进入浮筒场景）。

## 7. 文件改动

- `src/sealaunch_sim/sealaunch_gui/src/sealaunch_wavegui_plugin.cc`：v3 — `UpdateCamera()` 仅保留最早的固定广角 / 相机跟拍两式；删除 v2 的 SkyX 深度切换、深蓝背景、补光/水线环切换与相机插值；左侧 `SLWaveMenu` 波浪模型菜单（2 列 7 胶囊 + 当前波型读数）；遥测 360×620 @ (W−372,54)；品牌 520×122 @ (8,10)；抽屉 300×226 @ (W−312,50)；相机按钮文案改「相机跟拍」。
- `src/sealaunch_sim/sealaunch_gazebo/worlds/sealaunch_buoy_rise_video.world`：v3 — 去掉 v2 的深蓝背景/SkyX 强制/水下补光/水线环（恢复最早显示）；浮筒 / 波场 / 物理不变。
- `GUI_Demo_Results/`：`SeaLaunchSim_浮筒HUD_v3_组图.png`、`SeaLaunchSim_浮筒HUD_v3_交互_组图.png`、两段 `..._HUD_v3_*_1080p.mp4`、`hud_v3/` 原始截帧 12 张；本文件。
- `docs/index.html`、`docs/tutorials.html`、`README.md`、`GUI_DEMO_CN.md` 增加 v3 节；`docs/assets/img/buoy_hud_v3*.png`、`docs/assets/video/SeaLaunchSim_浮筒50m_HUD_v3_*.mp4`。
- v2 的旧文件（`hud_v2/`、v2 组图/成片、`Buoy_HUD_CN.md`）保留为历史记录，不再代表当前代码的布局/相机。
