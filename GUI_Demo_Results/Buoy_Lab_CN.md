# SeaLaunchSim 浮筒波浪实验室（无无人机 · 7 种波浪模型）

> 2026-12-19 新增。需求：界面中隐去无人机元素，在海洋水面生成可手动选择的不同类型波浪，包含
> **规则波 ≥5 种** 与 **不规则波 ≥2 种波谱**，并在界面上显示波浪的运动过程。

> **2026-12-19 更新（默认波型规则）**：按用户要求，规则波优先 **Stokes 二阶波**、不规则波优先 **P-M 谱**，默认采用 **P-M 谱**，尽量不用 Airy。当前按键顺序：`1` Stokes 2 阶、`2` Gerstner、`3` 长涌浪、`4` 多向规则叠加、`5` 线性 Airy、`6` P-M 谱（默认）、`7` JONSWAP。下表的 # 列为模型参数编号，键位以本条为准；`buoy_lab/` 下旧截图截于重排前。

## 1. 场景与交互

场景：`sealaunch_buoy_lab.world`（无无人机；只保留海洋、两座岛、天空与一个竖直浮筒）。
HUD 复用 `libsealaunch_wavegui.so`（Ogre 2D overlay，无原生 Qt 子窗口）：

| 位置 | 内容 |
|---|---|
| 右上 | 7 个波浪模型胶囊（规则波 5 个 + 不规则波 2 个），当前模型高亮 |
| 左下 | 当前波浪模型卡：名称、类型、公式、`a / T / λ / 波高 H / 陡度` 或 `Hs / λ0 / γ` |
| 右下 | 实时波面过程：`η(x,t)` 曲线，随波浪相位实时滚动，与 3D 海面同一组参数 |
| 3D 视口 | Gerstner 3D 海面 + 浮筒随波起伏；无 UAV、无螺旋桨、无起降指令 |

操作：

- 键盘 **1–7** 切换模型；
- 或点击右上角模型胶囊切换（`eventFilter` 命中测试）；
- 切换时 HUD 立刻高亮当前模型，HUD 曲线与 3D 海面同步更新（`/gazebo/set_wave_parameters`）。

## 2. 7 种波浪模型

| # | 分组 | 模型 | 参数（默认） | 说明 |
|---|---|---|---|---|
| 1 | 规则波（键 1） | Stokes 2 阶波 | a=0.26 m, T=5.6 s, λ=49.0 m, H=0.52 m, 陡度 0.14 | 二阶非线性，波峰尖/波谷平；规则波优先 |
| 2 | 规则波（键 2） | Gerstner 摆线波 | a=0.25 m, T=5.3 s, λ=44.0 m, H=0.50 m, 陡度 0.22 | 摆线波，波峰更尖、水质点做圆周运动 |
| 3 | 规则波（键 3） | 长涌浪 | a=0.16 m, T=8.6 s, λ=115.5 m, H=0.32 m, 陡度 0.05 | 长周期、长波长涌浪 |
| 4 | 规则波（键 4） | 多向规则叠加 | 3 分量：30°/60°/80°，a=0.17 m, T=5.3 s | 三分量方向谱叠加，海面更不规则 |
| 5 | 规则波（键 5） | 线性 Airy 波 | a=0.28 m, T=6.0 s, λ=56.2 m, H=0.56 m, 陡度 0.05 | 单分量经典正弦波；尽量不用 |
| 6 | 不规则波（键 6，默认） | Pierson–Moskowitz 谱 | Hs=1.13 m, λ0=112.8 m | 充分成长风浪谱，3 分量离散近似；不规则波优先 |
| 7 | 不规则波（键 7） | JONSWAP 谱 | Hs=1.32 m, λ0=87.8 m, γ=3.3 | 风浪成长谱，3 分量离散近似 |

`λ0` 为谱峰波长；不规则波按 JONSWAP/P–M 谱在 3 个频率上采样，叠加 3 个随机/固定相位分量
（波场着色器与 `Wavefield` 最多支持 3 个分量，故为谱的 3 分量近似；HUD 明示 `3 分量离散近似`）。

## 3. 浮筒模型与动力学

模型：`src/sealaunch_sim/sealaunch_gazebo/models/sealaunch_buoy/`（`r = 0.20 m, L = 1.0 m, m = 85.87 kg`）。

- 几何：竖直圆柱，底面为 link 原点；重心在底面上方 `0.30 m`（比几何中心低 `0.20 m`），
  `Ixx=Iyy=8.015 kg·m²`，`Izz=1.717 kg·m²`；初始吃水约 2/3（`z_com ≈ -0.367 m`）；
- 静稳性：`GM = BM - BG = 0.0483 m`，恢复刚度 `40.66 N·m/rad`，横摇固有周期约 3.4 s，垂荡周期约 2.0 s；
- 水动力插件：`sealaunch_buoy_hydro_plugin.cc`
  - 浮力：按浮筒轴线与波面 `η` 求浸没长度 `subLength`，浮心在浸没段中点；`F_b = ρgπr²·subLength`；
  - 波场：`asv::GetWavefield()` + `ComputeDepthDirectly()` 读当前 Gerstner 波面与质点速度；
  - Morison 阻力：沿浸没段 8 条 strip，`F_D = -0.5 ρ C_d D ds |v_r| v_r`；
  - 附加质量 `0.5 m`、附加转动惯量、线性阻尼 `25 N·s/m`、角阻尼 `6 N·m·s`；
  - 力/力矩限幅（8 倍重量 / 250 N·m），不随波浪漂走、不倾倒；
  - Gazebo transport 话题 `/gazebo/sealaunch_buoy_lab/buoy/state`（`Vector3d: z_com, roll_deg, sub_ratio`，每 10 步发布一次）。

实测（xwd 原始截图）：7 种波浪下浮筒均保持直立随波升降，波峰处抬高、波谷处下沉；
Gerster 陡波下可见轻微横摇后自恢复；不规则波下呈现不规则升沉/纵摇。浮筒为自由漂浮、无系泊。

## 4. 启动方式

```bash
# 在 WSL（NezhaSim-Ubuntu20.04）中，先确保工作区已编译：
source /opt/ros/noetic/setup.bash
cd /root/sealaunch_ws && catkin build sealaunch_plugins

# 启动浮筒波浪实验室（无无人机）
bash /root/sealaunch_ws/GUI_Demo_Results/scripts/run_buoy_lab.sh
```

或直接：

```bash
export GAZEBO_MODEL_PATH="$WS/src/sealaunch_sim/sealaunch_gazebo/models:$WS/src/sealaunch_sim/third_party/asv_wave_sim/asv_wave_sim_gazebo/world_models:$GAZEBO_MODEL_PATH"
roslaunch sealaunch_gazebo sealaunch_buoy_lab.launch paused:=false
```

日志：`GUI_Demo_Results/work/buoy_lab.log`。

## 5. 文件清单

| 文件 | 作用 |
|---|---|
| `worlds/sealaunch_buoy_lab.world` | 浮筒波浪场景（无 UAV，Gerstner 波场 + 浮筒 + 岛） |
| `launch/sealaunch_mini_lake/sealaunch_buoy_lab.launch` | 启动 gzserver + gzclient（加载 Wave Lab HUD 插件） |
| `models/sealaunch_buoy/{model.config,model.sdf}` | 浮筒模型（几何/惯量/视觉） |
| `sealaunch_plugins/src/sealaunch_buoy_hydro_plugin.cc` | 浮筒浮力/波浪力/阻力/阻尼 + 遥测插件 |
| `GUI_Demo_Results/scripts/run_buoy_lab.sh` | 一键启动脚本 |
| `GUI_Demo_Results/buoy_lab/buoy_w1..w7.png` | 7 个模型实机原始抓图（1428×819） |
| `GUI_Demo_Results/SeaLaunchSim_浮筒波浪实验室_组图.png` | 7 模型对比组图 |

## 6. 已知边界

- 浮筒为刚体 6 自由度自由漂浮，不做缆绳/锚泊；水平方向会随波浪缓慢漂移；
- 波浪场对浮筒为单向耦合（浮筒不反作用于波面）；
- 不规则波用 3 分量离散近似（受 Gazebo/着色器 3 分量上限约束）；
- 浮筒遥测当前在 Gazebo transport 话题上（`/gazebo/sealaunch_buoy_lab/buoy/state`），HUD 面板展示的是波面曲线；
  若需在 HUD 上叠加浮筒升沉/横摇曲线，可继续接入该话题（待扩展）。

---

SeaLaunchSim · 开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司 · 开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯 · 基于上海交通大学海洋学院NezhaSim开源平台开发 · 2026-12-19
