#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RA4M2 智能房间 · PC 数据大屏
读取 HOST 调试串口输出的 CSV，实时画温度/湿度、风扇、门磁。

HOST CSV 字段（14 列）：
time, scene, door, temp, hum, lux, alarm, fan, light,
act_fan, act_light, a_frames, b_frames, door_alarm
"""

import argparse
import csv
import os
import sys
import time
from collections import deque
from datetime import datetime

import serial
import serial.tools.list_ports
import matplotlib
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from matplotlib import font_manager

# Windows 中文字体
for name in ("Microsoft YaHei", "SimHei", "Arial Unicode MS"):
    try:
        font_manager.findfont(name, fallback_to_default=False)
        plt.rcParams["font.sans-serif"] = [name]
        break
    except Exception:
        pass
plt.rcParams["axes.unicode_minus"] = False

MAX_POINTS = 600          # 约 10 分钟（1 行/秒）
WINDOW_SEC = 180          # 横轴显示最近 180 秒


def find_ch340():
    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        desc = (p.description or "") + " " + (p.hwid or "")
        if "CH340" in desc.upper() or "USB-SERIAL" in desc.upper():
            return p.device
    return ports[0].device if ports else None


def parse_line(line):
    """返回 dict 或 None。只接受 14 列且前几列是数字的 CSV。"""
    line = line.strip()
    if not line or line.startswith("[") or line.startswith("ROLE="):
        return None
    parts = next(csv.reader([line]))
    if len(parts) < 14:
        return None
    try:
        t = float(parts[0])
        door = int(float(parts[2]))
        temp = float(parts[3])
        hum = float(parts[4])
        lux = float(parts[5])
        fan = float(parts[7])
        act_fan = float(parts[9])
        a_frames = float(parts[11])
        b_frames = float(parts[12])
        door_alarm = int(float(parts[13]))
    except (ValueError, IndexError):
        return None

    return {
        "t": t,
        "scene": parts[1],
        "door": door,
        "temp": temp,
        "hum": hum,
        "lux": lux,
        "alarm": parts[6],
        "fan": fan,
        "light": parts[8],
        "act_fan": act_fan,
        "act_light": parts[10],
        "a_frames": a_frames,
        "b_frames": b_frames,
        "door_alarm": door_alarm,
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", default=None, help="COM6 / COM7 ...")
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("--log", default="logs", help="日志目录")
    args = ap.parse_args()

    port = args.port or find_ch340()
    if not port:
        print("没有找到串口。请用 -p COM6 指定 HOST 的 CH340 串口。")
        return 1

    print(f"打开 {port} @ {args.baud} ...")
    ser = serial.Serial(port, args.baud, timeout=0.2)

    os.makedirs(args.log, exist_ok=True)
    log_path = os.path.join(
        args.log, f"smart_room_{datetime.now():%Y%m%d_%H%M%S}.csv"
    )
    log_f = open(log_path, "w", encoding="utf-8", newline="")
    log_f.write(
        "time,scene,door,temp,hum,lux,alarm,fan,light,act_fan,act_light,a_frames,b_frames,door_alarm\n"
    )

    xs, temps, hums, fans, acts, doors = (deque(maxlen=MAX_POINTS) for _ in range(6))
    last = {"temp": 0.0, "hum": 0.0, "fan": 0.0, "act": 0.0, "door": 0, "scene": "-"}

    fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(10, 7), sharex=True)
    fig.canvas.manager.set_window_title("RA4M2 智能房间 · 数据大屏")

    (ln_t,) = ax1.plot([], [], "r-", label="温度 °C")
    (ln_h,) = ax1.plot([], [], "b-", label="湿度 %")
    ax1.set_ylabel("温度 / 湿度")
    ax1.set_ylim(0, 100)
    ax1.legend(loc="upper left")
    ax1.grid(True, alpha=0.3)

    (ln_f,) = ax2.plot([], [], "g-", label="风扇指令 %")
    (ln_a,) = ax2.plot([], [], "orange", label="ACT 实际 %")
    ax2.set_ylabel("风扇 %")
    ax2.set_ylim(-2, 102)
    ax2.legend(loc="upper left")
    ax2.grid(True, alpha=0.3)

    (ln_d,) = ax3.plot([], [], "purple", label="门磁 0=关 1=开")
    ax3.set_ylabel("门磁")
    ax3.set_ylim(-0.2, 1.2)
    ax3.set_xlabel("HOST 上电时间（秒）")
    ax3.legend(loc="upper left")
    ax3.grid(True, alpha=0.3)

    status = fig.text(0.02, 0.97, "等待数据...", fontsize=11, va="top")

    def update(_frame):
        while ser.in_waiting:
            raw = ser.readline()
            if not raw:
                break
            try:
                line = raw.decode("utf-8", errors="ignore")
            except Exception:
                continue
            d = parse_line(line)
            if d is None:
                continue

            xs.append(d["t"])
            temps.append(d["temp"])
            hums.append(d["hum"])
            fans.append(d["fan"])
            acts.append(d["act_fan"])
            doors.append(d["door"])
            last.update(temp=d["temp"], hum=d["hum"], fan=d["fan"],
                        act=d["act_fan"], door=d["door"], scene=d["scene"])
            log_f.write(line.strip() + "\n")
            log_f.flush()

        if not xs:
            return (ln_t, ln_h, ln_f, ln_a, ln_d, status)

        ln_t.set_data(xs, temps)
        ln_h.set_data(xs, hums)
        ln_f.set_data(xs, fans)
        ln_a.set_data(xs, acts)
        ln_d.set_data(xs, doors)

        xmax = max(xs[-1], WINDOW_SEC)
        ax3.set_xlim(max(0, xmax - WINDOW_SEC), xmax)
        ax1.relim()
        ax1.autoscale_view(scalex=False, scaley=True)

        status.set_text(
            f"场景 {last['scene']}   温度 {last['temp']:.1f}°C   湿度 {last['hum']:.1f}%   "
            f"风扇 {last['fan']:.0f}% / 实际 {last['act']:.0f}%   门 {'开' if last['door'] else '关'}"
        )
        return (ln_t, ln_h, ln_f, ln_a, ln_d, status)

    ani = animation.FuncAnimation(fig, update, interval=500, blit=False, cache_frame_data=False)

    try:
        plt.tight_layout()
        plt.show()
    except KeyboardInterrupt:
        pass
    finally:
        try:
            ani.event_source.stop()
        except Exception:
            pass
        ser.close()
        log_f.close()
        print(f"日志已保存：{log_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
