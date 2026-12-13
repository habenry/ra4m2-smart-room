#ifndef PROTOCOL_H
#define PROTOCOL_H

/*====================================================================
 *  帧协议 v2（主机 ↔ 节点）
 *  ------------------------------------------------------------------
 *  帧格式（多字节全部小端）：
 *
 *    +------+------+-----+-----+------+-----+---------------+-----+
 *    | 0xAA | 0x55 | SRC | DST | TYPE | LEN |    PAYLOAD    | CRC |
 *    +------+------+-----+-----+------+-----+---------------+-----+
 *      帧头2字节     1B    1B    1B     1B     0~16 字节      1B
 *
 *  CRC8：多项式 0x07，初值 0x00，覆盖 SRC/DST/TYPE/LEN/PAYLOAD。
 *
 *  为什么用 CRC8 而不是简单异或：
 *    异或校验对"两个字节同时错"完全无能为力；CRC8 能发现所有单字节错、
 *    所有奇数位错、以及绝大多数突发错。串口线在风扇旁边跑，这个必须要有。
 *
 *  解析器是"每路串口一个独立状态机"：
 *    项目 1 里两路串口共用了一个全局状态机，两边字节交织时会把帧拼坏，
 *    这里每个 link 各带一个 proto_parser_t，从根上避免那个 bug。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "app_config.h"

#define PROTO_HEAD1         0xAAu
#define PROTO_HEAD2         0x55u
#define PROTO_MAX_PAYLOAD   16u
#define PROTO_MAX_FRAME     (6u + PROTO_MAX_PAYLOAD + 1u)   /* 23 字节 */

/*---------------- 消息类型 ----------------*/
#define MSG_BOOT        0x01u   /* 节点上电自报： [role, ver_hi, ver_lo]      */
#define MSG_HEARTBEAT   0x02u   /* 心跳：无 payload                            */
#define MSG_ENV_DATA    0x10u   /* 环境节点 → 主机：9 字节，见下                */
#define MSG_DOOR_EVT    0x11u   /* 环境节点 → 主机：门状态变化 [door]           */
#define MSG_ACT_CMD     0x20u   /* 主机 → 执行节点：[fan%, light]              */
#define MSG_ACT_STATE   0x21u   /* 执行节点 → 主机：[fan%, light, flags]       */

/* MSG_ENV_DATA 的 9 字节：
 *   [0..1] int16 温度 ×100（优先 NTC）
 *   [2..3] int16 湿度 ×100（AHT20）
 *   [4..5] uint16 光照 0~100 %
 *   [6..7] int16 AHT20 温度 ×100（备用，NTC 坏时用）
 *   [8]    flags: bit0 门开 / bit1 AHT20 正常 / bit2 NTC 正常 / bit3 光敏正常
 */
#define ENV_F_DOOR      0x01u
#define ENV_F_AHT_OK    0x02u
#define ENV_F_NTC_OK    0x04u
#define ENV_F_LDR_OK    0x08u

/* MSG_ACT_STATE 的 flags */
#define ACT_F_FAILSAFE  0x01u

typedef struct
{
    uint8_t src;
    uint8_t dst;
    uint8_t type;
    uint8_t len;
    uint8_t payload[PROTO_MAX_PAYLOAD];
} proto_msg_t;

typedef struct
{
    uint8_t     state;
    uint8_t     idx;
    uint8_t     crc;
    uint16_t    crc_errors;     /* 累计校验错（诊断用） */
    proto_msg_t acc;
} proto_parser_t;

uint8_t  proto_crc8(const uint8_t *p, uint8_t n);

/* 组帧：返回帧总长度；参数非法返回 0 */
uint16_t proto_encode(uint8_t *out, uint8_t src, uint8_t dst,
                      uint8_t type, const uint8_t *payload, uint8_t len);

void     proto_parser_init(proto_parser_t *ps);
/* 喂一个字节；凑齐一帧且 CRC 正确时返回 true，并把帧写进 *msg */
bool     proto_parser_feed(proto_parser_t *ps, uint8_t byte, proto_msg_t *msg);

/* 小工具：小端读写 */
static inline void proto_put_i16(uint8_t *p, int16_t v)
{
    p[0] = (uint8_t)((uint16_t)v & 0xFFu);
    p[1] = (uint8_t)((uint16_t)v >> 8);
}
static inline int16_t proto_get_i16(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static inline void proto_put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}
static inline uint16_t proto_get_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

#endif /* PROTOCOL_H */
