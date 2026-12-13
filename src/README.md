# 源码说明（最终版）

> 位置：`src/`  
> 适用固件：HOST v1.8、ENV v1.2、ACT v1.2  
> 目标：说明每个文件“做什么、怎么实现、为什么这么写”，而不是只列文件名。

---

## 1. 先看整体

### 1.1 三块板共用一个代码框架

`hal_entry.c` 顶部用编译宏选择角色：

```c
#define BOARD_ROLE  ROLE_HOST   // 0=HOST, 1=ENV, 2=ACT
```

`hal_entry()` 只做四件事：

```c
board_init();       // 时钟、调试串口、蜂鸣器、SysTick
hw_init();          // 按角色配置引脚、ADC/PWM
selftest_run();     // 协议 + 控制逻辑自检
host_run() / env_run() / act_run();  // 各自主循环
```

所以三块板**不是三套完全不同的代码**，而是同一套框架按角色裁剪。

### 1.2 最终源码目录

```text
src/
├─ HOST/   ← HOST v1.8：UI + 语音 + 决策
├─ ENV/    ← ENV v1.2：AHT20 + 光敏 + 门磁
├─ ACT/    ← ACT v1.2：风扇 + 灯 + RTC
└─ README.md
```

三份源码的公共文件基本相同，差异集中在：

- `hal_entry.c`：角色主循环；
- `app_config.h`：角色/常量；
- `ui.c`：只有 HOST 有完整四页 UI；
- `voice.c`：只有 HOST 有语音；
- `rtc.c`：只有 ACT 有 RTC；
- `node_ui.c`：ENV/ACT 的本地 OLED 页面。

---

## 2. 启动流程

### 2.1 `board_init()`

文件：`board.c`

做四件事：

1. 应用 FSP 生成的引脚配置；
2. 启动 **SysTick 1ms**：

```c
SysTick_Config(SystemCoreClock / 1000u);
```

3. 配置调试串口 **UART9 / P109 / P110 / 115200**；
4. 蜂鸣器先输出高电平（模块低电平触发，先不响）。

`board_millis()` 返回 1ms 计数，所有超时、动画、控制周期都用它。

### 2.2 `hw_init()`

文件：`hw.c`

按 `BOARD_ROLE` 配置：

| 角色 | 配置 |
|---|---|
| HOST | 按键 P000 上拉、LED P111、A/B 链路串口 |
| ENV | AHT20 软件 I2C、ADC AN012/AN013、门磁 P014、LED |
| ACT | 灯 P409 输出、风扇 P111 交给 GPT3、B 链路 |

ENV 的 ADC 初始化必须按 FSP 顺序：

```c
R_ADC_Open();
R_ADC_ScanCfg();     // 只 Open 不会应用通道掩码
R_ADC_ScanStart();
```

少 `ScanCfg` 会导致 ADC 读不到正确通道，这是之前 LDR 一直 `LUX---` 的根因。

### 2.3 `selftest_run()`

文件：`selftest.c`

不接硬件也能跑，测试：

- CRC8 / 组帧 / 解析器；
- 门开灯亮、风扇基础值；
- 高温目标 100%；
- 风扇缓变；
- 关门 5 秒延时关灯；
- AWAY 全关；
- NIGHT 限幅；
- 常温常湿不报警。

串口打印：

```text
[TEST] protocol .... PASS
[TEST] control  .... PASS
[TEST] ALL PASS
```

它的作用是：**先证明算法本身没坏，再怀疑接线**。

---

## 3. 公共基础层

### 3.1 `board.c / board.h`

| 功能 | 实现 |
|---|---|
| 1ms 节拍 | SysTick 中断累加 `s_ms` |
| 调试打印 | UART9 阻塞发送，带 1s 超时保护 |
| LED | P111 每 500ms 翻转 |
| 按键 | P000，20ms 消抖；按下 ≥1.2s 报长按，松手报短按 |
| 蜂鸣器 | 低电平触发；`chirp` 两声，`alarm` 150ms 响/850ms 停循环 |

按键的关键设计：

- **松手才报短按**，避免“按下瞬间翻页”；
- **长按只报一次**，松手不再补短按；
- 长短按不会互相打架。

### 3.2 `comm.c / comm.h`

每条链路一个 `link_t`：

```c
typedef struct {
    uint8_t id;
    uart_ctrl_t *ctrl;
    const uart_cfg_t *cfg;
    volatile uint16_t head, tail;
    uint8_t buf[128];
    proto_parser_t parser;
    volatile bool tx_busy;
    volatile uint32_t rx_frames, tx_frames, rx_overflow, last_rx_ms;
} link_t;
```

实现要点：

1. **中断只做入队**：UART RX 中断把字节塞进 128 字节环形缓冲；
2. **解析在主循环**：`comm_poll()` 从环形缓冲取字节，喂给协议状态机；
3. **每路独立 parser**：A/B 两个 `proto_parser_t`，避免两路字节交织把帧拼坏；
4. **满缓冲丢新字节**，不覆盖旧数据；
5. 发送时等 `tx_busy` 清零，最长约 200ms，避免死等；
6. 发送成功才累加 `tx_frames`。

### 3.3 `protocol.c / protocol.h`

帧格式：

```text
AA 55 SRC DST TYPE LEN PAYLOAD CRC8
```

- 多字节小端；
- `LEN` 0~16；
- CRC8：多项式 `0x07`，初值 `0x00`，覆盖 `SRC/DST/TYPE/LEN/PAYLOAD`；
- 最大帧 23 字节。

消息类型：

| TYPE | 方向 | 作用 |
|---|---|---|
| `0x01 MSG_BOOT` | 节点→HOST | 上电自报角色/版本 |
| `0x02 MSG_HEARTBEAT` | 双向 | 心跳 |
| `0x10 MSG_ENV_DATA` | ENV→HOST | 9 字节环境数据 |
| `0x11 MSG_DOOR_EVT` | ENV→HOST | 门状态变化 |
| `0x20 MSG_ACT_CMD` | HOST→ACT | 风扇%/灯 |
| `0x21 MSG_ACT_STATE` | ACT→HOST | 实际风扇/灯/失效标志 |

`MSG_ENV_DATA` 的 9 字节：

```text
[0..1] int16 控制温度 ×100
[2..3] int16 湿度 ×100
[4..5] uint16 光照 0~100
[6..7] int16 AHT20 温度 ×100
[8]    flags：门开/AHT正常/NTC正常/光照正常
```

最终 ENV 已去掉 NTC，但协议字段保留，`NTC_OK` 不置位，HOST 不把 NTC 当有效温度。

解析器是 8 状态机：

```text
H1 → H2 → SRC → DST → TYPE → LEN → DATA → CRC
```

细节：

- `AA AA` 时保留第二个 `AA` 作为新帧头；
- `LEN > 16` 直接丢帧；
- CRC 错累加 `crc_errors`，不把半帧交给上层；
- 只有 CRC 正确才返回完整 `proto_msg_t`。

### 3.4 `hw.c / hw.h`

负责“把引脚变成外设”：

- 软件 I2C 的 OLED 引脚先输出高；
- 链路串口引脚设为 SCI 复用；
- HOST 按键上拉、LED 输出；
- ENV ADC 引脚设为 `ANALOG`，否则读到数字电平；
- ACT 风扇 P111 设为 GPT，灯 P409 普通输出。

执行器：

```c
hw_fan_set(percent);
hw_light_set(on);
```

**风扇是低电平有效**：

```c
duty = period / 100 * (100 - percent);
```

0% 输出高（关），100% 输出低（全开）。

**灯是高电平有效**，不反相。

PWM 频率 500Hz，原因：小风扇内部有驱动板，频率太高会被输入电容滤掉，转速变化不明显。

### 3.5 `soft_i2c.c / soft_i2c.h`

GPIO 模拟 I2C：

- 起始/停止/读写字节/ACK；
- 半周期 4us，约 125kHz；
- `si2c_probe()` 只做地址探测；
- OLED 和 AHT20 各有一条独立总线。

为什么不用硬件 I2C：这两颗器件对时序不挑剔，软件 I2C 更容易换引脚，也避免 FSP I2C 配置错误。

### 3.6 `oled.c / oled.h / oledfont.h`

- SSD1306，128×64，I2C 0x3C；
- 显存 `s_fb[8][128]`，1KB；
- 发送缓存 `s_sent[8][128]`，用于比较脏页；
- `oled_clear()` 清显存并把 `s_flush_page` 复位；
- `oled_flush_step()` 每次只刷一页，避免一次 I2C 传输阻塞太久；
- 字体：
  - `font6x12`：6 列 × 12 行；
  - `font8x16`：8 列 × 16 行；
  - 列优先，bit0 在最上面。

**关键坑**：`node_ui` 每次重画前必须 `oled_clear()`，否则 `s_flush_page` 停在 8，状态页永远刷不上去。代码里已经按这个规则写。

---

## 4. HOST v1.8

文件：`src/HOST/`

### 4.1 状态结构 `app.h`

`host_state_t` 保存：

- `control_t ctrl`：控制状态；
- 环境原始量：`ntc_t_x100 / aht_t_x100 / aht_rh_x100 / lux`；
- 链路统计：A/B 帧数、CRC、溢出、最后接收时间；
- ACT 回报：`act_fan / act_light / act_ok / act_failsafe`；
- 界面状态：`page / toast / toast_until / voice_ui_*`。

### 4.2 主循环 `host_run()`

顺序非常关键：

```c
for (;;) {
    now = board_millis();

    while (comm_poll(&g_link_a, &m, now)) host_on_env_msg(&m, now);
    while (comm_poll(&g_link_b, &m, now)) host_on_act_msg(&m, now);

    if (voice_poll(&vc, now)) host_voice_cmd(vc, now);

    if (now - t_ctrl >= 50ms) control_update(&ctrl, now);

    host_send_cmd(false);       // 有变化或 250ms 发一次
    key = board_key_tick(now);  // 短按翻页/长按切场景
    board_buzzer_alarm(...);    // 温度/湿度/门磁
    board_buzzer_tick(now);

    // 每 3 秒发 BOOT 身份
    host_refresh_stats(now);
    ui_tick(&s_hs, now);        // 100ms 重画
    ui_flush_step();            // 每次刷一页
    board_led_tick(now);
}
```

分工：

- **通信**在主循环解析，不在中断里做协议；
- **控制** 50ms 一次，保证风扇斜坡平滑；
- **UI** 100ms 重画，刷新分页；
- **蜂鸣器**每轮 tick，不阻塞。

### 4.3 收 ENV 数据 `host_on_env_msg()`

处理两种消息：

1. `MSG_ENV_DATA`：
   - 解析 9 字节；
   - 门状态变化时调用 `control_on_door()`；
   - 开门时蜂鸣器 chirp + toast；
   - 更新 `aht_ok/ldr_ok/ntc_ok`；
   - 调用 `control_apply_env()` 把温度/湿度/光照/门磁送进控制层。

2. `MSG_DOOR_EVT`：
   - 门状态变化立即处理，不等 9 字节环境帧。

### 4.4 收 ACT 状态 `host_on_act_msg()`

`MSG_ACT_STATE` 3 字节：

```text
[0] 实际风扇%
[1] 实际灯
[2] flags：bit0 failsafe
```

HOST 用它做闭环显示（P2 页“下发值 vs 实际值”），并在 P3 页显示 B 链路帧数。

### 4.5 下发 ACT 命令 `host_send_cmd()`

- 取 `fan_applied` 和 `light`；
- 只有**变化**或**超过 250ms**才发；
- 发送成功才更新 `last_fan/last_light`；
- 失败不更新，下一轮会重发。

### 4.6 控制算法 `control.c`

#### 输入

`control_apply_env()` 把温度、湿度、光照、门磁写入 `control_t`，并更新 `t_valid/rh_valid/lux_valid`。

最终版本：

- 温度/湿度来自 AHT20；
- NTC 字段保留，但 ENV 强制无效；
- 光照只显示，不参与自动开灯。

#### 报警

```c
alarm_temp = t_valid && t_x100 >= 3300;   // 33℃
alarm_humi = rh_valid && rh_x100 >= 8000; // 80%
alarm_door = door_open && now - door_change_ms >= 30000;
```

HOST 主循环：

```c
board_buzzer_alarm(alarm_temp || alarm_humi || alarm_door);
```

#### 灯

```c
switch (scene) {
  AUTO: 门开→亮；关门后 5 秒内仍亮；之后灭
  HOME: 常亮
  NIGHT/AWAY: 灭
}
```

语音优先：

```c
if (voice_light_active && now < voice_light_until)
    light = voice_light_on;
else
    voice_light_active = false;
```

#### 风扇温度目标

```c
static uint8_t temp_to_fan(int16_t t_x100) {
    if (t_x100 <= 2600) return 0;
    if (t_x100 >= 3200) return 100;
    return (t_x100 - 2600) * 100 / 600;
}
```

整数向下取整，所以 30℃ 是 66%，不是 65%。

#### 场景目标

```c
AUTO:
  fan_base = door_open ? 35 : 0;
  target = max(fan_base, fan_temp);

HOME:
  fan_base = 35;
  target = max(fan_base, fan_temp);

NIGHT:
  target = clamp(fan_temp, 20, 30);

AWAY:
  target = 0;
```

然后：

```c
if (target > 0 && target < 30 && scene != NIGHT)
    target = 30;   // 小风扇最低起转
```

语音优先再覆盖：

```c
if (voice_fan_active && now < voice_fan_until)
    target = voice_fan_pct;
```

#### 起转 + 斜坡

```c
if (fan_applied == 0 && target > 0) {
    kick_until = now + 300ms;
    fan_applied = 100;
}

if (kick_until 未到)
    fan_applied = 100;
else
    fan_applied 每次 +4 或 -4，直到 target;
```

目的：

- 冲击：克服小风扇静摩擦；
- 斜坡：避免电流冲击、噪音和机械应力。

### 4.7 UI `ui.c`

四页：

| 页 | 绘制函数 | 内容 |
|---|---|---|
| P0 | `draw_main()` | 场景、温度、湿度、门、灯、风扇、进度条 |
| P1 | `draw_env()` | AHT/光照/门磁/链路帧数 |
| P2 | `draw_act()` | 门开时长、下发 vs 实际、ACT 状态 |
| P3 | `draw_sys()` | A/B 链路、CRC、溢出、运行时间 |

绘制流程：

```c
ui_tick():
  每 100ms:
    anim_tick();
    如果 voice_ui_mode 有效 -> draw_voice()
    否则 oled_clear(); 按 page 画对应页面;
    print_csv() 每 1s
```

`ui_flush_step()` 调 `oled_flush_step()`，每次只发一页，避免 UI 卡住通信。

语音全屏：

- `ui_voice_listening()`：`VOICE / LISTENING...`，8 秒超时；
- `ui_voice_action()`：`VOICE / LIGHT ON` 等，1.8 秒超时；
- 点根据 `now/250ms` 动态变化；
- 全屏覆盖普通页面。

标题栏：

```c
page_title(title, right, page)
```

- 先填白 128×12；
- 标题反白；
- 右侧页码 `1/4`；
- 右侧场景名（如果空间够）。

### 4.8 语音 `voice.c`

- SCI2：P302 TX / P301 RX；
- 115200，8N1；
- 中断写 64 字节环形缓冲；
- `voice_poll()` 主循环解析：
  - 单字节 0x01~0x08；
  - 或 ASCII 行：`LIGHT_ON\n` 等；
  - 同一命令 400ms 内只认一次。

命令映射：

```text
08 唤醒 -> ui_voice_listening
01 开灯 -> control_voice_light(true)
02 关灯 -> control_voice_light(false)
03 热   -> fan_step(+20)
04 冷   -> fan_step(-20)
05 开风扇 -> fan(100)
06 关风扇 -> fan(0)
07 退下 -> 只回话 + 刷新已有优先
```

`host_voice_cmd()` 每次先 `control_voice_refresh()`，把已有灯光/风扇优先重新计时 30 秒。

### 4.9 CSV

`print_csv()` 每秒从调试串口输出：

```text
time,scene,door,temp,hum,lux,alarm,fan,light,act_fan,act_light,a_frames,b_frames,door_alarm
```

用途：PC 大屏/Excel 记录；不影响控制。

---

## 5. ENV v1.2

文件：`src/ENV/`

### 5.1 初始化

- `comm_open(LINK_A)`；
- `node_ui_init(ROLE_ENV)`；
- `aht20_init()`；
- 门磁上电先读一次，作为初始状态。

### 5.2 主循环节拍

| 任务 | 周期 | 说明 |
|---|---|---|
| 门磁采样 | 10ms | 变化后 30ms 消抖 |
| AHT20 | 2s | 第一次立即读；转换等待 80ms |
| ADC/光照 | 250ms | 8 次平均 + 4 点滑动平均 |
| 上报 ENV_DATA | 250ms | 9 字节 |
| BOOT 身份 | 3s | 角色/版本 |
| OLED | 100ms | 本地状态页 |

### 5.3 AHT20

`aht20.c`：

1. 上电等 50ms；
2. 探测 0x38；
3. 软复位 0xBA；
4. 校准命令 `0xBE 0x08 0x00`；
5. 读状态 bit3，确认已校准；
6. 触发测量 `0xAC 0x33 0x00`；
7. 等 80ms；
8. 读 6 字节；
9. 原始值转温度/湿度；
10. 一阶低通：新值 1/4。

温度公式：

```c
t_x100 = raw_t * 20000 / 2^20 - 5000;
rh_x100 = raw_rh * 10000 / 2^20;
```

### 5.4 光照

`analog.c`：

- ADC 读 8 次取平均；
- 再进 4 点滑动平均；
- LDR 在上、10k 在下，越亮电压越高；
- 直接按 `raw / 4095 * 100` 给 0~100%。

### 5.5 NTC 的处理

代码里保留了 NTC 公式和 `analog_read()` 的 NTC 输出，但 `env_run()` 里强制：

```c
ntc_ok = false;
ntc_t = 0;
```

原因：最终硬件已去掉 NTC，P014 悬空时不能误判成有效温度。

### 5.6 上报

`MSG_ENV_DATA` 9 字节：

- 温度/湿度用 AHT20；
- 光照用 LDR；
- flags 只置 `DOOR/AHT_OK/LDR_OK`；
- `NTC_OK` 不置位。

门状态变化另外发 `MSG_DOOR_EVT`，让 HOST 立即响应，不用等 250ms。

---

## 6. ACT v1.2

文件：`src/ACT/`

### 6.1 初始化

- `hw_fan_set(0)`、`hw_light_set(false)`；
- `comm_open(LINK_B)`；
- `rtc_init()`；
- `node_ui_init(ROLE_ACT)`。

### 6.2 收命令

`MSG_ACT_CMD` 2 字节：

```text
[0] 风扇 0~100
[1] 灯 0/1
```

处理：

- 风扇限幅 100；
- 立即 `hw_fan_set` / `hw_light_set`；
- 记录 `t_cmd`，清 failsafe。

### 6.3 失效安全

```c
if (have_cmd && now - t_cmd > 3000ms)
{
    failsafe = true;
    fan = 0;
    light = false;
    hw_fan_set(0);
    hw_light_set(false);
}
```

链路断了 3 秒，ACT 自己全关，不依赖 HOST。

### 6.4 状态回报

每 500ms 发 `MSG_ACT_STATE`：

```text
[0] 实际 fan
[1] 实际 light
[2] flags：failsafe
```

HOST P2 页用它显示“下发 vs 实际”。

### 6.5 RTC

`rtc.c` 直接操作 RA4M2 RTC 寄存器：

- 打开 MSTP RTC 时钟；
- 启动 32.768kHz 子时钟；
- 复位 RTC；
- `RCKSEL=0` 选子时钟；
- `HR24=1` 24 小时制；
- BCD 写日期/时间；
- `START=1`。

设置：

```c
rtc_set_datetime(yy,mo,dd,hh,mm,ss);
rtc_set_hms(hh,mm,ss);
```

读取：

```c
rtc_get_date(&yy,&mo,&dd);
rtc_get_hms(&hh,&mm,&ss);
```

### 6.6 ACT OLED

`node_ui_act()`：

- 上半屏日期 `20YY-MM-DD` 小字；
- 时间 `HH:MM` 8×16 加粗；
- 只显示时分，不显示秒；
- 下半屏两页，4 秒轮播：
  - 第 1 页：FAN/LIGHT、CMD、RX；
  - 第 2 页：LINK/AGE、FS/B F。

---

## 7. 关键算法总结

### 7.1 温度 → 风扇

```text
T ≤ 26℃       -> 0
26 < T < 32   -> (T-26)×100/6，整数向下取整
T ≥ 32℃       -> 100
```

### 7.2 场景映射

```text
AUTO:  max(门开?35:0, 温度目标)
HOME:  max(35, 温度目标)
NIGHT: clamp(温度目标,20,30)
AWAY:  0
```

### 7.3 最低运行

```text
target > 0 且 target < 30 且 不是 NIGHT -> 30
```

### 7.4 语音优先

```text
命令到达 -> 设置 voice_*_active/until
控制层 -> 自动值算完后，用语音值覆盖
30 秒到期 -> 回自动
```

### 7.5 起转/斜坡

```text
0 → 非0: 先 100% 冲 300ms
之后每 50ms 最多 ±4%，直到目标
```

### 7.6 报警

```text
温度 ≥33℃ / 湿度 ≥80% / 门开 ≥30s -> 蜂鸣器
```

---

## 8. 怎么编译

### 8.1 用 e² studio

1. 导入 `src/HOST`（或 ENV/ACT）；
2. 确认 FSP 6.6.0；
3. `BOARD_ROLE` 选 0/1/2；
4. Build；
5. 生成 `.srec`。

### 8.2 手动 GCC

`03_工具/脚本/build.ps1` 可按角色编译；核心参数：

```text
-mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16
-DBOARD_ROLE=0/1/2
```

注意：

- `BOARD_ROLE` 改错会烧成别的角色；
- HOST 源码已包含语音/UI，ENV/ACT 源码没有；
- 不要只改 `BOARD_ROLE` 就把 HOST 当 ENV/ACT 烧，UI/语音/RTOS 资源不同。

---

## 9. 调试顺序

1. 不接硬件，三块板分别烧，串口看 `ROLE=0/1/2`、`ALL PASS`；
2. 只接 A 链路，看 `LINK A OK`；
3. 接 AHT20，看 P1 温湿度；
4. 接光敏/门磁，看 P1 光照/门；
5. 接 B 链路，看 P2/P3；
6. 接风扇/灯，看 P2 下发 vs 实际；
7. 接 SU-03T，看 `[HOST] voice cmd 0x..`；
8. 门开 30 秒，听蜂鸣器。

---

## 10. 常见问题对应的代码位置

| 现象 | 先看 |
|---|---|
| 串口没有 `ROLE` | `board_init()` / 调试串口 |
| `LINK A/B --` | `comm_open()` / 引脚 / 波特率 |
| 链路有帧但 CRC 错 | `protocol.c` / `proto_crc8` |
| 温度/湿度 `--` | `aht20_init/read` / 软件 I2C |
| 光照 `LUX---` | `hw_init` 的 `ScanCfg` / `analog_read` |
| 风扇 0% 全速/100% 停 | `hw_fan_set` 的低电平反相 |
| 灯不亮 | `hw_light_set` 高电平 / P409 |
| OLED 不刷新 | `oled_clear` / `s_flush_page` |
| 语音没反应 | `voice_init` / P301/P302 / 模块 08 |
| 门不报警 | `DOOR_ALARM_MS` / `alarm_door` / 蜂鸣器 |

---

## 11. 文件索引

### HOST 专属

| 文件 | 作用 |
|---|---|
| `ui.c/h` | 四页 UI、toast、全屏语音 |
| `voice.c/h` | SCI2 语音接收/解析 |
| `app.h` | HOST 运行状态 |
| `control.c/h` | 场景、风扇、灯、语音优先 |

### ENV 专属

| 文件 | 作用 |
|---|---|
| `aht20.c/h` | AHT20 初始化/读取/滤波 |
| `analog.c/h` | ADC 平均、NTC 公式（最终禁用）、LDR |
| `node_ui.c/h` | ENV 本地状态页 |

### ACT 专属

| 文件 | 作用 |
|---|---|
| `rtc.c/h` | RTC 寄存器、BCD、日期校验 |
| `node_ui.c/h` | ACT 时间/日期/轮播页 |

### 共用

| 文件 | 作用 |
|---|---|
| `hal_entry.c` | 角色分发 + 三个主循环 |
| `board.c/h` | SysTick、调试串口、按键、蜂鸣器、LED |
| `comm.c/h` | 链路、环形缓冲、收发 |
| `protocol.c/h` | 帧格式、CRC8、解析状态机 |
| `hw.c/h` | 引脚、ADC、PWM、灯/风扇 |
| `soft_i2c.c/h` | 软件 I2C |
| `oled.c/h` | SSD1306 显存/字体/分页刷新 |
| `oledfont.h` | 6×12、8×16 点阵 |
| `selftest.c/h` | 协议/控制自检 |
| `app_config.h` | 角色、地址、周期、阈值 |

---

## 12. 版本号说明

代码里的 `FW_VERSION` 和屏幕上的版本字符串目前仍是 `v1.00`，发布文件按 **v1.8** 命名。  
这是显示字符串/宏没有跟着改，不影响功能；如果答辩要求完全一致，把 `FW_VERSION` 改成 `0x0108`、P3 的 `"v1.00"` 改成 `"v1.8"` 即可。

---

## 13. 一句话总结

> **HOST 用 50ms 控制周期算场景和风扇目标，用 100ms UI 周期分页刷 OLED，用 250ms 下发/1s CSV 做闭环和记录；ENV 用 10/30ms 门磁消抖、2s AHT20、250ms ADC 上报；ACT 收到命令立即执行，3s 无命令自动全关，并显示本地时间。**
