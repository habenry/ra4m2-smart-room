#include "selftest.h"
#include "protocol.h"
#include "control.h"
#include "board.h"

#include <stddef.h>

static int s_fail;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            s_fail++;                                                     \
            board_printf("  [TEST] FAIL @%d: %s\r\n", __LINE__, #cond);    \
        }                                                                 \
    } while (0)

/*====================================================================
 *  一、协议
 *==================================================================*/
static void test_protocol(void)
{
    /* 1. CRC8 标准向量："123456789" → 0xF4 */
    const uint8_t vec[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    CHECK(proto_crc8(vec, 9u) == 0xF4u);

    /* 2. 组帧长度 + 逐字节解析 */
    uint8_t payload[9];
    for (uint8_t i = 0u; i < 9u; i++)
    {
        payload[i] = (uint8_t)(0x10u + i);
    }

    uint8_t  frame[PROTO_MAX_FRAME];
    uint16_t n = proto_encode(frame, ADDR_ENV, ADDR_HOST, MSG_ENV_DATA, payload, 9u);
    CHECK(n == 16u);                        /* 7 + 9 */
    CHECK(frame[0] == 0xAAu);
    CHECK(frame[1] == 0x55u);
    CHECK(frame[2] == ADDR_ENV);
    CHECK(frame[3] == ADDR_HOST);
    CHECK(frame[4] == MSG_ENV_DATA);
    CHECK(frame[5] == 9u);
    CHECK(frame[6] == 0x10u);
    CHECK(frame[14] == 0x18u);
    CHECK(frame[15] == proto_crc8(&frame[2], 13u));

    proto_parser_t ps;
    proto_msg_t    msg;
    proto_parser_init(&ps);

    bool got = false;
    for (uint16_t i = 0u; i < (uint16_t)(n - 1u); i++)
    {
        got = proto_parser_feed(&ps, frame[i], &msg);
        CHECK(!got);                        /* 少最后一字节，必须还不成帧 */
    }
    got = proto_parser_feed(&ps, frame[n - 1u], &msg);
    CHECK(got);
    CHECK(msg.src == ADDR_ENV);
    CHECK(msg.dst == ADDR_HOST);
    CHECK(msg.type == MSG_ENV_DATA);
    CHECK(msg.len == 9u);
    CHECK(msg.payload[8] == 0x18u);

    /* 3. 前面有垃圾字节、中间断帧，仍应能对上 */
    proto_parser_init(&ps);
    for (uint16_t i = 0u; i < n; i++)
    {
        got = proto_parser_feed(&ps, frame[i], &msg);
    }
    CHECK(got);

    proto_parser_init(&ps);
    (void)proto_parser_feed(&ps, 0x00u, &msg);
    (void)proto_parser_feed(&ps, 0xAAu, &msg);
    (void)proto_parser_feed(&ps, 0x12u, &msg);
    got = false;
    for (uint16_t i = 0u; i < n; i++)
    {
        got = proto_parser_feed(&ps, frame[i], &msg);
    }
    CHECK(got);

    /* 4. 校验错必须丢弃，且能计数 */
    proto_parser_init(&ps);
    frame[n - 1u] ^= 0x5Au;
    got = false;
    for (uint16_t i = 0u; i < n; i++)
    {
        got = proto_parser_feed(&ps, frame[i], &msg);
    }
    CHECK(!got);
    CHECK(ps.crc_errors == 1u);
    frame[n - 1u] ^= 0x5Au;                 /* 还原 */

    /* 5. 最大 payload 16 也要能过 */
    uint8_t big[PROTO_MAX_PAYLOAD];
    for (uint8_t i = 0u; i < PROTO_MAX_PAYLOAD; i++)
    {
        big[i] = (uint8_t)i;
    }
    n = proto_encode(frame, ADDR_ACT, ADDR_HOST, MSG_ACT_CMD, big, PROTO_MAX_PAYLOAD);
    CHECK(n == 23u);

    proto_parser_init(&ps);
    got = false;
    for (uint16_t i = 0u; i < n; i++)
    {
        got = proto_parser_feed(&ps, frame[i], &msg);
    }
    CHECK(got && (msg.len == PROTO_MAX_PAYLOAD) && (msg.payload[15] == 15u));

    /* 6. 超长 payload 必须拒绝组帧 */
    CHECK(proto_encode(frame, 1u, 2u, 3u, big, PROTO_MAX_PAYLOAD + 1u) == 0u);
}

/*====================================================================
 *  二、控制逻辑
 *==================================================================*/
static void test_control(void)
{
    control_t c;
    control_init(&c, 0u);

    /* 1. 门开 → 灯亮 + 基础风量 */
    control_on_door(&c, true, 1000u);
    control_update(&c, 1100u);
    CHECK(c.light == true);
    CHECK(c.fan_target >= FAN_BASE_DOOR);
    CHECK(c.door_open == true);

    /* 2. 温度升到 34℃ → 目标 100%（闭环） */
    control_apply_env(&c, 3400, true, 3390, true, 6000, true, 800, true, 1500u);
    control_update(&c, 1600u);
    CHECK(c.fan_target == 100u);
    CHECK(c.alarm_temp == true);

    /* 3. 转速是渐进上去的，不是一步跳 */
    control_update(&c, 1650u);
    CHECK(c.fan_applied <= 100u);
    control_update(&c, 5000u);
    CHECK(c.fan_applied == 100u);

    /* 4. 关门后灯延时 5 秒才灭 */
    control_on_door(&c, false, 20000u);
    control_update(&c, 20100u);
    CHECK(c.light == true);
    control_update(&c, 25100u);
    CHECK(c.light == false);

    /* 5. 温度降回 24℃ → 风扇停 */
    control_apply_env(&c, 2400, true, 2390, true, 5000, true, 800, true, 26000u);
    control_update(&c, 26100u);
    for (uint32_t t = 26150u; t < 40000u; t += 50u)
    {
        control_update(&c, t);
    }
    CHECK(c.fan_target == 0u);
    CHECK(c.fan_applied == 0u);

    /* 6. 离家场景 → 全关 */
    control_set_scene(&c, SCENE_AWAY);
    control_on_door(&c, true, 41000u);
    control_update(&c, 41100u);
    CHECK(c.light == false);
    CHECK(c.fan_target == 0u);

    /* 7. 夜间场景封顶 40% */
    control_set_scene(&c, SCENE_NIGHT);
    control_apply_env(&c, 3400, true, 3390, true, 6000, true, 800, true, 42000u);
    for (uint32_t t = 42050u; t < 52000u; t += 50u)
    {
        control_update(&c, t);
    }
    CHECK(c.fan_target <= 40u);
    CHECK(c.fan_applied <= 40u);

    /* 8. 常温常湿不报警 */
    control_apply_env(&c, 2500, true, 2490, true, 5500, true, 800, true, 53000u);
    control_update(&c, 53100u);
    CHECK(c.alarm_temp == false);
    CHECK(c.alarm_humi == false);
}

/*====================================================================
 *  总入口
 *==================================================================*/
bool selftest_run(void)
{
    s_fail = 0;

    test_protocol();
    board_printf("[TEST] protocol .... %s\r\n", (s_fail == 0) ? "PASS" : "FAIL");

    int proto_fail = s_fail;

    test_control();
    board_printf("[TEST] control  .... %s\r\n", (s_fail == proto_fail) ? "PASS" : "FAIL");

    if (s_fail == 0)
    {
        board_printf("[TEST] ALL PASS\r\n");
        return true;
    }

    board_printf("[TEST] %d check(s) FAILED\r\n", s_fail);
    return false;
}
