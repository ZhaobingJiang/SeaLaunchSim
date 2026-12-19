# SeaLaunchSim 波浪实验室（Wave Lab）

2026-12-18 新增。目标：在**不含无人机**的海洋场景中生成多种波浪，手动选择波型，并在界面上实时显示波浪运动过程。

> **2026-12-19 更新（默认波型规则）**：按用户要求，后续规则波优先 **Stokes 二阶波**，不规则波优先 **P-M 谱**；默认使用 **P-M 谱**，尽量不用 Airy。当前按键顺序为：`1` Stokes 2 阶、`2` Gerstner、`3` 长涌浪、`4` 多向规则叠加、`5` 线性 Airy、`6` P-M 谱（默认）、`7` JONSWAP。下文第 2 节参数表仍按原编号列出参数，仅键位顺序变化；旧版组图截取于重排前（Airy 为默认），界面与波型名称不受影响。

## 1. 功能概览

- **无无人机元素**：`sealaunch_wave_lab.world` 只包含海面、两座岛屿和天空；不 spawn `sealaunch_mini`，不加载飞行/坐标/遥测插件；HUD 也移除了“三维坐标”浮标和状态卡中的飞行状态，仅显示当前波浪模型与实时波面曲线。
- **7 种波浪模型**：5 种规则波 + 2 种不规则波谱，均可在运行时切换。
- **即时切换**：键盘 `1`–`7` 或鼠标点击 HUD 顶部胶囊；当前模型高亮，信息卡与曲线同步更新，3D 海面由 `/gazebo/set_wave_parameters` 服务即时更新。
- **运动过程可视化**：HUD 右下“实时波面过程”面板按 30 Hz 绘制 `η(x,t)` 曲线（`x ∈ [-40, 40] m`，`η ∈ [-0.9, 0.9] m`，160 根柱条），与 3D 海面使用同一组 3 分量参数和深水色散关系 `ω=√(gk)`。

## 2. 波浪模型

| 键 | 模型 | 类型 | 参数（number, a, T, scale, angle, steepness） | 说明 |
| --- | --- | --- | --- | --- |
| 1 | 线性 Airy 波 | 规则波 | 1, 0.28 m, 6.0 s, 1.0, 0°, 0.05 | 单分量经典正弦波，`H=0.56 m`，`λ=56.2 m` |
| 2 | Stokes 二阶波 | 规则波 | 1, 0.40 m, 6.5 s, 1.0, 0.15, 0.45 | 单分量二阶非线性，波峰更尖 |
| 3 | Gerstner 摆线波 | 规则波 | 1, 0.50 m, 5.4 s, 1.0, 0.25, 0.85 | 单分量摆线波，陡峭波峰，`H=1.00 m` |
| 4 | 长涌浪 | 规则波 | 1, 0.58 m, 10.0 s, 0.9, 0.3, 0.25 | 长周期、低陡度，`λ≈156 m` |
| 5 | 多向规则叠加 | 规则波 | 3, 0.30 m, 6.8 s, 1.0, 0.1, 0.75, 0.45 | 3 分量不同波长/振幅/方向叠加 |
| 6 | JONSWAP 谱 | 不规则波谱 | 3, 0.26 m, 7.5 s, 1.0, 0.2, 1.25, 0.65, 0.55 | 按 JONSWAP 形状离散为 3 分量，`Hs≈1.32 m` |
| 7 | P-M 谱 | 不规则波谱 | 3, 0.22 m, 8.5 s, 0.95, -0.25, 1.30, 0.85, 0.50 | Pierson–Moskowitz 谱离散为 3 分量，`Hs≈1.13 m` |

> 说明：Gazebo 波浪插件 `nasv_wavefieldModelPlugin` 的 `Param_V` 最多 3 个 Gerstner 分量；`number`、`scale`、`angle` 会生成 3 个不同 `a/k/ω/方向` 的分量（`Recalculate`）。因此“不规则波谱”采用 3 分量离散近似，公式为 `η = Σ aᵢ cos(kᵢx − ωᵢt + φᵢ)`，`Hₛ = 2.828·√Σ(aᵢ/2)²`。

## 3. 启动与切换

```bash
# 启动波浪实验室（默认 P-M 不规则波谱，3 分量，Hs≈1.13 m / Tp≈8.5 s）
bash GUI_Demo_Results/scripts/run_wave_lab.sh

# 切换模型：在 Gazebo 窗口按 1-7，或点击 HUD 顶部胶囊
# 也可以直接调用服务（在 WSL 中已 source ROS/devel）
rosservice call /gazebo/set_wave_parameters "{number: 3, amplitude: 0.26, period: 7.5, phase: 0.0, direction_x: 1.0, direction_y: 0.0, scale: 1.25, angle: 0.65, steepness: 0.55}"
```

切换服务由 HUD 插件通过 `QProcess::startDetached` 异步调用；实测冷启动约 0.5–2 s，3D 海面与曲线随后更新。

## 4. 界面与实现

- 世界：`src/sealaunch_sim/sealaunch_gazebo/worlds/sealaunch_wave_lab.world`（world 名 `sealaunch_wave_lab`，固定相机 `-5 -5 1.05` 朝向岛屿；无 `track_visual`、无无人机/NED/飞行插件）。
- 启动文件：`src/sealaunch_sim/sealaunch_gazebo/launch/sealaunch_mini_lake/sealaunch_wave_lab.launch`（`gazebo_gui` 节点加载 `libsealaunch_wavegui.so`）。
- HUD 插件：`src/sealaunch_sim/sealaunch_gui/src/sealaunch_wavegui_plugin.cc`（`SeaLaunchWaveHud`，Ogre 2D overlay，无原生 Qt 子窗口）。
- 预渲染素材：`GUI_Demo_Results/scripts/make_wave_assets.py` → `src/sealaunch_sim/sealaunch_gui/media/wave_*.png`。
- 抓帧：`xwd` + `ffmpeg`，原始分辨率 `1428×819`；由 `GUI_Demo_Results/scripts/run_wave_lab.sh` 与 `D:/NezhaSim_setup/capx.sh` 完成。

## 5. 验证记录（2026-12-18）

- 7 个模型逐一由键盘 `1`–`7` 切换并截图：`GUI_Demo_Results/wave_lab/01_airy.png` … `07_pm.png`；总览组图 `GUI_Demo_Results/SeaLaunchSim_波浪实验室_组图.png`。
- 服务验证：`/tmp/sealaunch_wave_service.log` 返回 `success: True`、`"Wave parameters updated successfully."`；2D 曲线与 3D 海面在 Gerstner/多向/JONSWAP/P-M 下均出现可见变化（Airy 最平缓，Gerstner 与多向最粗糙）。
- 世界模型清单（`/gazebo/get_world_properties`）：`sealaunch_island_main`、`sealaunch_island_east`、`sealaunch_ocean_waves`——确认无无人机模型。

## 6. 已知限制

- 2D 曲线用墙钟时间 `t`，3D 海面用 Gazebo 仿真时间；两者**相位不严格锁定**，但频率、振幅、波长一致。
- 不规则波谱为 3 分量离散近似，不是连续谱积分；`Hs` 与 `λ0` 由 3 分量参数近似计算。
- 重排后 7 个模型键位为 `1` Stokes 2 阶、`2` Gerstner、`3` 长涌浪、`4` 多向叠加、`5` 线性 Airy、`6` P-M（默认）、`7` JONSWAP；`wave_lab/` 下旧截图文件名与编号为 2026-12-18 首版顺序。
- 仅验证 WSL2 + WSLg + llvmpipe 软件渲染；原生 Linux 桌面未测试。
