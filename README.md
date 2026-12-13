# RA4M2 智能房间

一套基于三块 RA4M2 开发板和离线语音模块的分布式智能环境控制系统。

系统按“感知—决策—执行”拆成三个节点，三块板通过串口点对点通信。最终版本使用 HOST 板载 **0.96 寸 OLED**，不依赖云平台。

## 功能概览

- 四种场景：自动、居家、夜间、离家
- 开门自动亮灯、基础通风；关门延时关灯
- 温度升高时风扇平滑加速，温度回落时逐步减速
- 小功率风扇的最低运行值、起转补偿和斜坡控制
- 离线语音控制：开灯、关灯、我好热、我好冷、开/关风扇、退下
- 语音唤醒全屏 `LISTENING...`，动作全屏反馈
- 门开超时、温度/湿度超限蜂鸣器报警
- 执行节点 3 秒无命令自动关闭输出
- 可选 PC 数据大屏，实时查看温度、湿度、风扇和门磁

## 目录结构

```text
ra4m2-smart-room/
├─ README.md
├─ docs/
│  ├─ project-overview.md
│  ├─ bom.md
│  ├─ wiring.md
│  ├─ user-guide.md
│  ├─ test-report.md
│  └─ pull-requests/
├─ firmware/
│  ├─ host/host-v1.0-final.srec
│  ├─ env/env-v1.2.srec
│  └─ act/act-v1.2.srec
├─ src/
│  ├─ host/
│  ├─ env/
│  ├─ act/
│  └─ README.md
├─ hardware/
│  ├─ bom.csv
│  ├─ wiring/
│  └─ photos/
└─ tools/
   └─ dashboard/
```

## 硬件组成

| 部分 | 型号/说明 |
|---|---|
| 主控 | RA4M2_MINI-V1.2 ×3 |
| 显示 | 板载 0.96 寸 SSD1306，128×64，I2C |
| 温湿度 | AHT20，I2C |
| 光照 | GL5528 光敏电阻 + 10k 分压 |
| 门磁 | MC-38 有线门磁 |
| 风扇 | 5V 4010 两线风扇 |
| 风扇/灯驱动 | D4184 MOS 模块（风扇低电平触发） |
| 灯 | 5V COB 1W |
| 语音 | SU-03T 离线语音模块 + 8Ω 1W 喇叭 |
| 供电 | 5V/2A 或 5V/3A |

完整 BOM 见 `docs/bom.md` 和 `hardware/bom.csv`。

## 快速开始

1. 按 `docs/wiring.md` 接线；
2. 烧录：
   - HOST：`firmware/host/host-v1.0-final.srec`
   - ENV：`firmware/env/env-v1.2.srec`
   - ACT：`firmware/act/act-v1.2.srec`
3. BOOT 跳线回到 RUN，按 RESET；
4. HOST 调试串口应输出 `ROLE=0` 和 `ALL PASS`；
5. 按 `docs/user-guide.md` 配置语音模块和 PC 大屏。

## 分支与版本

```text
main                         基础版本
feature/env-sensing          环境感知
feature/actuator-control     执行器控制
feature/ui-dashboard         屏幕与界面
feature/voice-assistant      语音与最终功能
release/v0-1-base            基础快照
release/v0-2-env-sensing     环境节点快照
release/v0-3-actuator        执行节点快照
release/v0-4-ui              界面快照
release/v1-0-final           最终版本
```

各阶段说明保存在 `docs/pull-requests/`。

## 说明

- 最终版本使用板载 0.96 寸屏；1.3 寸 SH1106 方案不再使用；
- 语音模块的命令词和回复语保存在模块内部，不在 HOST 固件里；
- RTC 没有电池备份，冷启动后需要重新设置时间；
- 本项目不依赖 Wi-Fi、手机 App 或云端服务。
