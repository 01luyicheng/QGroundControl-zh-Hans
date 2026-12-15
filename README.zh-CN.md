# QGroundControl 简体中文汉化版(zh-CN Localization)

本仓库是 [mavlink/qgroundcontrol](https://github.com/mavlink/qgroundcontrol) 的简体中文汉化版,**非官方**构建。在上游 master 基础上完成了一次系统性翻译审核与修复,构建产物由 GitHub Actions 自动发布到 [Releases](../../releases)。

## 相比上游的改动

### 1. 翻译修正(准确性)

- 修正 138 处错译(`qgc_source_zh_CN.ts` 130 条 + `qgc_json_zh_CN.ts` 8 条),典型问题包括:
  - 术语错误:「点式车辆」→「载具指向」、UTM「时区」→「投影带」、摇杆「水平」→「偏航」、直升机「集体稳定曲线」→「总距稳定曲线」
  - 机翻破碎:「内部错误:呼叫车辆_requestNextMission…」等
  - 占位符被篡改、「值: %1%」凭空多百分号、译文混入 `&apos;s`、零宽字符、繁体混入等
- 批量补翻 755 条高可见度条目(两轮:450 条工具栏/链路/电池/规划/校准/RTK/日志,305 条蓝牙/机架固件插件/云台/电调/安全组件等),未翻译条数从约 2386 条降至约 1644 条。

### 2. i18n 改造

- 为 25 处未包裹翻译函数的用户可见字符串补上 `qsTr()`(QML)/ `tr()` / `QCoreApplication::translate()`(C++),涉及 VehicleConfigView、BluetoothSettings、ParameterEditorController、MAVLinkProtocol、QGCMapEngineManager、FirmwareImage 等。
- 顺带修复「半句在 qsTr 外拼接」导致的语序硬伤(如 "… tiles)"、"… [Connected]" 片段),改为完整的 `%1` 模板。

### 3. 翻译全量覆盖(2026-11-22)

- ts 与源码全量对齐:从 src/(含 .js)重新提取全部 `tr/qsTr/translate` 条目,补入 `qgc_source_zh_CN.ts` 1517 条、`qgc_json_zh_CN.ts` 346 条(此前这些句子因不在 ts 中运行时直接英文回退)。
- 两个 ts 持续翻译收尾:固件刷写、PX4/ArduPilot 传感器校准、失控保护/安全设置页描述、日志事件目录、地图/视频/摇杆交互、电机识别、连接错误、MockLink 模拟器页面等用户可见文案已有中文。当前未完成条目仅为网络协议名(RTP/UDP H.264 等)、设置搜索关键词与空字符串;纯缩写、单位、参数名、文件 glob 与固件机架模式名按需要保留原文。
- 上游合并后补漏:同步 MapTiles/GeoMap 重构时,部分新出现的 `qsTr()`/`tr()` 字符串未进入本地目录,运行时会回退英文。已为这些条目补齐 context 与译文(日志查看、离线地图、传感器摘要、固件升级、摇杆设置、载具配置、PX4 调参、参数与 KML 文件对话框等)。
- 术语统一:vehicle=载具、failsafe=故障保护、arm=解锁、disarm=上锁、fence=围栏、RTL=返航,并修正基线遗留的繁体字与禁用词。

### 4. 飞控消息友好翻译(STATUSTEXT)

- 飞控下发的英文运行消息(如 `PreArm: Barometer not healthy`、`Battery failsafe!`)在消息面板、弹出横幅与语音播报中显示中文译文;语料 194 条覆盖 ArduPilot 常见告警(抓取自上游源码),仅当界面语言为中文时启用,未命中的消息原样透传,任何异常自动降级——消息永不丢失。
- 仅翻译显示副本:日志、参数校验、校准流程匹配仍用英文原文,不影响任何功能逻辑。

### 5. 地图与坐标(中国大陆)

- **免 Key 高德地图**:内置 AMap 街道图与卫星图,无需注册、无需 Token,中国大陆可直连。街道走 `webrd`、卫星走 `webst` 瓦片服务器,全部使用 HTTPS。
- **地区感知首屏**:首次启动且没有保存过地图位置时,按系统地区显示本国地图,不再停在大西洋 (0, 0)。
- **断网提示**:系统明确报告无网络连接时,地图顶部显示「仅可使用已缓存瓦片」的非阻断提示;单个瓦片 404、无影像或缓存未命中不会误报。
- **首启语言选择**:首次启动的「偏好设置」中可直接选择界面语言,默认跟随系统;也可稍后在 General Settings 修改。

> **已知限制:AMap 坐标偏移。** 高德瓦片使用 GCJ-02,而飞控与任务数据使用 WGS-84。上游改用自研 GeoMap 渲染器后,旧的 QtLocation 投影补偿已无法沿用;当前版本在 AMap 上叠加物与底图可能存在数百米偏移。需要精确测绘/作业时请使用 WGS-84 图源(如天地图、Bing),或等待后续在新渲染器中重新实现补偿。

## 使用方法

| 平台 | 产物 | 说明 |
| --- | --- | --- |
| Windows x64 | `QGroundControl-installer-AMD64.exe` | 直接安装(未签名,SmartScreen 提示时选择「仍要运行」) |
| Linux x64 | `QGroundControl-x86_64.AppImage` | `chmod +x` 后直接运行(glibc 2.38+) |
| macOS universal | `QGroundControl.dmg` | 支持 Apple Silicon 与 Intel Haswell(x86_64h)及更新;需 macOS 14.4+。未公证,首次打开若被拦截,在「系统设置 → 隐私与安全性」选择「仍要打开」 |

首次启动时界面语言**跟随系统**;中文系统自动显示简体中文,其他语言可在首启「偏好设置」或 **应用设置 → General → Language** 中切换。部分设置元数据的完整翻译需重启后生效。

每个安装包均附同名 `.sha256` 文件。Linux 下载 AppImage 与校验文件后,在下载目录执行:

```bash
sha256sum -c QGroundControl-x86_64.AppImage.sha256
```

Windows 可执行 `certutil -hashfile QGroundControl-installer-AMD64.exe SHA256`,再与 `.sha256` 文件中的哈希值比对。

macOS 可在下载目录执行:

```bash
shasum -a 256 -c QGroundControl.dmg.sha256
```

### 中国大陆默认值(开箱即用,无需申请 API Key)

| 项目 | 上游默认 | 本版默认 | 说明 |
| --- | --- | --- | --- |
| 地图提供商 | Bing | **中国大陆默认高德 AMap** | 其他地区沿用 Bing;首次运行且无历史地图设置时生效 |
| 地图类型 | Hybrid | **Road(街道图)** | 中国大陆默认;卫星图可在设置中切换 |
| 界面语言 | 跟随系统 | 跟随系统(首启可选择) | 中文系统显示中文,不会把中文强加给其他语言用户 |
| 首次地图位置 | (0, 0) 大西洋 | **按系统地区** | 中文系统显示中国全图,其他国家显示本国 |

#### 默认值怎么来的

- 界面语言始终**跟随系统**,用户可在首启向导或设置中手动覆盖;不会因本 fork 把默认语言固定为中文。
- 地图默认值仅在**用户从未保存过地图设置**时写入:系统地区为中国大陆时默认 `AMap Road`,其他地区保持上游 `Bing Hybrid`。用户手动改过之后不再自动覆盖。
- 首次地图位置仅在**没有保存过地图位置**时按系统地区设置;已有历史位置的用户保持原视野。

#### 地图选择

- **高德 AMap(中国大陆默认)**:免费、无需 Token,大陆直连可用,开箱即用。街道图和卫星图在 **General → Maps → Map Type** 切换。
- **天地图 (TianDiTu)**:中国官方地图,但需要免费 API Token。如需使用,去 [天地图开放平台](https://lbs.tianditu.gov.cn) 申请免费 Key,填入 **General → Maps → TianDiTu Token**,然后将 Map Provider 切换为 TianDiTu。
- **Bing / Google / Mapbox / Esri / VWorld 等**:在 **General → Maps → Map Provider** 下拉框切换即可,这些海外图源在国内可能访问受限。

> 坐标说明:高德瓦片使用 GCJ-02(火星坐标),飞控上报 WGS-84。**当前版本尚未在新 GeoMap 渲染器中重新接入偏移补偿**,因此 AMap 上可能出现数百米偏差;精确作业请改用 WGS-84 图源。`QGCGeo` 中仍保留 WGS-84↔GCJ-02 转换函数,供后续实现使用。

> 升级注意:v5.2.0.15 起发布包按**正式版**(`QGC_STABLE_BUILD=ON`)构建,使用 `QGroundControl` 配置目录;此前的汉化包是 Daily 构建,使用独立的 `QGroundControl Daily` 目录。从旧版升级后若设置、航线或离线地图看似重置,旧数据仍保留在 Daily 配置目录中,并不会被自动迁移;可切回旧版导出,或在新版重新设置/下载。

> 缓存注意:本次同步重构了瓦片缓存的 provider 编号(改为永久 cacheId)。旧版中插入在 AMap 之后的其他图源,其历史离线缓存可能无法正确对应;如遇离线地图不显示或内容不符,请在 **应用设置 → Offline Maps** 删除旧集合后重新下载。新下载的缓存使用永久编号,后续升级不会再因图源列表顺序变化而错位。

## 与上游同步

本 fork 以某一上游 master 快照为基线,且直接修改了上游文件,同步时以下位置最易冲突:

- `src/Settings/FlightMapSettings.cc`、`src/Settings/FlightMap.SettingsGroup.json`(地区自适应默认地图源)
- `translations/qgc_source_zh_CN.ts`、`qgc_json_zh_CN.ts`(上游 Crowdin 会定期重写)
- 做过 `qsTr()`/`tr()` 包裹改造的 `src` 源文件
- `src/MapTiles/Providers/AMapProvider.*`(AMap 图源;cacheId 43/44 为 fork 保留)
- `src/MAVLink/StatusTextTranslator.*` 与 `statustext_*.json`(固件消息显示层翻译)
- `tools/i18n/`(zh-CN 回归门禁与基线;上游大规模重构后可用 `gen_baseline.py` 重新基线)

发布前执行 `git fetch origin && git merge origin/master` 同步上游。ts 文件冲突时以最新上游目录结构为骨架,再按 context+source 合并本地译文。界面语言保持跟随系统;地图默认值仅在中国大陆首次运行且无历史设置时生效。

## 构建

本仓库使用上游自带的 composite actions 构建(Qt 6.12)。发布由手动触发 `release-zh.yml` 完成:先推送 `zh-v*` 格式的 tag,再执行 `gh workflow run release-zh.yml -f tag=<tag>`,即可构建 Linux AppImage、Windows 安装包与 macOS universal DMG 并发布 Release。发布只走 `workflow_dispatch`,是为了让本仓库继续满足上游“所有 tag 触发的工作流必须共用同一 tag 过滤器、并先校验 Stable* 分支”的 CI 契约。由于手动触发时 `GITHUB_REF_TYPE=branch`,workflow 在 Linux/Windows 的 configure 步骤显式传入 `-DQGC_STABLE_BUILD=ON`,避免产物被编成 Daily(独立配置目录、关闭更新检查)。

```bash
cmake -B build --preset Linux
cmake --build build
cmake --install build --config Release   # 生成 AppImage
```

## 许可

遵循上游双许可(Apache-2.0 / GPL-3.0,见 [LICENSE-APACHE](LICENSE-APACHE)、[LICENSE-GPL](LICENSE-GPL)),版权与功劳属于 QGroundControl 的原作者与贡献者。本仓库的翻译改动同样以相同许可发布。
