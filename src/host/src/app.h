#ifndef APP_H
#define APP_H

/*====================================================================
 *  主机运行时的全部状态（只给 host 用）
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "app_config.h"
#include "control.h"
#include "protocol.h"

typedef struct
{
    control_t ctrl;

    /* 环境节点上报的原始量 */
    int16_t  ntc_t_x100;
    int16_t  aht_t_x100;
    int16_t  aht_rh_x100;
    uint16_t lux;
    uint16_t ntc_raw;
    uint16_t ldr_raw;
    bool     ntc_ok;
    bool     aht_ok;
    bool     ldr_ok;

    /* 链路统计 */
    bool     link_a_alive;
    bool     link_b_alive;
    uint32_t a_frames;
    uint32_t b_frames;
    uint16_t a_crc;
    uint16_t b_crc;
    uint32_t a_ovf;
    uint32_t b_ovf;
    uint32_t last_a_ms;
    uint32_t last_b_ms;

    /* 执行节点回报（闭环确认） */
    bool     act_ok;
    bool     act_failsafe;
    uint8_t  act_fan;
    bool     act_light;
    uint32_t act_last_ms;

    /* 界面 */
    uint8_t      page;
    uint32_t     boot_ms;
    const char  *toast;
    uint32_t     toast_until;

    /* 语音全屏界面：0=无，1=聆听，2=动作 */
    uint8_t      voice_ui_mode;
    uint32_t     voice_ui_until;
    const char  *voice_ui_text;
} host_state_t;

#endif /* APP_H */
