# RA4M2 智能房间 · PC 数据大屏

读取 **HOST 调试串口** 的 CSV，实时画：

- 温度 / 湿度；
- 风扇指令 / ACT 实际；
- 门磁开合；
- 同步保存 CSV 日志。

**不改任何固件**，只读 HOST 的调试串口。

## 1. 前置条件

- HOST 已经烧录当前版本；
- HOST 的 **CH340 USB 口**接电脑；
- 安装 **Python 3**（安装时勾选 Add Python to PATH）；
- Windows 10/11。

## 2. 运行

双击：

```text
PC数据大屏\启动大屏.bat
```

- 第一次会自动 `pip install pyserial matplotlib`；
- 提示 `Port (Enter = COM6):`，直接回车用 COM6，或输入 7/8；
- 弹出实时曲线窗口。

也可以命令行：

```powershell
cd PC数据大屏
pip install -r requirements.txt
python dashboard.py -p COM6
```

## 3. HOST CSV 格式

HOST 每秒输出一行：

```text
time,scene,door,temp,hum,lux,alarm,fan,light,act_fan,act_light,a_frames,b_frames,door_alarm
```

示例：

```text
19,AUTO,1,0.00,0.00,0, ,35,ON,35,ON,524,281,1
```

- `door`：0 关 / 1 开；
- `temp`、`hum`：温度、湿度；
- `fan`：HOST 下发风扇 %；
- `act_fan`：ACT 实际回报 %；
- `a_frames` / `b_frames`：A/B 链路帧数。

脚本会自动忽略 `[HOST]`、`ROLE=`、`[TEST]` 等日志行。

## 4. 日志

每次运行会在 `PC数据大屏/logs/` 下生成：

```text
smart_room_20261116_001500.csv
```

可以直接用 Excel 打开，做答辩图表。

## 5. 注意

- 运行前**关闭 SSCOM/串口助手**，否则 COM6 被占用；
- 只接 **HOST 的 CH340 调试口**，不是 ENV/ACT；
- 如果曲线不动：
  1. 看 HOST 串口是否有 CSV；
  2. 看 COM 号是否选对；
  3. 看是否被其他软件占用；
- 这个工具只读，不会向 HOST 发命令，不影响控制。

## 6. 想升级成网页版

当前是桌面窗口，最简单。  
以后可以换 **Streamlit** 做浏览器大屏，或用 **ESP32 + MQTT** 做手机端；先把桌面版跑通。
