#include "rtc.h"
#include "hal_data.h"
#include "board.h"

/* RA4M2 RTC：使用 32.768kHz 子时钟，日历模式，24 小时制。
 * 注意：工程里没有 FSP RTC Stack，这里直接访问寄存器；
 * 只实现“时/分/秒”，日期固定为 2026-01-01。 */

static uint8_t to_bcd(uint8_t v)
{
    return (uint8_t)(((v / 10u) << 4) | (v % 10u));
}

static uint8_t from_bcd(uint8_t v)
{
    return (uint8_t)(((v >> 4) * 10u) + (v & 0x0Fu));
}

void rtc_init(void)
{
    /* 打开 RTC 模块时钟 */
    R_MSTP->MSTPCRD &= (uint32_t)~(1u << 23);

    /* 启动 32.768kHz 子时钟并等它稳定 */
    R_SYSTEM->SOSCCR_b.SOSTP = 0u;
    R_BSP_SoftwareDelay(1000u, BSP_DELAY_UNITS_MILLISECONDS);

    /* 复位 RTC */
    R_RTC->RCR2_b.RESET = 1u;
    while (R_RTC->RCR2_b.RESET != 0u)
    {
        /* wait */
    }

    /* 选子时钟、24 小时制 */
    R_RTC->RCR4_b.RCKSEL = 0u;
    R_RTC->RCR2_b.HR24   = 1u;

    /* 默认日期 2026-01-01 00:00:00；时间由串口 T 命令设置 */
    R_RTC->RYRCNT = to_bcd(26u);
    R_RTC->RMONCNT = to_bcd(1u);
    R_RTC->RDAYCNT = to_bcd(1u);
    R_RTC->RWKCNT  = 0u;
    R_RTC->RHRCNT  = 0u;
    R_RTC->RMINCNT = 0u;
    R_RTC->RSECCNT = 0u;

    R_RTC->RCR2_b.START = 1u;
}

static uint8_t weekday_of(uint8_t yy, uint8_t mo, uint8_t dd)
{
    static const uint8_t t[] = {0u, 3u, 2u, 5u, 0u, 3u, 5u, 1u, 4u, 6u, 2u, 4u};
    uint16_t y = (uint16_t)(2000u + yy);
    if (mo < 3u) { y--; }
    return (uint8_t)((y + y / 4u - y / 100u + y / 400u + t[mo - 1u] + dd) % 7u);
}

bool rtc_set_datetime(uint8_t yy, uint8_t mo, uint8_t dd,
                      uint8_t hh, uint8_t mm, uint8_t ss)
{
    static const uint8_t mdays[] = {31u,28u,31u,30u,31u,30u,31u,31u,30u,31u,30u,31u};
    if ((yy > 99u) || (mo < 1u) || (mo > 12u) || (dd < 1u) ||
        (hh > 23u) || (mm > 59u) || (ss > 59u))
    {
        return false;
    }
    uint8_t maxd = mdays[mo - 1u];
    if ((mo == 2u) && ((yy % 4u) == 0u)) { maxd = 29u; }
    if (dd > maxd) { return false; }

    R_RTC->RCR2_b.START = 0u;
    R_RTC->RYRCNT = to_bcd(yy);
    R_RTC->RMONCNT = to_bcd(mo);
    R_RTC->RDAYCNT = to_bcd(dd);
    R_RTC->RWKCNT  = weekday_of(yy, mo, dd);
    R_RTC->RHRCNT  = to_bcd(hh);
    R_RTC->RMINCNT = to_bcd(mm);
    R_RTC->RSECCNT = to_bcd(ss);
    R_RTC->RCR2_b.START = 1u;
    return true;
}

bool rtc_set_hms(uint8_t hh, uint8_t mm, uint8_t ss)
{
    if ((hh > 23u) || (mm > 59u) || (ss > 59u))
    {
        return false;
    }

    R_RTC->RCR2_b.START = 0u;
    R_RTC->RHRCNT = to_bcd(hh);
    R_RTC->RMINCNT = to_bcd(mm);
    R_RTC->RSECCNT = to_bcd(ss);
    R_RTC->RCR2_b.START = 1u;
    return true;
}

void rtc_get_date(uint8_t *yy, uint8_t *mo, uint8_t *dd)
{
    if (yy != 0) { *yy = from_bcd(R_RTC->RYRCNT); }
    if (mo != 0) { *mo = from_bcd(R_RTC->RMONCNT); }
    if (dd != 0) { *dd = from_bcd(R_RTC->RDAYCNT); }
}

void rtc_get_hms(uint8_t *hh, uint8_t *mm, uint8_t *ss)
{
    if (hh != 0) { *hh = from_bcd(R_RTC->RHRCNT); }
    if (mm != 0) { *mm = from_bcd(R_RTC->RMINCNT); }
    if (ss != 0) { *ss = from_bcd(R_RTC->RSECCNT); }
}
