#ifndef __DEV_RTC_H
#define __DEV_RTC_H

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* 定时器计时相关 */
#if (1) // 是否是外部晶振
// 定义一个时间段内有多少个tick
#define RTC_SF_A_DAY_DIFF_TICK                  (2831155200)
#define RTC_SF_A_HOUR_DIFF_TICK                 (117964800)
#define RTC_SF_A_MIN_DIFF_TICK                  (1966080)
#define RTC_SF_A_SEC_DIFF_TICK                  (32768)
#define RTC_SF_A_MSEC_DIFF_TICK                 (32768/1000)
#else
#define RTC_SF_A_DAY_DIFF_TICK                  (2764800000)
#define RTC_SF_A_HOUR_DIFF_TICK                 (115200000)
#define RTC_SF_A_MIN_DIFF_TICK                  (1920000)
#define RTC_SF_A_SEC_DIFF_TICK                  (32000)
#define RTC_SF_A_MSEC_DIFF_TICK                 (32000/1000)
#endif
#define RTC_SF_GET_TIMER_TICK()                 // 例如 pm_get_32k_tick() 获取当前定时器tick
#define RTC_SF_TIMER_TICK_MAX                   // 例如 (0xFFFFFFFF) 定时器最大tick数, 例如32k定时器最大值为0xFFFFFFFF, 也就是2^32-1

/* 读写保存函数 */
#define RTC_SF_WARIT_INFO(info, info_len)       // 例如 dev_flash_write(DEV_RTC_INFO_ADDR, info_len, info)
#define RTC_SF_READ_INFO(info, info_buf_len)    // 例如 dev_flash_read(DEV_RTC_INFO_ADDR, info_buf_len, info)

/* <FUNC> */
#define RTC_SF_DELAY_MS(x)                      
#define RTC_SF_TICKCHECK_MS(tick,time)          // 例如 clock_time_exceed(tick, (time * 1000))
#define RTC_SF_GET_CURTICK()                    // 例如 clock_time()

/* 允许写入条件 */
#define RTC_SF_IS_ALLOW_WARIT()                 // 例如 只能在蓝牙断开时进行写入保存 ((blc_ll_getCurrentState() != BLS_LINK_STATE_CONN) ? 1 : 0)

/* rtc 时间结构体定义 */
typedef struct _rtc_date_t
{
    unsigned int  	year;
    unsigned int   	month;
    unsigned int   	day_of_month;
    unsigned int   	day_of_week;
    unsigned int   	hour;
    unsigned int   	minute;
    unsigned int   	second;
    unsigned int  	milliseconds;
    unsigned int  	useconds;
}rtc_date_t;

/* 软件rtc设备结构体 */
typedef struct _dev_rtc_sf_t
{
    unsigned short rtc_valid_sign;      // 有效标识
    struct _rtc_date_t curr_date;       // 当前时钟
    struct _rtc_date_t init_date;       // 初始时钟
    unsigned int rec_init_tick;         // 初始时钟tick
    unsigned int rec_init_mid_tick;     // 数值一定为初始时钟tick+(RTC_SF_TIMER_TICK_MAX/2)--用于铆钉是否套圈
    unsigned char tick_exec_flag;       // 当前tick在哪一半执行, 用于半圈位置检测是否套圈
    unsigned int rec_tick_num;          // 过了多少个相差tick, 每次rec_tick满了, rec_tick_num 就会++(采用两个u32在32768的时钟下可保持1784万年)
    unsigned char need_save_flag;       // 需要保存标志
}dev_rtc_sf_t;

void rtc_sf_software_init(void);
unsigned char rtc_sf_get_cur_week(unsigned short year, unsigned char month, unsigned char day);
void rtc_sf_ctrl_loop(void);
int rtc_sf_get_date(struct _rtc_date_t *date);
int rtc_sf_set_date(struct _rtc_date_t *date);

#endif /* __DEV_RTC_H */
