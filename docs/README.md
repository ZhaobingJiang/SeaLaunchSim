# SeaLaunchSim 文档站

本目录是 SeaLaunchSim 的静态技术文档站（源码在仓库根目录的 `src/sealaunch_sim/`）。

## 页面

| 页面 | 内容 |
| --- | --- |
| `index.html` | 首页：平台定位、能力卡、GUI 案例、动态图/视频索引 |
| `architecture.html` | 分层架构、核心包、物理插件、world 场景、数据流、三相位状态机 |
| `robots.html` | SeaLaunch-Mini / F / Husky / UUV / Beetle / Rocket 与启动命令 |
| `tutorials.html` | 从启动湖面场景到起飞、力查询、GUI 案例复现、PSC 与 HIL |
| `installation.html` | Ubuntu 20.04 原生与 WSL2/WSLg 安装、构建、网格路径、验证 |

## 本地预览

```powershell
# 在仓库根目录
python -m http.server 8080 --directory docs
# 打开 http://127.0.0.1:8080/
```

## 资源

- `assets/css/style.css`：浅色科技蓝主题；
- `assets/img/architecture.png`：D2 绘制（源文件 `assets/architecture.d2`）；
- `assets/img/demo_*.png`：由 `GUI_Demo_Results/` 复制的界面截图、组图与遥测曲线（2026-12-18 重跑版）；
- `assets/img/logo.gif`、`favicon.svg`：SeaLaunchSim 品牌标识。

原 NezhaSim 论文配图、旧版演示 GIF/视频已移出 `docs/`，保留在仓库外的工作备份 `D:\NezhaSim_setup\legacy_docs_assets\`；如需查阅原始论文配图，请参考上游 NezhaSim 仓库或论文 DOI: 10.1109/TASE.2026.3755737。

## 说明

- 页面中的图片、数据与命令均来自本仓库当前版本（SeaLaunchSim，2026-12-18）。
- 文档站不依赖任何外部 CDN；离线可用。
