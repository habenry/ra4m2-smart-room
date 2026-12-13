#ifndef CONTROL_H
#define CONTROL_H

/*====================================================================
 *  控制核心（纯逻辑，不碰任何硬件寄存器）
 *  ------------------------------------------------------------------
 *  输入：门状态、温度、湿度、光照、场景
 *  输出：风扇目标转速 0~100%、灯光开/关、报警标志
 *
 *  设计要点（答辩可以照着讲）：
 *   1) 场景优先：AUTO/HOME/NIGHT/AWAY 四种场景，每种有自己的规则；
 *   2) 温度闭环：26℃ 起转、32℃ 全速，中间线性；
 *   3) 取大不取小：门开的基础风量和温度算出的风量取较大者；
 *   4) 起转冲击：从 0 起转时先给 100% 300ms，保证小风扇一定转得起来；
 *   5) 转速斜坡：每 50ms 最多变 4%，肉眼能看到"慢慢加速"；
 *   6) 执行器失效安全：这一层只算"想要多少"，真正下发由主机做，
 *      节点 3 秒收不到命令会自己关掉（见 hal_entry.c 的 failsafe）。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "app_config.h"

typedef struct
{
    uint8_t  scene;

    bool     door_open;
    uint32_t door_change_ms;        /* 门最近一次变化的时刻 */
    uint32_t door_close_ms;         /* 最近一次"关门"的时刻；0 = 还没关过 */
    bool     door_seen_close;

    int16_t  t_x100;                /* 控制用温度（NTC 优先，NTC 坏则用 AHT） */
    int16_t  t_aht_x100;
    int16_t  rh_x100;
    uint16_t lux;
    bool     t_valid;
    bool     rh_valid;
    bool     lux_valid;
    uint32_t last_env_ms;

    uint8_t  fan_target;            /* 本轮算出来的目标 */
    uint8_t  fan_applied;           /* 经过斜坡后的实际下发值 */
    bool     light;

    bool     voice_light_active;
    bool     voice_light_on;
    uint32_t voice_light_until;
    bool     voice_fan_active;
    uint8_t  voice_fan_pct;
    uint32_t voice_fan_until;

    uint32_t kick_until;
    const char *fan_reason;         /* "DOOR" / "TEMP" / "HOME" / "IDLE" / "AWAY" */

    bool     alarm_temp;
    bool     alarm_humi;
    bool     alarm_door;
} control_t;

void control_init(control_t *c, uint32_t now);
void control_set_scene(control_t *c, uint8_t scene);
void control_voice_light(control_t *c, bool on, uint32_t now);
void control_voice_fan(control_t *c, uint8_t percent, uint32_t now);
void control_voice_fan_step(control_t *c, int8_t delta, uint32_t now);
void control_voice_refresh(control_t *c, uint32_t now);
uint8_t control_next_scene(uint8_t scene);

void control_on_door(control_t *c, bool open, uint32_t now);

void control_apply_env(control_t *c,
                       int16_t t_ntc_x100, bool ntc_ok,
                       int16_t t_aht_x100, bool aht_ok,
                       int16_t rh_x100, bool rh_ok,
                       uint16_t lux, bool lux_ok,
                       uint32_t now);

void control_update(control_t *c, uint32_t now);

const char *control_scene_name(uint8_t scene);

#endif /* CONTROL_H */
