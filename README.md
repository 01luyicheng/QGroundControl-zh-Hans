# QGroundControl 简体中文版（zh-Hans）

> **声明**：本仓库是非官方的社区简体中文发行版，由社区维护，与 QGroundControl、Dronecode、ArduPilot、MAVLink 官方均无隶属关系。QGroundControl 的版权归上游作者与贡献者所有；使用问题请反馈到本仓库，而不是上游。

## 这是什么

本仓库是 [mavlink/qgroundcontrol](https://github.com/mavlink/qgroundcontrol) 的简体中文发行版：在上游 master 之上补齐并完善简体中文界面，为中国大陆用户加上开箱可用的地图图源和首屏定位，并让飞控告警显示成中文。功能与 MAVLink 协议同上游一致，面向使用 **ArduPilot** 或 **PX4** 开源飞控的中国大陆用户：高校教学与科研、行业集成、飞手外场作业。

> 需要中文界面和国内可用地图时选本发行版；其他情况建议直接使用上游官方版本。

## 与上游原版的差异

以下各条都可以在本仓库代码中核对。

- **界面全中文**：补齐并校订上游的 zh_CN 翻译目录（`translations/qgc_source_zh_CN.ts`、`translations/qgc_json_zh_CN.ts`，合计约 8750 条），并为上游尚未用 `qsTr()` / `tr()` 包裹的用户可见字符串补上翻译入口。仍保留英文的只剩协议名（如 `RTP/UDP H.264`）等个别条目。
- **飞控告警中文显示（STATUSTEXT）**：飞控发来的运行消息和解锁前检查（PreArm）提示，在消息面板、飞行页横幅和语音播报中显示中文。内置两套语料，按飞控固件自动选用：ArduPilot 216 条、PX4 160 条（均含精确匹配与正则模板）。仅在界面语言为中文时启用，语料未覆盖的消息原样显示；日志、校准流程和逻辑判断仍使用英文原文。
- **错误排查建议**：内置 110 条常见错误 / PreArm 告警的中文排查建议。PreArm 告警条提供「查看排查建议」入口，错误消息弹窗中也可折叠展开对应的排查步骤。
- **参数中文说明**：内置 Copter / Plane 常用参数中文字典（当前 837 条），覆盖短描述、长描述与常用枚举/位掩码显示标签，参数名保持英文原名。字典中的机翻初稿条目会在长描述末尾标注「机翻初稿，待人工校对；仅供参考，请以固件官方文档为准」，非机翻条目不加此标注。
- **进度数值显示**：参数读取、固件刷写、日志下载与离线地图下载等处显示百分比或已读/总数。
- **首次启动可选语言**：首启的初始设置对话框新增「界面语言」下拉框，默认跟随系统；之后可在「应用程序设置 → 通用 → 语言」修改。
- **中国大陆可用的地图**：
  - **高德地图（AMap）**：本仓库新增的图源，分街道图与卫星图，无需 key，中国大陆可直连，最高 18 级。叠加物、任务与地图拾取已在显示层按基准转换为 GCJ-02 以对齐高德底图；存储、任务、参数与日志仍使用 WGS-84。3D 地形/DEM 与 OpenStreetMap 建筑仍按 WGS-84 查询，在高德底图下可能偏移数百米；精确测绘请使用天地图或本地测绘影像。
  - **天地图（TianDiTu）**：上游已有，与 WGS-84 对齐、无偏移，需自备免费 key。
  - 系统地区为中国大陆且从未保存过地图设置时，默认使用高德街道图；已填写天地图 key 则默认天地图卫星图。其他地区保持上游默认。
- **按地区显示首屏地图**：首次启动且没有保存过地图位置时，按系统地区定位到相应的国家或地区（内置 43 个国家/地区的对照表，中国大陆为全国视野），不再停在大西洋 (0, 0)。
- **断网提示**：系统报告无网络连接时，地图顶部显示「当前无网络连接，仅可使用已缓存的地图瓦片」的非阻断横幅。
- **不做应用内版本检查**：上游的自动更新检查会把用户引向英文官方安装包，本仓库将其关闭；新版本以本仓库 Releases 页为准。
- **本地测绘影像叠加方案**：借助上游自带的「自定义地图 URL」图源，可以把用户自有的 GeoTIFF 测绘影像切成瓦片、在本地提供服务后作为底图，覆盖范围之外回退天地图。这套脚本工具链尚未打包进安装包，需要请提 issue 联系。

## 下载

到 [Releases 页](https://github.com/01luyicheng/QGroundControl-zh-Hans/releases/latest) 下载最新版。每个平台一个安装包，另附同名的 `.sha256` 校验文件。

| 平台 | 文件 | 系统要求 | 说明 |
| --- | --- | --- | --- |
| Windows x64 | `QGroundControl-installer-AMD64.exe` | Windows 10（1809 及以上）、Windows 11 | 安装程序 |
| macOS | `QGroundControl.dmg` | macOS 14.4 及以上 | 通用包，Apple Silicon 与 Intel（Haswell 及更新机型）均可运行 |
| Linux x86_64 | `QGroundControl-x86_64.AppImage` | Ubuntu 24.04 / 26.04 LTS（glibc 2.38 及以上） | 免安装 |

本仓库目前不提供 Android 和 iOS 安装包。页面底部「上游 README（英文原文）」里的下载按钮指向英文官方版本，不是本发行版。

## 校验下载文件

把安装包和同名的 `.sha256` 文件放到同一目录，再按系统执行。

Windows（PowerShell）：

```powershell
Get-FileHash .\QGroundControl-installer-AMD64.exe -Algorithm SHA256
Get-Content .\QGroundControl-installer-AMD64.exe.sha256
```

两条命令输出的哈希值应一致（不区分大小写）。

Linux：

```bash
sha256sum -c QGroundControl-x86_64.AppImage.sha256
```

macOS（自带 `shasum`；装了 coreutils 也可以用 `sha256sum -c`）：

```bash
shasum -a 256 -c QGroundControl.dmg.sha256
```

## 安装须知

**安装包没有代码签名**：发布流程里没有签名和公证步骤，所以系统会给出安全提示。请先按上一节核对 sha256，再继续。

- **Windows**：安装程序未签名，SmartScreen 会提示「未知发布者」或「Windows 已保护你的电脑」。核对 sha256 后点击「更多信息 → 仍要运行」。
- **macOS**：应用只做了 ad-hoc 签名，未经 Apple 公证。首次打开若被拦截，在「系统设置 → 隐私与安全性」里选择「仍要打开」。
- **Linux**：AppImage 需要先赋予可执行权限：

  ```bash
  chmod +x QGroundControl-x86_64.AppImage
  ./QGroundControl-x86_64.AppImage
  ```

  Ubuntu 等系统需要先安装 FUSE 等运行库（与上游文档一致）：

  ```bash
  sudo apt install -y libfuse2 libxcb-xinerama0 libxkbcommon-x11-0 libxcb-cursor0
  ```

  连接飞控前，把自己的账号加入 `dialout` 组并重新登录，否则没有串口权限：

  ```bash
  sudo usermod -aG dialout "$(id -un)"
  ```

从旧版汉化包升级：`zh-v5.2.0.15` 起的发布包按正式版构建，使用 `QGroundControl` 配置目录；更早的 Daily 构建使用独立的 `QGroundControl Daily` 目录，旧数据不会自动迁移，详见 [README.zh-CN.md](README.zh-CN.md)。

## 已知限制

- **高德地图的剩余限制**：高德瓦片使用 GCJ-02，叠加物、任务与地图拾取已在显示层对齐高德底图；但 3D 地形/DEM 与 OpenStreetMap 建筑仍按 WGS-84 查询，默认高德地图下可能出现数百米的数据位置偏移。高德瓦片最高到 18 级。高德适合看道路和周边环境，**精确测绘请改用天地图或本地测绘影像**（见上方本地测绘影像叠加方案）。
- **天地图需要自备 key**：到[天地图开放平台](https://lbs.tianditu.gov.cn)免费申请，填入「应用程序设置 → 地图 → 令牌」。填好后，地图提供商选高德时页面上会出现「切换到天地图（无偏移）」按钮，可一键换图；没有 key 时显示的是「填写天地图 key」按钮。
- **参数中文说明为参考性质**：内置 Copter / Plane 常用参数中文字典（当前 837 条），未命中或非中文界面时回退英文原文，参数名保持英文。部分条目为机翻初稿（字典中 `machine: true` / `needs-review`），其长描述末尾会标注「机翻初稿，待人工校对；仅供参考，请以固件官方文档为准」，请以飞控固件官方文档为准。
- **术语按惯例保留英文**：GNSS、RTK、MAVLink、RTL 等缩写不做翻译。
- **飞控告警与排查建议只覆盖常见条目**：语料/建议未覆盖的消息原样显示英文；PX4 健康检查（Health & Arming Check）列表与 Comms Lost 等路径暂未接入中文排查建议。
- **安装包未签名**：Windows 安装程序未签名，macOS 仅 ad-hoc 签名、未公证，详见上方「安装须知」。
- **海外图源在中国大陆可能打不开**：Bing、Google、Mapbox 等上游图源需要能访问境外网络。

## 如何反馈问题

请到本仓库的 [Issues](https://github.com/01luyicheng/QGroundControl-zh-Hans/issues) 提交，并附上：

- 使用的版本号（例如 `zh-v5.2.0.25`）；
- 操作系统及版本；
- 飞控类型与固件版本（例如 Pixhawk 硬件 + ArduPilot Copter 4.5.x，或 PX4 v1.15）；
- 复现步骤与截图；
- 日志文件，或消息面板里的原文。

## 向上游贡献

通用性的修复会尽量回馈上游。目前已合并到 [mavlink/qgroundcontrol](https://github.com/mavlink/qgroundcontrol) 的 PR：

- [#15476](https://github.com/mavlink/qgroundcontrol/pull/15476)：为用户可见字符串补上翻译包裹，并修正拼接语序
- [#15617](https://github.com/mavlink/qgroundcontrol/pull/15617)：天地图 18 级以上由 18 级瓦片放大显示
- [#15621](https://github.com/mavlink/qgroundcontrol/pull/15621)：离线瓦片集只为确有瓦片的层级创建
- [#15640](https://github.com/mavlink/qgroundcontrol/pull/15640)：图源可指定 User-Agent，天地图改用非浏览器 UA 以避开 403

## 许可证

QGroundControl 采用 **Apache-2.0 / GPL-3.0 双许可**，可任选其一，全文见 [LICENSE-APACHE](LICENSE-APACHE) 与 [LICENSE-GPL](LICENSE-GPL)，上游的许可说明见 [COPYING](.github/COPYING.md)。版权与功劳属于 QGroundControl 的原作者与贡献者；本仓库新增的翻译与改动以相同许可发布。GCJ-02 区域判定所用 pnpoly 算法的版权声明见 [PRCoords-NOTICE.txt](src/Utilities/Geo/PRCoords-NOTICE.txt)，该文件随安装包一并分发。上游 README 中的版权、许可与致谢声明原样保留在下方。

---

## 上游 README（英文原文）

以下为上游 [mavlink/qgroundcontrol](https://github.com/mavlink/qgroundcontrol) README 的英文原文，为保留出处与各项声明而转载（仅把标题层级下调一级以并入本页）。其中的徽章、下载按钮和链接均指向上游官方版本，不是本发行版；中文版请使用上方的下载地址。

<p align="center">
  <img src="https://raw.githubusercontent.com/Dronecode/UX-Design/35d8148a8a0559cd4bcf50bfa2c94614983cce91/QGC/Branding/Deliverables/QGC_RGB_Logo_Horizontal_Positive_PREFERRED/QGC_RGB_Logo_Horizontal_Positive_PREFERRED.svg" alt="QGroundControl Logo" width="500">
</p>

<p align="center">
  <a href="https://github.com/mavlink/QGroundControl/releases"><img src="https://img.shields.io/github/v/release/mavlink/QGroundControl" alt="Latest Release"></a>
  <a href="https://github.com/mavlink/qgroundcontrol/blob/master/.github/COPYING.md"><img src="https://img.shields.io/github/license/mavlink/QGroundControl" alt="License"></a>
  <a href="https://github.com/mavlink/QGroundControl/actions/workflows/linux.yml"><img src="https://github.com/mavlink/QGroundControl/actions/workflows/linux.yml/badge.svg" alt="Linux Build"></a>
  <a href="https://securityscorecards.dev/viewer/?uri=github.com/mavlink/qgroundcontrol"><img src="https://img.shields.io/ossf-scorecard/github.com/mavlink/qgroundcontrol?label=openssf%20scorecard" alt="OpenSSF Scorecard"></a>
  <a href="https://crowdin.com/project/qgroundcontrol"><img src="https://badges.crowdin.net/qgroundcontrol/localized.svg" alt="Crowdin"></a>
  <a href="https://discord.com/channels/1022170275984457759/1022185820683255908"><img src="https://img.shields.io/discord/1022170275984457759?logo=discord&logoColor=white&label=Discord" alt="Dronecode Discord"></a>
  <a href="https://doi.org/10.5281/zenodo.595404"><img src="https://zenodo.org/badge/DOI/10.5281/zenodo.595404.svg" alt="DOI"></a>
</p>

**QGroundControl** (QGC) is a Ground Control Station (GCS) for UAVs, providing full flight control
and mission planning for any *MAVLink-enabled* drone, including *PX4* and *ArduPilot* platforms.

### Features

- **Mission planning** — plan, edit, and fly autonomous waypoint, survey, and structure-scan missions.
- **Live Fly View** — real-time flight display with map, instruments, and full vehicle telemetry.
- **Vehicle setup** — guided wizards for sensor calibration, radio, flight modes, and power.
- **Parameter tuning** — inspect and edit every vehicle parameter through the Fact System.
- **Video streaming** — GStreamer-based UDP RTP / RTSP video with recording in the Flight Display.
- **Multi-vehicle** — connect to and monitor multiple vehicles simultaneously.
- **MAVLink tooling** — built-in MAVLink Inspector, console, and log download/analysis.
- **Cross-platform** — Windows, macOS, Linux, Android, and iOS from a single codebase.

### Download

Grab the latest stable build for your platform, or see all assets on the
[releases page](https://github.com/mavlink/QGroundControl/releases/latest):

<p align="center">
  <a href="https://github.com/mavlink/QGroundControl/releases/latest/download/QGroundControl-installer-AMD64.exe"><img src="https://img.shields.io/badge/Windows-0078D6?logo=windows&logoColor=white" alt="Windows"></a>
  <a href="https://github.com/mavlink/QGroundControl/releases/latest/download/QGroundControl.dmg"><img src="https://img.shields.io/badge/macOS-000000?logo=apple&logoColor=white" alt="macOS"></a>
  <a href="https://github.com/mavlink/QGroundControl/releases/latest/download/QGroundControl-x86_64.AppImage"><img src="https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black" alt="Linux (AppImage)"></a>
  <a href="https://github.com/mavlink/QGroundControl/releases/latest/download/QGroundControl.apk"><img src="https://img.shields.io/badge/Android-3DDC84?logo=android&logoColor=white" alt="Android"></a>
</p>

### Links

- [Official Website](https://qgroundcontrol.com)
- [User Manual](https://docs.qgroundcontrol.com/master/en/qgc-user-guide/)
- [Developer Guide](https://docs.qgroundcontrol.com/master/en/qgc-dev-guide/) / [Build Instructions](https://docs.qgroundcontrol.com/master/en/qgc-dev-guide/getting_started/)
- [Discussion & Support](https://docs.qgroundcontrol.com/master/en/qgc-user-guide/support/support.html)
- [Dronecode Discord](https://discord.com/channels/1022170275984457759/1022185820683255908)
- [Security Policy](.github/SECURITY.md)
- [Code of Conduct](.github/CODE_OF_CONDUCT.md)
- [License](https://github.com/mavlink/qgroundcontrol/blob/master/.github/COPYING.md)

### Contributing

QGC is open source and welcomes contributions. See [AGENTS.md](AGENTS.md) for build/test/lint
commands and coding conventions, and [.github/CONTRIBUTING.md](.github/CONTRIBUTING.md) for
architecture patterns and the contribution workflow.

QGC's interface is translated by the community — help translate it into your language on
[Crowdin](https://crowdin.com/project/qgroundcontrol).

### Star History

[![Star History Chart](https://star-history.dera.page/svg?repos=mavlink/qgroundcontrol&type=date&legend=top-left)](https://star-history.dera.page/#mavlink/qgroundcontrol&type=date&legend=top-left)
