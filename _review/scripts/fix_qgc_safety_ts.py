#!/usr/bin/env python3
# 用于 qgroundcontrol：按 (context, source) 精确匹配，文本级补译安全/电池/校准类中文。
# 只替换目标 <translation> 的内文，文件其余字节保持不变（保持 ts 的 location/顺序/缩进）。
# 运行：python3 -I fix_qgc_safety_ts.py   （在 qgroundcontrol 仓库根目录运行）
import re

TS_FILES = [
    "translations/qgc_source_zh_CN.ts",
    "translations/qgc_json_zh_CN.ts",
]

# (context, source_prefix, translation)
REPLACEMENTS = [
    # ---------------- APMEsc / ESC calibration ----------------
    ("APMESCComponent", "WARNING: Remove props prior to calibration!",
     "警告：校准前请取下螺旋桨！"),
    ("APMESCComponent", "- Disconnect USB and battery so flight controller powers down",
     "- 断开 USB 和电池，使飞控断电"),
    ("APMESCComponent", "- Connect the battery",
     "- 接上电池"),
    ("APMESCComponent", "- The arming tone will be played",
     "- 将播放解锁音调（如果飞行器连有蜂鸣器）"),
    ("APMESCComponent", "- And finally a single long beep",
     "- 最后会发出一声长鸣，表示端点已设置，电调已校准"),
    ("APMESCComponent", "ESC Calibration failed.",
     "电调校准失败。"),
    ("APMESCComponent", "Calibration complete. You can disconnect your battery now if you like.",
     "校准完成。现在可以断开电池。"),
    ("APMESCComponent", "Starting ESC calibration...",
     "正在进行电调校准…"),
    ("APMESCComponent", "Connect the battery now and calibration will begin.",
     "现在接上电池，校准将开始。"),
    ("APMESCComponent", "Calibration",
     "校准"),
    ("APMESCComponent", "Calibrate",
     "校准"),
    # ---------------- ESC calibration dialog ----------------
    ("ESCCalibrationDialog", "ESC Calibration failed.",
     "电调校准失败。"),
    ("ESCCalibrationDialog", "Calibration complete. You can disconnect your battery now if you like.",
     "校准完成。现在可以断开电池。"),
    ("ESCCalibrationDialog", "Starting ESC calibration...",
     "正在进行电调校准…"),
    ("ESCCalibrationDialog", "Connect the battery now and calibration will begin.",
     "现在接上电池，校准将开始。"),
    ("ESCCalibrationDialog", "Performing calibration. This will take a few seconds..",
     "正在进行校准。这需要几秒钟.."),
    # ---------------- Force arm / arming checks ----------------
    ("GuidedActionsController", "WARNING: This will force arming",
     "警告：这将强制解锁飞行器，绕过任何安全检查。"),
    ("MainStatusIndicator", "Force arming bypasses pre-arm checks. Use with caution.",
     "强制解锁将绕过预解锁检查。请谨慎使用。"),
    ("APMFlightSafetyComponentSub", "Warning: Turning off arming checks can lead to loss of Vehicle control.",
     "警告：关闭解锁检查可能导致失去对飞行器的控制。"),
    # ---------------- RC / motor calibration safety ----------------
    ("RemoteControlCalibration", "Please ensure all motor power is disconnected AND all props are removed from the vehicle.",
     "请确保所有电机电源已断开，并且已从飞行器上取下所有螺旋桨。"),
    ("RemoteControlCalibrationController", "* Lower the Throttle stick all the way down",
     "* 将油门杆完全推到最低，如图所示 * 请确保所有电机电源已断开，并且取下螺旋桨"),
    # ---------------- Battery / voltage dialogs ----------------
    ("APMCalcAmpsPerVoltDialog", "Vehicle current telemetry is not available. Connect to a vehicle with",
     "无法获取飞行器电流遥测。请连接带电池的飞行器以启用自动计算。"),
    ("APMCalcVoltageDividerDialog", "Measure battery voltage using an external voltmeter and enter the value below.",
     "使用外部电压表测量电池电压，并输入下方数值。点击计算以设置新的"),
    ("CalcVoltageDividerDialog", "Measure battery voltage using an external voltmeter and enter the value below.",
     "使用外部电压表测量电池电压，并输入下方数值。点击计算以设置新的"),
    # ---------------- Sensor calibration ----------------
    ("APMSensorsComponent", "Complete or cancel the current calibration first",
     "先完成或取消当前校准"),
    ("APMSensorsComponentController", "Failed to start compass calibration",
     "启动罗盘校准失败"),
    ("SensorsSetup", "Complete or cancel the current calibration first",
     "先完成或取消当前校准"),
    ("SensorsSetup", "For Compass calibration you will need to rotate your vehicle through a number of positions.",
     "罗盘校准：您需要将飞行器旋转至多个位置。"),
    ("SensorsSetup", "For Gyroscope calibration you will need to place your vehicle on a surface and leave it still.",
     "陀螺仪校准：将飞行器置于表面并保持静止。"),
    # ---------------- Arming / safety summary ----------------
    ("APMFailsafesComponent", "Configure Return to Launch, geofence, and arming checks.",
     "配置返航、地理围栏和解锁检查。"),
    ("APMFlightSafetyComponent", "Configure Return to Launch, geofence, and arming checks.",
     "配置返航、地理围栏和解锁检查。"),
    ("APMSafetyComponent", "Configure Return to Launch, geofence, and arming checks.",
     "配置返航、地理围栏和解锁检查。"),
    # ---------------- Signing / arming state ----------------
    ("SigningKeyManager", "Disable Signing While Armed?",
     "在解锁状态下禁用签名？"),
    ("SigningKeyManager", "Vehicle is armed. ArduPilot will refuse to disable signing while armed",
     "飞行器已解锁。ArduPilot 将拒绝在解锁时禁用签名，且 PX4 不接受禁用签名包。"),
    # ---------------- General guards ----------------
    ("VehicleConfigView", "This operation cannot be performed while the vehicle is armed.",
     "飞行器解锁时无法执行此操作。"),
    ("VehicleSummary", "WARNING: Configuration tasks remain before this vehicle is ready to fly.",
     "警告：飞行器准备就绪前仍有配置任务未完成。请打开红色标记的组件进行设置。"),
    ("Vehicle", "battery %1 level low",
     "电池 %1 电量偏低"),
    ("Vehicle", "battery %1 level is critical",
     "电池 %1 电量危急"),
    ("Vehicle", "battery %1 level emergency",
     "电池 %1 紧急电量不足"),
    ("Vehicle", "battery %1 failed",
     "电池 %1 故障"),
    ("Vehicle", "battery %1 unhealthy",
     "电池 %1 状态不健康"),
]

CTX_RE = re.compile(r'(<context>)(.*?)(</context>)', re.S)
NAME_RE = re.compile(r'<name>(.*?)</name>', re.S)
MSG_RE = re.compile(r'(<message>)(.*?)(</message>)', re.S)
SRC_RE = re.compile(r'<source>(.*?)</source>', re.S)
TR_RE = re.compile(r'(<translation[^>]*>)(.*?)(</translation>)', re.S)


def clean(s):
    return re.sub(r'\s+', ' ', s or '').strip()


def process_file(path):
    text = open(path, encoding='utf-8').read()
    applied = {}

    def repl_msg(mm, cname):
        msg = mm.group(0)
        sm = SRC_RE.search(msg)
        if not sm:
            return msg
        src = clean(sm.group(1))
        for (cctx, prefix, newt) in REPLACEMENTS:
            if cname == cctx and src.startswith(prefix):
                tm = TR_RE.search(msg)
                if tm:
                    cur = clean(tm.group(2))
                    if cur == '' or cur == src:
                        applied[(cctx, prefix)] = applied.get((cctx, prefix), 0) + 1
                        return msg[:tm.start(2)] + newt + msg[tm.end(2):]
                return msg
        return msg

    out = []
    last = 0
    for m in CTX_RE.finditer(text):
        out.append(text[last:m.start()])
        block = m.group(0)
        nm = NAME_RE.search(block)
        cname = clean(nm.group(1)) if nm else ''
        inner = m.group(2)
        new_inner = MSG_RE.sub(lambda mm: repl_msg(mm, cname), inner)
        out.append(m.group(1) + new_inner + m.group(3))
        last = m.end()
    out.append(text[last:])
    newtext = ''.join(out)

    if newtext != text:
        open(path, 'w', encoding='utf-8', newline='').write(newtext)

    return applied


def main():
    total = 0
    for ts in TS_FILES:
        applied = process_file(ts)
        print(f"== {ts} ==")
        miss = 0
        for (cctx, prefix, newt) in REPLACEMENTS:
            n = applied.get((cctx, prefix), 0)
            if n == 0:
                miss += 1
                print(f"  MISS  [{cctx}] {prefix[:60]}")
            else:
                total += n
        print(f"  已补译: {sum(applied.values())} 条，未命中规则: {miss}")
    print(f"总计已补译: {total} 条")


if __name__ == '__main__':
    main()
