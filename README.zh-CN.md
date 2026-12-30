# QGroundControl 简体中文汉化版（zh-CN Localization）

本仓库是 [mavlink/qgroundcontrol](https://github.com/mavlink/qgroundcontrol) 的简体中文汉化版，**非官方**构建。在上游 master 基础上完成了一次系统性翻译审核与修复，构建产物由 GitHub Actions 发布到 [Releases](../../releases)。

> 本文是落地页 [README.md](README.md) 的详细说明，只保留实现细节和注意事项；下载、校验、安装须知、已知限制与反馈方式的摘要都在 README.md，这里不再重复。

## 相比上游的改动

### 1. 翻译修正（准确性）

- 修正 138 处错译（`qgc_source_zh_CN.ts` 130 条 + `qgc_json_zh_CN.ts` 8 条），典型问题包括：
  - 术语错误：「点式车辆」→「载具指向」、UTM「时区」→「投影带」、摇杆「水平」→「偏航」、直升机「集体稳定曲线」→「总距稳定曲线」
  - 机翻破碎：「内部错误:呼叫车辆_requestNextMission…」等
  - 占位符被篡改、「值: %1%」凭空多百分号、译文混入 `&apos;s`、零宽字符、繁体混入等
- 批量补翻 755 条高可见度条目（两轮：450 条工具栏/链路/电池/规划/校准/RTK/日志，305 条蓝牙/机架固件插件/云台/电调/安全组件等），未翻译条数从约 2386 条降至约 1644 条。

### 2. i18n 改造

- 为 25 处未包裹翻译函数的用户可见字符串补上 `qsTr()`（QML）/ `tr()` / `QCoreApplication::translate()`（C++），涉及 VehicleConfigView、BluetoothSettings、ParameterEditorController、MAVLinkProtocol、QGCMapEngineManager、FirmwareImage 等。
- 顺带修复「半句在 qsTr 外拼接」导致的语序硬伤（如 "… tiles)"、"… [Connected]" 片段），改为完整的 `%1` 模板。

### 3. 翻译全量覆盖（2026-11-22）

- ts 与源码全量对齐：从 src/（含 .js）重新提取全部 `tr/qsTr/translate` 条目，补入 `qgc_source_zh_CN.ts` 1517 条、`qgc_json_zh_CN.ts` 346 条（此前这些句子因不在 ts 中运行时直接英文回退）。
- 两个 ts 持续翻译收尾：固件刷写、PX4/ArduPilot 传感器校准、失控保护/安全设置页描述、日志事件目录、地图/视频/摇杆交互、电机识别、连接错误、MockLink 模拟器页面等用户可见文案已有中文。纯缩写、单位、参数名、文件 glob 与固件机架模式名按需要保留原文。
- 上游合并后补漏：同步 MapTiles/GeoMap 重构时，部分新出现的 `qsTr()`/`tr()` 字符串未进入本地目录，运行时会回退英文。已为这些条目补齐 context 与译文（日志查看、离线地图、传感器摘要、固件升级、摇杆设置、载具配置、PX4 调参、参数与 KML 文件对话框等）。
- 术语统一：vehicle=载具、failsafe=故障保护、arm=解锁、disarm=上锁、fence=围栏、RTL=返航，并修正基线遗留的繁体字与禁用词。
- 现状（`zh-v5.2.0.26`）：两个 ts 目录合计 8757 条（源码 6642 + JSON 2115），标记为未完成的仅 16 条，都是不需要翻译的条目——网络协议名（`RTP/UDP H.264`、`RTSP (H.264)`、`MPEG-TS (UDP)` 等）、`ULog`、`DataFlash`、`2D,3D`、`%1, %2` 与空字符串。

### 4. 飞控消息友好翻译（STATUSTEXT）

- 飞控下发的英文运行消息（如 `PreArm: Baro: not healthy`、`Battery Failsafe`）在消息面板、飞行页的解锁前检查横幅与语音播报中显示中文译文。语料按固件分两套：`src/MAVLink/statustext_zhHans.json` 对应 ArduPilot（216 条：148 条精确匹配 + 68 条正则模板），`src/MAVLink/statustext_px4.json` 对应 PX4（160 条：106 条精确匹配 + 54 条正则模板），运行时按当前载具是否为 PX4 选表。
- 仅当界面语言为中文时启用；未命中的消息原样透传，语料加载失败或正则非法时该表整体停用，任何异常自动降级——消息永不丢失。
- 仅翻译显示副本：日志、参数校验、校准流程匹配仍用英文原文，不影响任何功能逻辑。

### 5. 地图与坐标（中国大陆）

- **免 Key 高德地图**：内置 AMap 街道图与卫星图，无需注册、无需 Token，中国大陆可直连，最高到 18 级（19 级及以上返回占位图）。街道走 `webrd`、卫星走 `webst` 瓦片服务器，全部使用 HTTPS。图源注册在列表末尾（cacheId 43/44），不改动上游图源的编号。
- **天地图（TianDiTu）**：上游已有的图源，与 WGS-84 对齐、无偏移，需要免费 API Token（见下文「地图选择」）。
- **显示层坐标对齐**：高德瓦片使用 GCJ-02，而存储、任务、参数与日志仍使用 WGS-84。`GeoScene` / `GeoMapCamera` 按图源 `mapType` 选择显示基准，叠加物（含包围多边形/围栏/航迹）、任务与地图拾取在显示层转换到 GCJ-02，与高德底图对齐；`src/Utilities/Geo/Geodesy.{h,cc}` 保留 `wgs84ToGcj02` / `gcj02ToWgs84` 转换函数。3D 地形/DEM 与 OpenStreetMap 建筑仍按 WGS-84 查询，在高德底图下可能有数百米的数据位置偏移。
- **地区感知首屏**：首次启动且没有保存过地图位置时，按系统地区（内置 43 个国家/地区的对照表）显示对应地图，中国大陆为全国视野，不再停在大西洋 (0, 0)。
- **断网提示**：系统明确报告无网络连接时，地图顶部显示「当前无网络连接，仅可使用已缓存的地图瓦片」的非阻断提示；单个瓦片 404、无影像或缓存未命中不会误报。
- **首启语言选择**：首次启动的初始设置对话框中可直接选择界面语言，默认跟随系统；也可稍后在应用程序设置里修改。
- **版本检查**：关闭了上游的自动更新检查（它只会把用户引向英文官方安装包），更新入口指向本仓库的 Releases 页。

> **已知限制：高德的剩余坐标限制。** 高德瓦片使用 GCJ-02；叠加物、任务与地图拾取已在显示层对齐高德底图（`94f571997`），存储/任务/参数/日志仍为 WGS-84。剩余限制：3D 地形/DEM 与 OpenStreetMap 建筑仍按 WGS-84 查询，在高德底图下可能有数百米的数据位置偏移；高德瓦片最高到 18 级。地图设置页在选用 AMap 时会显示当前说明。需要精确测绘/作业时请使用 WGS-84 图源（如天地图、Bing）或本地测绘影像。

## 界面语言

首次启动时界面语言**跟随系统**；中文系统自动显示简体中文，其他语言可在首启的初始设置对话框或 **应用程序设置 → 通用 → 语言** 中切换。部分设置元数据的完整翻译需重启后生效。

## 中国大陆默认值（开箱即用，无需申请 API Key）

| 项目 | 上游默认 | 本版默认 | 说明 |
| --- | --- | --- | --- |
| 地图提供商 | Bing | **中国大陆默认高德 AMap** | 其他地区沿用 Bing；首次运行且无历史地图设置时生效 |
| 地图类型 | Hybrid | **Road（街道图）** | 中国大陆默认；卫星图可在设置中切换 |
| 界面语言 | 跟随系统 | 跟随系统（首启可选择） | 中文系统显示中文，不会把中文强加给其他语言用户 |
| 首次地图位置 | (0, 0) 大西洋 | **按系统地区** | 系统地区为中国大陆时显示中国全图，对照表内的其他地区显示对应国家 |

### 默认值怎么来的

- 界面语言始终**跟随系统**，用户可在首启的初始设置对话框或设置中手动覆盖；不会因本 fork 把默认语言固定为中文。
- 地图默认值仅在**用户从未保存过地图设置**时写入，且只看系统地区是否为中国大陆：已填天地图 Token 时默认 `TianDiTu Satellite`（其瓦片与 WGS-84 对齐），否则默认 `AMap Road`；其他地区保持上游 `Bing Hybrid`。用户手动改过之后不再自动覆盖。
- 首次地图位置仅在**没有保存过地图位置**时按系统地区设置；已有历史位置的用户保持原视野。

### 地图选择

- **高德 AMap（中国大陆默认）**：免费、无需 Token，大陆直连可用，开箱即用。在 **应用程序设置 → 地图 → 地图提供商** 中选 AMap，再在「类型」里切换街道图和卫星图。
- **天地图（TianDiTu）**：中国官方地图，与 WGS-84 对齐、无偏移，但需要免费 API Token。到 [天地图开放平台](https://lbs.tianditu.gov.cn) 申请免费 Key，填入 **应用程序设置 → 地图 → 令牌** 的 TianDiTu 栏，然后把地图提供商切换为 TianDiTu。
- **换图按钮**：地图提供商选 AMap 时，设置页会显示高德坐标系与剩余限制说明；已填 TianDiTu Token 时有「切换到天地图（无偏移）」按钮，一键换成天地图卫星图；未填时显示「填写天地图 key」按钮，点击后跳到同页的令牌栏。
- **Bing / Google / Mapbox / Esri / VWorld 等**：在地图提供商下拉框切换即可，这些海外图源在国内可能访问受限。

> 坐标说明：高德瓦片使用 GCJ-02（火星坐标），飞控上报与存储数据为 WGS-84。当前版本已在显示层按 `mapType` 选择基准，使叠加物、任务与地图拾取对齐高德底图；3D 地形/DEM 与 OSM 建筑仍按 WGS-84 查询，可能有数百米偏移；高德最高 18 级。精确作业请改用 WGS-84 图源或本地影像。`src/Utilities/Geo/Geodesy.{h,cc}` 保留 `wgs84ToGcj02` / `gcj02ToWgs84` 转换函数。

### 6. 参数中文说明、错误排查建议与进度数值

- **参数中文字典**：内置 Copter / Plane 常用参数中文字典（`src/FactSystem/paramstrings_zhHans.json`，当前 837 条：382 条 `machine` 机翻、493 条 `needs-review` 待复核），显示中文短/长描述与常用枚举/位掩码标签，参数名保持英文；未命中或非中文界面回退固件英文元数据。
- **机翻/待复核标注**：`machine: true` 的条目在中文长描述末尾追加「机翻初稿，待人工校对；仅供参考，请以固件官方文档为准」；非 `machine` 条目不添加。该标注统一简洁，原条目 `note` 不重复展示。
- **错误排查建议**：内置 110 条常见错误 / PreArm 中文排查建议（`src/Utilities/error-advice-zh.json`）；PreArm 告警条提供「查看排查建议」，消息弹窗可折叠展开排查步骤；仅中文界面启用，失败时 fail-open。
- **进度数值**：参数读取、固件刷写、日志下载与离线地图下载显示百分比或已读/总数。

## 升级与缓存注意事项

> 升级注意：`zh-v5.2.0.15` 起发布包按**正式版**（`QGC_STABLE_BUILD=ON`）构建，使用 `QGroundControl` 配置目录；此前的汉化包是 Daily 构建，使用独立的 `QGroundControl Daily` 目录。从旧版升级后若设置、航线或离线地图看似重置，旧数据仍保留在 Daily 配置目录中，并不会被自动迁移；可切回旧版导出，或在新版重新设置/下载。
>
> 缓存注意：瓦片缓存的 provider 编号已改为永久 cacheId。旧版中插入在 AMap 之后的其他图源，其历史离线缓存可能无法正确对应；如遇离线地图不显示或内容不符，请在 **应用程序设置 → 离线地图** 删除旧集合后重新下载。新下载的缓存使用永久编号，后续升级不会再因图源列表顺序变化而错位。

## 与上游同步

本 fork 以某一上游 master 快照为基线，且直接修改了上游文件，同步时以下位置最易冲突：

- `translations/qgc_source_zh_CN.ts`、`translations/qgc_json_zh_CN.ts`（上游 Crowdin 会定期重写）
- 做过 `qsTr()` / `tr()` 包裹改造的 `src` 源文件
- `src/Settings/FlightMapSettings.cc`（地区自适应默认地图源）
- `src/QmlControls/QGroundControlQmlGlobal.cc`（按地区的首屏地图位置）
- `src/GeoMap/GeoMapView.qml`、`src/FlyView/*.qml`（断网横幅及其布局）
- `src/AppSettings/MapProviderSettings.qml`（GCJ-02 警告与换图按钮）
- `src/API/QGCCorePlugin.{cc,h}`、`src/FirstRunPromptDialogs/InitialSetupPrompt.qml`（首启语言选择、关闭版本检查）
- `src/MapTiles/Providers/AMapProvider.*`、`src/MapTiles/QGCMapUrlEngine.cpp`、`src/MapTiles/QGCMapEngineManager.*`（AMap 图源，cacheId 43/44 为 fork 保留；离线网络状态）
- `src/MAVLink/StatusTextTranslator.*`、`src/MAVLink/statustext_*.json`、`src/Vehicle/Vehicle.cc`（固件消息显示层翻译）
- `tools/i18n/`（zh-CN 回归门禁与基线；上游大规模重构后可用 `gen_baseline.py` 重新基线）

发布前执行 `git fetch origin && git merge origin/master` 同步上游。ts 文件冲突时以最新上游目录结构为骨架，再按 context+source 合并本地译文。界面语言保持跟随系统；地图默认值仅在中国大陆首次运行且无历史设置时生效。

## 构建与发布

本仓库使用上游自带的 composite actions 构建（Qt 6.12）。发布由手动触发 `release-zh.yml` 完成：先推送 `zh-v*` 格式的 tag，再执行 `gh workflow run release-zh.yml -f tag=<tag>`，即可构建 Linux AppImage、Windows 安装包与 macOS universal DMG 并发布 Release。发布只走 `workflow_dispatch`，是为了让本仓库继续满足上游“所有 tag 触发的工作流必须共用同一 tag 过滤器、并先校验 Stable* 分支”的 CI 契约。由于手动触发时 `GITHUB_REF_TYPE=branch`，workflow 在 Linux、Windows、macOS 三个 job 的 configure 步骤都显式传入 `-DQGC_STABLE_BUILD=ON`，避免产物被编成 Daily（独立配置目录、开发版版本号）。

三个 job 在构建前都会跑 `tools/i18n/check_zhcn.py`（zh-CN 回归门禁：未翻译条目不得多于基线，STATUSTEXT 语料条数不得少于基线），回归则发布失败。Windows 产物不做代码签名，macOS 产物只做 ad-hoc 签名、不做公证，详见 README.md 的「安装须知」。

```bash
cmake -B build --preset Linux
cmake --build build
cmake --install build --config Release   # 生成 AppImage
```

## 许可

遵循上游双许可（Apache-2.0 / GPL-3.0，见 [LICENSE-APACHE](LICENSE-APACHE)、[LICENSE-GPL](LICENSE-GPL)），版权与功劳属于 QGroundControl 的原作者与贡献者。本仓库的翻译改动同样以相同许可发布。GCJ-02 区域判定所用 pnpoly 算法的版权声明见 [PRCoords-NOTICE.txt](src/Utilities/Geo/PRCoords-NOTICE.txt)。
