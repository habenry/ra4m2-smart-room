#include "control.h"

#include <stddef.h>

static const char *const k_scene_name[SCENE_COUNT] =
{
    "AUTO", "HOME", "NIGHT", "AWAY"
};

const char *control_scene_name(uint8_t scene)
{
    if (scene >= SCENE_COUNT)
    {
        return "?";
    }
    return k_scene_name[scene];
}

void control_init(control_t *c, uint32_t now)
{
    if (c == NULL)
    {
        return;
    }

    c->scene            = SCENE_AUTO;
    c->door_open        = false;
    c->door_change_ms   = now;
    c->door_close_ms    = 0u;
    c->door_seen_close  = false;

    c->t_x100           = 0;
    c->t_aht_x100       = 0;
    c->rh_x100          = 0;
    c->lux              = 0u;
    c->t_valid          = false;
    c->rh_valid         = false;
    c->lux_valid        = false;
    c->last_env_ms      = 0u;

    c->fan_target       = 0u;
    c->fan_applied      = 0u;
    c->light            = false;
    c->voice_light_active = false;
    c->voice_light_on     = false;
    c->voice_light_until  = 0u;
    c->voice_fan_active   = false;
    c->voice_fan_pct      = 0u;
    c->voice_fan_until    = 0u;
    c->kick_until       = 0u;
    c->fan_reason       = "IDLE";

    c->alarm_temp       = false;
    c->alarm_humi       = false;
    c->alarm_door       = false;
}

void control_set_scene(control_t *c, uint8_t scene)
{
    if ((c != NULL) && (scene < SCENE_COUNT))
    {
        c->scene = scene;
        c->voice_light_active = false;
        c->voice_fan_active   = false;
    }
}

void control_voice_light(control_t *c, bool on, uint32_t now)
{
    if (c == NULL) { return; }
    c->voice_light_active = true;
    c->voice_light_on     = on;
    c->voice_light_until  = now + VOICE_OVERRIDE_MS;
}

void control_voice_fan(control_t *c, uint8_t percent, uint32_t now)
{
    if (c == NULL) { return; }
    if (percent > 100u) { percent = 100u; }
    c->voice_fan_active = true;
    c->voice_fan_pct    = percent;
    c->voice_fan_until  = now + VOICE_OVERRIDE_MS;
}

void control_voice_fan_step(control_t *c, int8_t delta, uint32_t now)
{
    if (c == NULL) { return; }
    int16_t base = c->voice_fan_active ? (int16_t)c->voice_fan_pct : (int16_t)c->fan_applied;
    int16_t v = (int16_t)(base + delta);
    if (v < 0) { v = 0; }
    if (v > 100) { v = 100; }
    control_voice_fan(c, (uint8_t)v, now);
}

void control_voice_refresh(control_t *c, uint32_t now)
{
    if (c == NULL) { return; }
    if (c->voice_light_active) { c->voice_light_until = now + VOICE_OVERRIDE_MS; }
    if (c->voice_fan_active)   { c->voice_fan_until   = now + VOICE_OVERRIDE_MS; }
}

uint8_t control_next_scene(uint8_t scene)
{
    return (uint8_t)((scene + 1u) % SCENE_COUNT);
}

void control_on_door(control_t *c, bool open, uint32_t now)
{
    if (c == NULL)
    {
        return;
    }
    if (open != c->door_open)
    {
        c->door_open      = open;
        c->door_change_ms = now;
        if (!open)
        {
            c->door_close_ms   = now;
            c->door_seen_close = true;
        }
    }
}

void control_apply_env(control_t *c,
                       int16_t t_ntc_x100, bool ntc_ok,
                       int16_t t_aht_x100, bool aht_ok,
                       int16_t rh_x100, bool rh_ok,
                       uint16_t lux, bool lux_ok,
                       uint32_t now)
{
    if (c == NULL)
    {
        return;
    }

    c->t_aht_x100 = t_aht_x100;

    /* NTC 响应快，演示"捏住升温"靠它；坏了就退回 AHT20，系统不至于瘫掉 */
    if (ntc_ok)
    {
        c->t_x100  = t_ntc_x100;
        c->t_valid = true;
    }
    else if (aht_ok)
    {
        c->t_x100  = t_aht_x100;
        c->t_valid = true;
    }
    else
    {
        c->t_valid = false;
    }

    c->rh_x100   = rh_x100;
    c->rh_valid  = rh_ok;
    c->lux       = lux;
    c->lux_valid = lux_ok;
    c->last_env_ms = now;
}

/* 温度 → 风扇百分比（线性段） */
static uint8_t temp_to_fan(int16_t t_x100)
{
    if (t_x100 <= TEMP_FAN_START_X100)
    {
        return 0u;
    }
    if (t_x100 >= TEMP_FAN_FULL_X100)
    {
        return 100u;
    }

    int32_t span = (int32_t)(TEMP_FAN_FULL_X100 - TEMP_FAN_START_X100);
    int32_t over = (int32_t)(t_x100 - TEMP_FAN_START_X100);
    return (uint8_t)((over * 100) / span);
}

void control_update(control_t *c, uint32_t now)
{
    if (c == NULL)
    {
        return;
    }

    /*==================== 1. 报警 ====================*/
    c->alarm_temp = (c->t_valid && (c->t_x100 >= TEMP_ALARM_X100));
    c->alarm_humi = (c->rh_valid && (c->rh_x100 >= HUMI_ALARM_X100));
    c->alarm_door = (c->door_open &&
                     ((uint32_t)(now - c->door_change_ms) >= DOOR_ALARM_MS));

    /*==================== 2. 灯光 ====================*/
    bool light = false;
    switch (c->scene)
    {
        case SCENE_AUTO:
            if (c->door_open)
            {
                light = true;
            }
            else if (c->door_seen_close &&
                     ((uint32_t)(now - c->door_close_ms) < LIGHT_HOLD_MS))
            {
                light = true;                       /* 关门后延时关灯 */
            }
            break;

        case SCENE_HOME:
            light = true;
            break;

        default:                                    /* NIGHT / AWAY */
            light = false;
            break;
    }
    if (c->voice_light_active && ((int32_t)(now - c->voice_light_until) < 0))
    {
        c->light = c->voice_light_on;
    }
    else
    {
        c->voice_light_active = false;
        c->light = light;
    }

    /*==================== 3. 风扇目标 ====================*/
    uint8_t fan_temp = c->t_valid ? temp_to_fan(c->t_x100) : 0u;
    uint8_t fan_base = 0u;
    uint8_t target   = 0u;
    const char *why  = "IDLE";

    switch (c->scene)
    {
        case SCENE_AUTO:
            fan_base = c->door_open ? FAN_BASE_DOOR : 0u;
            target   = (fan_base > fan_temp) ? fan_base : fan_temp;
            why      = (fan_base >= fan_temp && fan_base > 0u) ? "DOOR" :
                       ((fan_temp > 0u) ? "TEMP" : "IDLE");
            break;

        case SCENE_HOME:
            fan_base = FAN_BASE_DOOR;
            target   = (fan_base > fan_temp) ? fan_base : fan_temp;
            why      = (fan_temp > fan_base) ? "TEMP" : "HOME";
            break;

        case SCENE_NIGHT:
            /* 夜间保持低转速：最低 30%，最高 40%；不要降到 0 */
            target = fan_temp;
            if (target < FAN_NIGHT_MIN) { target = FAN_NIGHT_MIN; }
            if (target > FAN_NIGHT_MAX) { target = FAN_NIGHT_MAX; }
            why    = "NIGHT";
            break;

        default:                                    /* SCENE_AWAY */
            target = 0u;
            why    = "AWAY";
            break;
    }

    /* 风扇只要转，就给它一个能转起来的最低值 */
    if ((target > 0u) && (target < FAN_MIN_RUN) && (c->scene != SCENE_NIGHT))
    {
        target = FAN_MIN_RUN;
    }
    if (c->voice_fan_active && ((int32_t)(now - c->voice_fan_until) < 0))
    {
        target = c->voice_fan_pct;
        why    = "VOICE";
    }
    else
    {
        c->voice_fan_active = false;
    }

    c->fan_target = target;
    c->fan_reason = why;

    /*==================== 4. 起转冲击 + 斜坡 ====================*/
    bool rising_from_zero = (c->fan_applied == 0u) && (target > 0u);

    if (rising_from_zero)
    {
        c->kick_until  = now + FAN_KICK_MS;
        c->fan_applied = FAN_KICK_LEVEL;
    }

    if ((c->kick_until != 0u) &&
        ((int32_t)(now - c->kick_until) < 0))
    {
        c->fan_applied = FAN_KICK_LEVEL;            /* 冲击阶段：先满转 */
    }
    else
    {
        c->kick_until = 0u;

        if (c->fan_applied < target)
        {
            uint16_t v = (uint16_t)c->fan_applied + FAN_SLEW_STEP;
            c->fan_applied = (v > target) ? target : (uint8_t)v;
        }
        else if (c->fan_applied > target)
        {
            int16_t v = (int16_t)c->fan_applied - (int16_t)FAN_SLEW_STEP;
            c->fan_applied = (v < (int16_t)target) ? target : (uint8_t)v;
        }
        else
        {
            /* 已经到位 */
        }
    }
}
