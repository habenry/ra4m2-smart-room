#include "protocol.h"

#include <stddef.h>

/*====================================================================
 *  CRC8 / 多项式 0x07 / 初值 0x00 / 不反转
 *==================================================================*/
uint8_t proto_crc8(const uint8_t *p, uint8_t n)
{
    uint8_t crc = 0x00u;

    for (uint8_t i = 0u; i < n; i++)
    {
        crc ^= p[i];
        for (uint8_t b = 0u; b < 8u; b++)
        {
            if ((crc & 0x80u) != 0u)
            {
                crc = (uint8_t)((uint8_t)(crc << 1) ^ 0x07u);
            }
            else
            {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

/*====================================================================
 *  组帧
 *==================================================================*/
uint16_t proto_encode(uint8_t *out, uint8_t src, uint8_t dst,
                      uint8_t type, const uint8_t *payload, uint8_t len)
{
    if ((out == NULL) || (len > PROTO_MAX_PAYLOAD))
    {
        return 0u;
    }
    if ((len > 0u) && (payload == NULL))
    {
        return 0u;
    }

    out[0] = PROTO_HEAD1;
    out[1] = PROTO_HEAD2;
    out[2] = src;
    out[3] = dst;
    out[4] = type;
    out[5] = len;

    for (uint8_t i = 0u; i < len; i++)
    {
        out[6u + i] = payload[i];
    }

    /* 校验覆盖 SRC..PAYLOAD，共 4 + len 字节 */
    out[6u + len] = proto_crc8(&out[2], (uint8_t)(4u + len));

    return (uint16_t)(7u + len);
}

/*====================================================================
 *  解析状态机
 *==================================================================*/
enum
{
    PS_H1 = 0,
    PS_H2,
    PS_SRC,
    PS_DST,
    PS_TYPE,
    PS_LEN,
    PS_DATA,
    PS_CRC
};

void proto_parser_init(proto_parser_t *ps)
{
    if (ps == NULL)
    {
        return;
    }
    ps->state = PS_H1;
    ps->idx   = 0u;
    ps->crc   = 0u;
    ps->crc_errors = 0u;
    ps->acc.src = 0u;
    ps->acc.dst = 0u;
    ps->acc.type = 0u;
    ps->acc.len = 0u;
}

bool proto_parser_feed(proto_parser_t *ps, uint8_t byte, proto_msg_t *msg)
{
    if ((ps == NULL) || (msg == NULL))
    {
        return false;
    }

    switch (ps->state)
    {
        case PS_H1:
            if (byte == PROTO_HEAD1)
            {
                ps->state = PS_H2;
            }
            break;

        case PS_H2:
            if (byte == PROTO_HEAD2)
            {
                ps->state = PS_SRC;
            }
            else if (byte != PROTO_HEAD1)
            {
                /* AA 00 / AA AA ... 都要能重新对上：只有 AA 还留着当新帧头 */
                ps->state = PS_H1;
            }
            break;

        case PS_SRC:
            ps->acc.src = byte;
            ps->state   = PS_DST;
            break;

        case PS_DST:
            ps->acc.dst = byte;
            ps->state = PS_TYPE;
            break;

        case PS_TYPE:
            ps->acc.type = byte;
            ps->state = PS_LEN;
            break;

        case PS_LEN:
            if (byte > PROTO_MAX_PAYLOAD)
            {
                ps->state = PS_H1;          /* 长度非法，整帧丢弃 */
                break;
            }
            ps->acc.len = byte;
            ps->idx = 0u;
            ps->state = (byte == 0u) ? PS_CRC : PS_DATA;
            break;

        case PS_DATA:
            ps->acc.payload[ps->idx] = byte;
            ps->idx++;
            if (ps->idx >= ps->acc.len)
            {
                ps->state = PS_CRC;
            }
            break;

        case PS_CRC:
        {
            ps->state = PS_H1;
            /* 帧尾是 CRC8，覆盖 SRC/DST/TYPE/LEN/PAYLOAD；
             * 不能再用逐字节 XOR（那是旧版的错，校验永远对不上）。 */
            uint8_t calc = proto_crc8((const uint8_t *)&ps->acc,
                                      (uint8_t)(4u + ps->acc.len));
            if (byte != calc)
            {
                if (ps->crc_errors < 0xFFFFu)
                {
                    ps->crc_errors++;
                }
                return false;               /* 校验错：静默丢弃，绝不执行 */
            }
            *msg = ps->acc;
            return true;
        }

        default:
            ps->state = PS_H1;
            break;
    }

    return false;
}
