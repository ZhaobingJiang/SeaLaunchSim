# SeaLaunchSim 更名说明（Rebranding Notes）

本仓库由原 **NezhaSim** 代码库（上海交通大学 Nezha Lab）按“面向海面发射的折叠无人机发射过程智能控制及精细化模拟方法研究”项目要求完成品牌与归属更名，并保留原 BSD-3-Clause 许可与上游署名。

## 1. 新名称

| 项目 | 名称 |
|---|---|
| 英文平台名 | **SeaLaunchSim** |
| 英文全称 | **SeaLaunchSim: An All-Domain Simulator for Sea-Surface Launch of Folding UAVs** |
| 中文平台名 | **面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台** |
| 开发单位 | **无人飞行器技术全国重点实验室**（National Key Laboratory of Unmanned Aerial Vehicle Technology） & **南京欧帕提亚信息科技有限公司** |
| 开发者 | **昌敏、江召兵、蔡金延、王亮、杨旭凯** |
| 开源平台归因 | **基于上海交通大学海洋学院NezhaSim开源平台开发** |
| ROS 工作空间 | `sealaunch_ws` |
| ROS 包 | `sealaunch_description`、`sealaunch_gazebo`、`sealaunch_plugins` |
| 配套软件著作权口径 | SeaLaunchSim 跨介质耦合仿真平台；SeaLaunchSim-HIL 发射控制硬件在环仿真平台 |

命名理由：`Sea` 对应海面/海上发射，`Launch` 对应折叠无人机发射与起飞过程，`Sim` 表明仿真平台属性；与建议书“跨介质发射动力学实时耦合仿真平台”“发射控制硬件在环仿真平台”两项软件著作权和项目名称直接对齐，同时不再沿用原实验室/神话符号。实验室全称放在署名、版权、界面与文档归属中，平台保持独立产品名。

## 2. 命名对照表

| 旧名称 | 新名称 | 说明 |
|---|---|---|
| `NezhaSim` / `NezhaSim2` | `SeaLaunchSim` | 平台名、标题、图表说明、URL 文本 |
| `The Nezha Lab` / `Nezha Lab` / `SJTU Nezha Lab` | `National Key Laboratory of Unmanned Aerial Vehicle Technology` | 文件头、package.xml、license 页脚等归属 |
| `Nezha` | `SeaLaunch` | 机器人系列名、C++ 类名、插件名 |
| `nezha` | `sealaunch` | 目录、文件、ROS 包、topic、参数、脚本、模型、库名 |
| `NEZHA` | `SEALAUNCH` | 环境变量与宏 |
| `src/nezha_sim` | `src/sealaunch_sim` | ROS 源码根 |
| `nezha_description` / `nezha_gazebo` / `nezha_plugins` | `sealaunch_description` / `sealaunch_gazebo` / `sealaunch_plugins` | 三个 ROS 包 |
| `Nezha-Mini` / `Nezha-F` / `Nezha-Husky` / `Nezha-Beetle` / `Nezha-Rocket` | `SeaLaunch-Mini` / `SeaLaunch-F` / `SeaLaunch-Husky` / `SeaLaunch-Beetle` / `SeaLaunch-Rocket` | 机器人型号 |
| `nezha_mini` / `nezha_f` / `nezha_husky` / `nezha_beetle` / `nezha_rocket` | `sealaunch_mini` / `sealaunch_f` / `sealaunch_husky` / `sealaunch_beetle` / `sealaunch_rocket` | 模型目录、xacro、资源名 |
| `/nezha_mini/...` | `/sealaunch_mini/...` | ROS 命名空间、topic、service |
| `nezha_ws` | `sealaunch_ws` | 构建工作空间与文档命令 |
| `nezha.repos` | `sealaunch.repos` | vcstool 清单 |
| `NEZHA_*` | `SEALAUNCH_*` | 环境变量（如 `SEALAUNCH_PROFILE_DIR`） |
| `libnezha_*.so` | `libsealaunch_*.so` | Gazebo 插件库 |
| `NezhaSurfacePlugin` 等 | `SeaLaunchSurfacePlugin` 等 | 插件类名（首字母大写 `Nezha`→`SeaLaunch`） |
| `Sjtu nezhalab1.png` / `Sjtu nezhalab_reverse.png` | `sealaunch_tex1.png` / `sealaunch_tex1_reverse.png` | 机体贴图（内容重绘为新实验室/平台视觉） |
| `prob_nezhasim_lower` / `prob_nezhasim_upper` | `prob_sealaunchsim_lower` / `prob_sealaunchsim_upper` | 控制器参数 |
| `Nezha-f-hit` / `Nezha-F-testing` 等脚本目录 | `SeaLaunch-f-hit` / `SeaLaunch-F-testing` | 脚本目录 |

> 注：`NezhaSim` 中的 “Nezha” 不是独立词元，改名时先处理 `NezhaSim`/`nezhasim`，再处理 `Nezha`/`nezha`/`NEZHA`，避免出现 `SeaLaunchSim` 被二次替换。

## 3. 已修改范围

1. **源码内容**：三个 ROS 包、C++ 插件、xacro/URDF/SDF、launch、world、配置、Python 脚本、CMakeLists/package.xml 全部完成命名替换（首轮 373 个文件、二次补改 35 个文件，含 27 个 DAE、`.gitmodules`、`sealaunch.repos`、`src/rotors_msgs` 等）。
2. **路径与文件**：`src/nezha_sim` → `src/sealaunch_sim`；模型、launch、脚本、world、mesh、贴图等 184 个文件/目录完成改名；旧 `nezha_ws` 占位链接已删除。
3. **图形与品牌资产**：重绘 `sealaunch_tex1.png`、`sealaunch_tex1_reverse.png`，更新 `sealaunch_f*` 的 `logo.png`、Gazebo 启动图 `logo.gif` 与文档站 `logo.gif`/`favicon`。2026-12-19 按新平台全称、开发单位、开发者与 NezhaSim 开源平台归因重排 logo（`GUI_Demo_Results/scripts/make_logo_brand.py` 可复现），并同步更新 HUD 品牌卡 `brand_wave.png`（520×122）与旧版 HUD 品牌卡 `brand.png`（436×105），以及机体贴图 `sealaunch_tex1.png`（8 份）与 `sealaunch_tex1_reverse.png`（3 份）。
4. **文档与网站**：重写根 `README.md`、`src/sealaunch_sim/README.md`、`docs/` 站点（index/architecture/robots/tutorials/installation）；保留并更新 `src/sealaunch_sim/docs/tutorials/` 7 篇教程；新增 `NOTICE`、`REBRANDING.md`。
5. **GUI 验证材料**：按新品牌重跑湖面与波浪环境起飞案例，重新生成截图、组图、遥测曲线、GIF 与 MP4，并更新 `GUI_Demo_Results/`、`GUI_DEMO_CN.md`、`INSTALL_VERIFICATION_CN.md`。
6. **上游论文图表**：原 `docs/assets/img/fig_*`、`poster.webp`、`sealaunchsim2-*.gif`、旧 `sealaunchsim_highlights.mp4` 与 `fig_main.pdf` 属于上游论文/旧品牌材料，已移出发布目录（备份在安装资料区的 `legacy_docs_assets/`），站点不再引用。

## 4. 刻意保留的旧名称（合规与可追溯）

- `LICENSE`、`src/sealaunch_sim/LICENSE`：保留 BSD-3-Clause 原文与原版权人（Shanghai Jiao Tong University），这是许可证要求。
- `NOTICE`：保留上游仓库 URL、原论文题名/DOI/作者与“NezhaSim”名称，用于说明衍生关系与引用。
- 文件头 `Original author: Jiaqing "Lance" Wang <jiaqing.wang@sjtu.edu.cn>`：保留原作者邮箱。
- 上游第三方包（`third_party/` 下 `uuv_simulator-noetic`、`rotors_simulator`、`asv_wave_sim`、`husky`、`mav_comm`、`mavlink_sitl_gazebo`、`gazebo_ros_link_attacher`、`glog_catkin`、`catkin_simple` 等）保持原包名、原版权与提交号，不做品牌替换，避免破坏上游兼容性。
- 原始论文引用与 BibTeX 键 `wang2026nezhasim` 保留，用于准确指向原论文。

## 5. 安装目录说明

当前安装目录仍名为 `NezhaSim-An-All-Domain-Simulator`（沿用上一阶段用户指定目录，避免中断当前工作区会话）。仓库内部的源码、包、模型、文档与脚本已全部更名；若需彻底重命名目录，建议在关闭本会话后执行：

```powershell
Rename-Item "NezhaSim-An-All-Domain-Simulator" "SeaLaunchSim-An-All-Domain-Simulator"
```

随后在 WSL 中重建（或更新 `sealaunch_ws` 符号链接与 `sealaunch_meshes` 旁路）即可。构建产物（`build/`、`devel/`、`.catkin_tools/`）中会保留安装路径字符串，属于 CMake 绝对路径记录，不是源码品牌残留。

## 6. 构建与运行验证

验证记录见 `INSTALL_VERIFICATION_CN.md`、`GUI_DEMO_CN.md` 与 `GUI_Demo_Results/README.md`。
