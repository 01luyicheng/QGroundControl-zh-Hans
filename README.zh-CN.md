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
- 两个 ts 全文件翻译收尾:除白名单(纯缩写/单位/参数名/文件 glob/固件机架模式名等 293 条)与 30 条 MockLink 测试专用条目外,全部界面文案为中文——包括固件刷写、PX4/ArduPilot 传感器校准、失控保护/安全设置页描述、日志事件目录、地图/视频/摇杆交互等此前整页英文的区域。
- 术语统一:vehicle=载具、failsafe=故障保护、arm=解锁、disarm=上锁、fence=围栏、RTL=返航,并修正基线遗留的繁体字与禁用词。

### 4. 飞控消息友好翻译(STATUSTEXT)

- 飞控下发的英文运行消息(如 `PreArm: Barometer not healthy`、`Battery failsafe!`)在消息面板、弹出横幅与语音播报中显示中文译文;语料 194 条覆盖 ArduPilot 常见告警(抓取自上游源码),仅当界面语言为中文时启用,未命中的消息原样透传,任何异常自动降级——消息永不丢失。
- 仅翻译显示副本:日志、参数校验、校准流程匹配仍用英文原文,不影响任何功能逻辑。

### 5. 地图与坐标(中国大陆)

- **免 Key 高德地图**:内置 AMap 街道图与卫星图,无需注册、无需 Token,中国大陆可直连。街道走 `webrd`、卫星走 `webst` 瓦片服务器,全部使用 HTTPS。
- **GCJ-02 投影补偿**:高德瓦片是 GCJ-02(火星坐标),飞控上报 WGS-84。选中 AMap 时自动切换投影——飞行器、航点、围栏按 GCJ-02 绘制,地图点击反算回 WGS-84 再发给飞控;切回 Bing 等其他图源自动恢复 WGS-84。中国境外坐标不偏移。
- **地区感知首屏**:首次启动且没有保存过地图位置时,按系统地区显示本国地图(中文系统显示中国全图),不再停在大西洋 (0, 0)。

## 使用方法

| 平台 | 产物 | 说明 |
| --- | --- | --- |
| Windows x64 | `QGroundControl-installer-AMD64.exe` | 直接安装(未签名,SmartScreen 提示时选择「仍要运行」) |
| Linux x64 | `QGroundControl-x86_64.AppImage` | `chmod +x` 后直接运行(glibc 2.38+) |

首次启动界面默认为**简体中文**;如需其他语言,在 **应用设置 → General → Language** 切换(切换后需重启)。

### 中国大陆默认值(开箱即用,无需申请 API Key)

| 项目 | 上游默认 | 本版默认 | 说明 |
| --- | --- | --- | --- |
| 地图提供商 | Bing | **中国大陆默认高德 AMap** | 其他地区沿用 Bing;首次运行且无历史地图设置时生效 |
| 地图类型 | Hybrid | **Road(街道图)** | 中国大陆默认;卫星图可在设置中切换 |
| 界面语言 | 跟随系统 | **简体中文** | 首次启动默认中文,可在设置中切换 |
| 首次地图位置 | (0, 0) 大西洋 | **按系统地区** | 中文系统显示中国全图,其他国家显示本国 |

#### 默认值怎么来的

- 界面语言在**全新安装**时默认简体中文;用户手动改过语言后不再覆盖。这是面向中文用户的汉化版,英文系统的用户也可在设置中切回英文。
- 地图默认值仅在**用户从未保存过地图设置**时写入:系统地区为中国大陆时默认 `AMap Road`,其他地区保持上游 `Bing Hybrid`。用户手动改过之后不再自动覆盖。
- 首次地图位置仅在**没有保存过地图位置**时按系统地区设置;已有历史位置的用户保持原视野。

#### 地图选择

- **高德 AMap(中国大陆默认)**:免费、无需 Token,大陆直连可用,开箱即用。街道图和卫星图在 **General → Maps → Map Type** 切换。
- **天地图 (TianDiTu)**:中国官方地图,但需要免费 API Token。如需使用,去 [天地图开放平台](https://lbs.tianditu.gov.cn) 申请免费 Key,填入 **General → Maps → TianDiTu Token**,然后将 Map Provider 切换为 TianDiTu。
- **Bing / Google / Mapbox / Esri / VWorld 等**:在 **General → Maps → Map Provider** 下拉框切换即可,这些海外图源在国内可能访问受限。

> 坐标说明:高德瓦片使用 GCJ-02(火星坐标),飞控上报 WGS-84。本版在选中 AMap 底图时自动启用 GCJ-02 投影补偿——飞行器、航点、围栏等叠加物按 GCJ-02 绘制,地图点击反算回 WGS-84 再发给飞控;切换回 Bing 等其他地图源时自动恢复 WGS-84 投影。中国境外坐标不做偏移。

## 与上游同步

本 fork 以某一上游 master 快照为基线,且直接修改了上游文件,同步时以下位置最易冲突:

- `src/Settings/FlightMapSettings.cc`、`src/Settings/FlightMap.SettingsGroup.json`(地区自适应默认地图源)
- `translations/qgc_source_zh_CN.ts`、`qgc_json_zh_CN.ts`(上游 Crowdin 会定期重写)
- 做过 `qsTr()`/`tr()` 包裹改造的 `src` 源文件
- `src/QtLocationPlugin/` 下的 AMap 图源与 GCJ-02 投影补偿

发布前执行 `git fetch origin && git rebase origin/master` 同步上游。ts 文件冲突时保留本地译文、再合并上游新增条目(可借助 `lupdate`)。界面语言在全新安装时默认 `QLocale::Chinese`;地图默认值仅在中国大陆首次运行且无历史设置时生效。

## 构建

本仓库使用上游自带的 composite actions 构建(Qt 6.12)。推 `zh-v*` 格式的 tag 会触发 `release-zh.yml` 自动构建 Linux AppImage 与 Windows 安装包并发布 Release。

```bash
cmake -B build --preset Linux
cmake --build build
cmake --install build --config Release   # 生成 AppImage
```

## 许可

遵循上游双许可(Apache-2.0 / GPL-3.0,见 [LICENSE-APACHE](LICENSE-APACHE)、[LICENSE-GPL](LICENSE-GPL)),版权与功劳属于 QGroundControl 的原作者与贡献者。本仓库的翻译改动同样以相同许可发布。
