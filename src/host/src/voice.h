#ifndef VOICE_H
#define VOICE_H

#include <stdint.h>
#include <stdbool.h>

/* 语音模块命令号（SU-03T/ASR-PRO 可配置成单字节输出） */
#define VOICE_CMD_LIGHT_ON   0x01u   /* 小新：开灯 */
#define VOICE_CMD_LIGHT_OFF  0x02u   /* 小新：关灯 */
#define VOICE_CMD_FAN_UP     0x03u   /* 小新：我好热 → +20% */
#define VOICE_CMD_FAN_DOWN   0x04u   /* 小新：我好冷 → -20% */
#define VOICE_CMD_FAN_ON     0x05u   /* fan on 100% */
#define VOICE_CMD_FAN_OFF    0x06u   /* fan off 0% */
#define VOICE_CMD_REST       0x07u   /* rest */
#define VOICE_CMD_WAKE       0x08u   /* wake: full-screen listening */

void voice_init(void);
bool voice_poll(uint8_t *cmd, uint32_t now);

#endif
