#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*====================================================================
 *  智能房间（Smart Room）—— 全局配置
 *  ------------------------------------------------------------------
 *  本文件是整个工程唯一的"参数总控"。三块板共用同一份源码，
 *  只改 BOARD_ROLE 一行就能换角色：
 *
 *      ROLE_HOST : 板1 主机   —— OLED 显示 / 按键 / 蜂鸣器 / 决策
 *      ROLE_ENV  : 板2 环境节点 —— AHT20 + NTC + 光敏 + 门磁
 *      ROLE_ACT  : 板3 执行节点 —— 风扇 PWM + 灯光
 *
 *  本文件故意不包含任何 FSP/硬件头文件，这样 control.c / protocol.c
 *  可以在电脑上单独编译做单元测试（见 工具\host_test）。
 *==================================================================*/

/*---------------- 角色 ----------------*/
#define ROLE_HOST       0
#define ROLE_ENV        1
#define ROLE_ACT        2

#ifndef BOARD_ROLE
#define BOARD_ROLE      ROLE_HOST       /* ← 烧板 1 用 HOST；板 2 改 ROLE_ENV；板 3 改 ROLE_ACT */
#endif

#define FW_VERSION      0x0100u         /* v1.00，串口自报身份时用 */

/*---------------- 通信地址 ----------------*/
#define ADDR_HOST       0x01u
#define ADDR_ENV        0x02u
#define ADDR_ACT        0x03u

/*---------------- 链路参数（三块板必须完全一致）----------------*/
#define LINK_BAUD           115200u
#define LINK_RING_SIZE      128u        /* 每路串口接收环形缓冲，必须是 2 的幂 */
#define LINK_TIMEOUT_MS     1500u       /* 主机多久收不到数据算掉线 */
#define HEARTBEAT_MS        1000u       /* 心跳周期 */

/*---------------- 各角色周期 ----------------*/
#define DOOR_SCAN_MS        10u         /* 门磁采样周期 */
#define DOOR_DEBOUNCE_MS    30u         /* 门磁消抖时间 */
#define ENV_FAST_MS         250u        /* NTC/光敏/门磁 上报周期 */
#define ENV_AHT_MS          2000u       /* AHT20 读取周期（它自己就慢） */
#define ACT_STATE_MS        500u        /* 执行节点回报周期 */
#define ACT_FAILSAFE_MS     3000u       /* 3 秒收不到命令 → 自动关风扇关灯 */
#define HOST_CTRL_MS        50u         /* 主机控制周期（转速平滑） */
#define HOST_CMD_MS         250u        /* 主机下发命令周期 */
#define UI_PERIOD_MS        100u        /* OLED 刷新周期；125kHz I2C 下一帧约 70~80ms */
#define CSV_PERIOD_MS       1000u       /* USB 串口 CSV 输出周期 */

/*---------------- 温度 → 风扇曲线（单位 0.01℃）----------------*/
#define TEMP_FAN_START_X100 2600        /* 26.00℃ 以下不因温度开风扇 */
#define TEMP_FAN_FULL_X100  3200        /* 32.00℃ 以上全速 */
#define TEMP_ALARM_X100     3300        /* 33.00℃ 蜂鸣器报警 */
#define FAN_MIN_RUN         30u         /* 风扇只要转，最低 30%（小风扇低压不启动） */
#define FAN_NIGHT_MIN       20u         /* NIGHT 场景：风扇最低 20%，不降到 0 */
#define FAN_NIGHT_MAX       30u         /* NIGHT 场景：风扇最高 30% */
#define FAN_BASE_DOOR       35u         /* 开门时的基础风量 */
#define FAN_KICK_MS         300u        /* 从 0 起转时先给 100% 冲一下 */
#define FAN_KICK_LEVEL      100u
#define FAN_SLEW_STEP       4u          /* 每 50ms 最多变化 4% → 每秒 80%，肉眼看得到加速 */

/*---------------- 灯光 / 门 ----------------*/
#define LIGHT_HOLD_MS       5000u       /* 关门后延时关灯 5 秒 */
#define DOOR_ALARM_MS       30000u      /* 门开超过 30 秒蜂鸣器报警 */
#define VOICE_OVERRIDE_MS   30000u      /* 语音命令保持 30 秒 */
#define LUX_DARK_PCT        15u         /* 光照低于 15% 认为"天黑了"（仅显示/扩展用） */

/*---------------- 报警阈值 ----------------*/
#define HUMI_ALARM_X100     8000        /* 80.00% 湿度报警 */

/*---------------- 场景编号（按键切换）----------------*/
#define SCENE_AUTO      0u              /* 自动：门控 + 温控 */
#define SCENE_HOME      1u              /* 居家：灯常亮 + 温控 */
#define SCENE_NIGHT     2u              /* 夜间：灯灭 + 风扇不超过 40% */
#define SCENE_AWAY      3u              /* 离家：全关，只监测 */
#define SCENE_COUNT     4u

/*---------------- 传感器有效性判据 ----------------*/
#define NTC_TEMP_MIN_X100   (-2000)     /* -20℃ 以下视为没接/断线 */
#define NTC_TEMP_MAX_X100   (8000)      /* 80℃ 以上视为短路 */
#define NTC_R_FIXED         10000.0f    /* 分压上拉电阻 10k 1% */
#define NTC_R0              10000.0f    /* NTC 25℃ 阻值 10k */
#define NTC_B               3950.0f     /* B 值 3950 */
#define NTC_T0_K            298.15f     /* 25℃ 开尔文 */
#define ADC_VREF            3.3f
#define ADC_FULL_SCALE      4095.0f

/*---------------- 软 I2C 时序 ----------------*/
#define SOFT_I2C_DELAY_US   4u          /* 半周期 4us ≈ 125kHz；屏花就加到 6~8 */
#define AHT20_ADDR7         0x38u

/*---------------- 调试打印 ----------------*/
#define DBG_BAUD            115200u

#endif /* APP_CONFIG_H */
