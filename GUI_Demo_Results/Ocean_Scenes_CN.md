# SeaLaunchSim 海洋多场景与银河星空

2026-12-18 新增 5 个海洋场景（海洋·晨曦 / 海洋·晴天 / 海洋·黄昏 / 海洋·星夜 / 海洋·银河），
与原有 4 个湖面场景（湖面·晴空 / 湖面·晨曦 / 湖面·黄昏 / 湖面·星夜）一起，共 **9 个场景**。
所有场景都可以在 Gazebo 图形界面中**手动切换**：按键盘 `1`–`9`，或点击顶部「场景切换」胶囊栏中的对应按钮。

## 1. 场景一览

| 键 | 场景 ID | 顶部胶囊 | 世界 | 天空 / 光照 | 水色 / 氛围 |
| --- | --- | --- | --- | --- | --- |
| 1 | `lake_clear` | 湖面·晴空 | `sealaunch_lake_view` | SkyX 11 h | 湖面，浅蓝 |
| 2 | `lake_dawn` | 湖面·晨曦 | `sealaunch_lake_view` | SkyX 6.33 h | 湖面，暖橙 |
| 3 | `lake_dusk` | 湖面·黄昏 | `sealaunch_lake_view` | SkyX 19 h | 湖面，金橙 |
| 4 | `lake_night` | 湖面·星夜 | `sealaunch_lake_view` | SkyX 22 h | 湖面，月光蓝 |
| 5 | `ocean_dawn` | 海洋·晨曦 | `sealaunch_ocean_view` | SkyX 6.33 h | 外海，暖金晨云 + 海岛剪影 |
| 6 | `ocean_sunny` | 海洋·晴天 | `sealaunch_ocean_view` | SkyX 11 h | 外海，蓝海绿岛 + 亮云 |
| 7 | `ocean_dusk` | 海洋·黄昏 | `sealaunch_ocean_view` | SkyX 19 h | 外海，落日暖云 + 低角海面 |
| 8 | `ocean_starry` | 海洋·星夜 | `sealaunch_ocean_view` | SkyX 22 h | 外海，星夜 + 月光海面 |
| 9 | `ocean_milky` | 海洋·银河 | `sealaunch_ocean_milky_view` | 自定义 ESO 银河全景天球 | 外海，银河带 + 密集星场 + 月光海面 |

## 2. 手动切换方法

**方式 A：键盘（推荐）** — 在 Gazebo 窗口按 `1`–`9`（数字键），HUD 会把按键请求交给
`switch_scene.sh`，脚本停止当前仿真并以目标场景参数重新启动 Gazebo；新窗口的 HUD
会自动高亮对应胶囊。

**方式 B：鼠标** — 点击顶部场景胶囊栏中的任意按钮（标题「场景切换」右侧 9 个胶囊）。
点击命中区域由 HUD 插件按胶囊位置计算（`eventFilter` 的 `MouseButtonRelease`），
无需 Qt 按钮即可工作。

**方式 C：命令行**

```bash
cd ~/sealaunch_ws
bash GUI_Demo_Results/scripts/run_scene.sh ocean_milky   # 直接启动某一场景
bash GUI_Demo_Results/scripts/switch_scene.sh ocean_dawn  # 等价于按键切换
```

每次切换都会重启 Gazebo 世界，因此灯光、天空、水色、岛屿与初始位姿都能干净复位；
HUD 插件从环境变量 `SEALAUNCH_SCENE_ID` / `SEALAUNCH_THEME` / `SEALAUNCH_SCENE_NAME`
读取当前场景状态。旧脚本 `run_gui.sh` / `run_wave_gui.sh` 保留，仍可单独启动湖面/波浪案例
（对应 `SEALAUNCH_SCENE_ID=lake_clear` / `ocean_dusk` 的等效配置）。

## 3. 海洋场景实现

- **海面与波浪**：`sealaunch_gazebo/models/sealaunch_ocean_waves`（Gerstner 波 GLSL 材质，
  波高 0.12 m、周期 4.4 s），`sealaunch_gazebo/worlds/sealaunch_ocean_view.world` 与
  `sealaunch_ocean_milky_view.world` 中内联该波浪模型，叠加灰蓝色海底与大范围水面。
- **海岛**：`sealaunch_gazebo/models/sealaunch_island`（草地、岩石、沙滩三组几何体，
  主岛约 22 m × 10 m，位于机器人右前方约 46 m 处；另有远处小岛）。
- **相机**：`user_camera` 采用 `track_visual` 跟随 `sealaunch_mini`，偏移 `(-5, -5, 0.40)`
  （银河为 `(-5, -5, 0.45)`），使地平线位于画面中上部、同时保留海面、海岛和天空。
- **银河天球**：`sealaunch_gazebo/models/sealaunch_sky` 为半径 450 m 的 UV 球，
  使用 ESO 银河全景图（`materials/textures/milkyway.jpg`，4096×2048，由
  `GUI_Demo_Results/scripts/make_milkyway.py` 从 ESO 原图经倾角/色调映射生成），
  材质 `SeaLaunchSim/SkyDome` 关闭光照与深度写入；`ocean_milky` 主题下 HUD 关闭 SkyX
  （`GZ_SKYX_NONE`）并改用该天球，同时把 ambient 调暗到 `0.025/0.032/0.055` 并保留弱月光。
- **天空主题表**（HUD 插件 `kThemes`）：

| 主题 | `time`(h) | ambient (r,g,b) | 说明 |
| --- | --- | --- | --- |
| clear | 11.0 | 0.56, 0.60, 0.66 | 晴天 |
| dawn | 6.33 | 0.54, 0.42, 0.34 | 晨曦 |
| dusk | 19.0 | 0.48, 0.36, 0.29 | 黄昏 |
| night | 22.0 | 0.13, 0.16, 0.25 | 星夜（SkyX 星点+月亮） |
| milky | 22.0 | 0.025, 0.032, 0.055 | 银河（自定义天球，关闭 SkyX） |

## 4. HUD 与场景胶囊

- HUD 全部由 `sealaunch_gui` 插件通过 **Ogre 2D overlay** 渲染：品牌卡、9 场景胶囊、
  状态卡、操作提示均为 `make_hud_assets.py` 预渲染的 PNG（`src/sealaunch_sim/sealaunch_gui/media/`），
  动态文字（飞行状态、三维坐标）由 Gazebo `MovableText` 在 3D 场景中渲染。
  **关键点**：必须调用 `cam->OgreViewport()->setOverlaysEnabled(true)`，否则 overlay 不显示。
- 不创建原生 Qt 子窗口覆盖 GL 视口：在 WSLg/Mesa llvmpipe 下，原生子窗口在移动/多次重建后
  会变黑或留下旧像素残影（早期 Skeleton 实测）；Ogre overlay 与 MovableText 位于同一 GL 表面，稳定无残影。
- 状态判定：`水面待机`（|z| 小且浮力主导）、`跨介质出水`（穿越水面过渡）、`爬升/悬停`
  （离开水面后按 z 阈值 `z < 1.5 / < 2.0 / ≥ 2.0` 切换）；状态卡每 33 ms 依据位姿更新。

## 5. 验证记录（2026-12-18）

- `catkin build sealaunch_gui`：成功（多次增量构建 20–70 s；含 OgreOverlay 后全量 2m50s）。
- 实测切换：
  - 按 `5` → 海洋·晨曦（16:03:09 日志，`SeaLaunchSim_海洋_01_晨曦.png`）；
  - 按 `6` → 海洋·晴天（16:03:51，`SeaLaunchSim_海洋_02_晴天.png`）；
  - 按 `7` → 海洋·黄昏（`SeaLaunchSim_海洋_03_黄昏.png`）；
  - 按 `8` → 海洋·星夜（`SeaLaunchSim_海洋_04_星夜.png`）；
  - 按 `9` → 海洋·银河（`SeaLaunchSim_海洋_05_银河.png`）；
  - 鼠标点击「海洋·晴天」胶囊 → `switch_scene 16:08:59 -> ocean_sunny`（`pill_click_test.png`）。
- 切换耗时：约 35–50 s（软件渲染下 Gazebo 重启 + 模型加载）；抓图至少等待 45 s 更稳。
- 已知现象 / 说明：
  - 海洋场景水面在星夜/银河下仍偏亮（Gerstner 水面材质对月光与天空反射较强），
    属观感问题，可通过 `kThemes` 的 ambient 与 `TuneWater()` 的 `hdrMultiplier` 继续微调；
  - 银河带主要出现在画面右上，若需银河拱桥居中可继续调整 `make_milkyway.py` 的倾角/偏航或天球朝向；
  - 海洋·黄昏截图顶部天空区域较窄，可进一步抬高相机或等待更合适的波浪相位。
  - `D:\NezhaSim_setup\make_ocean_worlds.py` 为外部生成脚本，未与仓库内最终 world 的相机参数完全同步；
    以仓库内 `worlds/*.world` 为准（需重生成时按本文件第 3 节参数校正）。

## 6. 银河贴图版权

银河全景来自 **ESO / S. Brunier — The Milky Way panorama**（`https://www.eso.org/public/images/eso0932a/`），
使用 **CC BY 4.0** 许可。仓库中已做降采样、倾角/偏航旋转、色调与对比度调整（见 `make_milkyway.py`），
原图不随仓库分发；`NOTICE` 与本文件保留署名。若对外发布成品，请在致谢/素材说明中标注：
`Milky Way panorama © ESO/S. Brunier, CC BY 4.0`。

## 7. 产物文件

| 文件 | 说明 |
| --- | --- |
| `SeaLaunchSim_海洋_01_晨曦.png` | 海洋·晨曦（SkyX 06:20，暖金云层 + 海岛剪影） |
| `SeaLaunchSim_海洋_02_晴天.png` | 海洋·晴天（SkyX 11:00，蓝海绿岛；鼠标点击胶囊切换后截图） |
| `SeaLaunchSim_海洋_03_黄昏.png` | 海洋·黄昏（SkyX 19:00） |
| `SeaLaunchSim_海洋_04_星夜.png` | 海洋·星夜（SkyX 22:00，星点 + 月光海面） |
| `SeaLaunchSim_海洋_05_银河.png` | 海洋·银河（ESO 银河全景天球 + 星光海面） |
| `SeaLaunchSim_海洋多场景_组图.png` | 五场景 + 切换说明组图（1700×1790） |
| `SeaLaunchSim_湖面_HUD.png` | 湖面·晴空 HUD 对照截图 |
| `pill_click_test.png` | 鼠标点击「海洋·晴天」胶囊验证截图 |

生成脚本：`GUI_Demo_Results/scripts/run_scene.sh`、`switch_scene.sh`、`run_ocean_gui.sh`、
`make_hud_assets.py`、`make_milkyway.py`、`make_ocean_gallery.py`。
