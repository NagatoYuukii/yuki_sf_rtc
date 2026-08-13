#include "dev_rtc.h"

static struct _dev_rtc_sf_t rtc_sf = {.rtc_valid_sign = 0x00};

/**
 * @brief 软件RTC初始化
 */
void rtc_sf_software_init(void)
{
	RTC_SF_READ_INFO((unsigned char *)&rtc_sf, sizeof(struct _dev_rtc_sf_t));

	// 检查数据是否有效
	if (rtc_sf.rtc_valid_sign == 0xA5B5)	// 数据有效
	{
		/* 上电重新赋值(每次重新上电都从上一次保存的时间开始算) */
		rtc_sf.rec_tick_num 		= 0;
		rtc_sf.tick_exec_flag 		= 0;
		rtc_sf.rec_init_tick 		= RTC_SF_GET_TIMER_TICK();
		rtc_sf.rec_init_mid_tick 	= RTC_SF_GET_TIMER_TICK() + (RTC_SF_TIMER_TICK_MAX / 2);
		rtc_sf.need_save_flag		= 0;
	}
	else /*设置一个初始tick*/
	{
		rtc_sf.rtc_valid_sign			= 0xA5B5;
		rtc_sf.init_date.year 			= 2026;
		rtc_sf.init_date.month 			= 8;
		rtc_sf.init_date.day_of_month 	= 5;
		rtc_sf.init_date.day_of_week 	= 3;
		rtc_sf.init_date.hour 			= 17;
		rtc_sf.init_date.minute 		= 36;
		rtc_sf.init_date.second 		= 30;
		rtc_sf.init_date.milliseconds 	= 0;

		rtc_sf.rec_tick_num 		= 0;
		rtc_sf.tick_exec_flag 		= 0;
		rtc_sf.rec_init_tick 		= RTC_SF_GET_TIMER_TICK();
		rtc_sf.rec_init_mid_tick 	= RTC_SF_GET_TIMER_TICK() + (RTC_SF_TIMER_TICK_MAX / 2);

		rtc_sf.need_save_flag		= 0;
		//保存到flash
		RTC_SF_WARIT_INFO((unsigned char *)&rtc_sf, sizeof(struct _dev_rtc_sf_t));
	}
}

/**
 * @brief 检查当前是否是闰年
 * @param year[in]	需要检查的年份
 * @return 0不是/1是闰年
 */
static unsigned char rtc_sf_is_leap_year(unsigned short year)
{
	unsigned char leap = 0;
    if(year%4!=0)
        leap=0;
    else if(year%100!=0)
        leap=1;
    else if(year%400!=0)
        leap=1;

    return leap;
}

/**
 * @brief 获取当前星期几
 * @param[in] year 年
 * @param[in] month 月
 * @param[in] day 日
 * @return 星期几(0星期日，1星期一.....)
 */
unsigned char rtc_sf_get_cur_week(unsigned short year, unsigned char month, unsigned char day)
{
	//蔡勒公式算日期
	if (month == 1 || month == 2) year--, month += 12;
	int c = year / 100;
	int y = year - c * 100;
	int week = y + y / 4 + c / 4 - 2 * c + 26 * (month + 1) / 10 + day - 1;
	while (week < 0)
	week += 7;
	week %= 7;

	return week;
}

/**
 * @brief 更新rtc天数
 * @param date[in/out] 需要修改的时间/修改后的时间
 * @param days[in] 需要增加的天数
 * @return None
 */
static void rtc_sf_calculate_days(struct _rtc_date_t *date, unsigned int days)
{
	unsigned char month_day_table[13] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
	unsigned int tmp_days = 0;
    if (rtc_sf_is_leap_year(date->year)) {
    	month_day_table[2] = 29;	//是闰年2月有29天
    }

	while (days != 0) {
		if ((date->day_of_month + days) > month_day_table[date->month]) {
			tmp_days = month_day_table[date->month] - date->day_of_month + 1;
			date->day_of_month = 1;
			date->month++;
			if(date->month > 12)
			{
				date->month = 1;
				date->year++;
			}
		} else {
			tmp_days = days;
			date->day_of_month += days;
		}
		if (days >= tmp_days) days -= tmp_days;
		else days = 0;
	}
}

/**
 * @brief 更新rtc小时数
 * @param date[in/out] 需要修改的时间/修改后的时间
 * @param hour[in] 需要增加的小时
 * @return None
 */
static void rtc_sf_calculate_hours(struct _rtc_date_t *date, unsigned int hour)
{
	// 超过了24小时先去增加一下天数
	if (hour > 24) {
		rtc_sf_calculate_days(date, (hour / 24));
	}
	hour = (hour % 24);
	date->hour += hour;
	if(date->hour >= 24)
	{
		date->hour = date->hour - 24;
		rtc_sf_calculate_days(date, 1);
	}
}

/**
 * @brief 更新rtc分钟数
 * @param date[in/out] 需要修改的时间/修改后的时间
 * @param min[in] 需要增加的分钟
 * @return None
 */
static void rtc_sf_calculate_mins(struct _rtc_date_t *date, unsigned int min)
{
	// 超过了60分钟 先去增加一下小时数
	if (min > 60) {
		rtc_sf_calculate_hours(date, (min / 60));
	}
	min = (min % 60);
	date->minute += min;
	if(date->minute >= 60)
	{
		date->minute = date->minute - 60;
		rtc_sf_calculate_hours(date, 1);
	}
}

/**
 * @brief 更新rtc秒数
 * @param date[in/out] 需要修改的时间/修改后的时间
 * @param min[in] 需要增加的秒数
 * @return None
 */
static void rtc_sf_calculate_secs(struct _rtc_date_t *date, unsigned int secs)
{
	// 超过了60s 先去增加一下分钟数
	if (secs > 60) {
		rtc_sf_calculate_mins(date, (secs / 60));
	}
	secs = (secs % 60);
	date->second += secs;
	if(date->second >= 60)
	{
		date->second = date->second - 60;
		rtc_sf_calculate_mins(date, 1);
	}
}

/**
 * @brief 更新rtc毫秒数
 * @param date[in/out] 需要修改的时间/修改后的时间
 * @param min[in] 需要增加的毫秒数
 * @return None
 */
static void rtc_sf_calculate_mlisecs(struct _rtc_date_t *date, unsigned int msecs)
{
	// 超过了1000ms 先去增加一下s数
	if (msecs > 1000) {
		rtc_sf_calculate_secs(date, (msecs / 1000));
	}
	msecs = (msecs % 1000);
	date->milliseconds += msecs;
	if(date->milliseconds >= 1000)
	{
		date->milliseconds = date->milliseconds - 1000;
		rtc_sf_calculate_secs(date, 1);
	}
}

/**
 * @brief 更新rtc微秒数
 * @param date[in/out] 需要修改的时间/修改后的时间
 * @param min[in] 需要增加的微秒数
 * @return None
 */
static void rtc_sf_calculate_ussecs(struct _rtc_date_t *date, unsigned int usecs)
{
	// 超过了1000us 先去增加一下ms数
	if (usecs > 1000) {
		rtc_sf_calculate_mlisecs(date, (usecs / 1000));
	}
	usecs = (usecs % 1000);
	date->useconds += usecs;
	if(date->useconds >= 1000)
	{
		date->useconds = date->useconds - 1000;
		rtc_sf_calculate_mlisecs(date, 1);
	}
}

/**
 * @brief 更新rtc时间
 * @param diff[in] 时钟差值
 * @param init_date[in] 基础时间
 * @param date_buf[out] 由基础时间和差值计算出的当前时间
 * @return None
 */
static void rtc_sf_update_time(unsigned int diff, struct _rtc_date_t *init_date, struct _rtc_date_t *date_buf)
{
	unsigned char 	day 				= 0;
    unsigned char   hour				= 0;
    unsigned int   	minute				= 0;
    unsigned int   	second				= 0;
    unsigned int  	milliseconds		= 0;
    unsigned int  	useconds			= 0;
    unsigned char 	month_day_table[13] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
	unsigned int 	day_diff 			= RTC_SF_A_DAY_DIFF_TICK;
    unsigned int   	hour_diff			= RTC_SF_A_HOUR_DIFF_TICK;
    unsigned int   	minute_diff			= RTC_SF_A_MIN_DIFF_TICK;
    unsigned int   	second_diff			= RTC_SF_A_SEC_DIFF_TICK;
    unsigned int  	milliseconds_diff	= RTC_SF_A_MSEC_DIFF_TICK;

    if (rtc_sf_is_leap_year(date_buf->year)) {
    	month_day_table[2] = 29;	//是闰年2月有29天
    }

    //计算相差天数
    if(diff >= day_diff)
    {
        day = diff / day_diff;	// 不可能大于1，最大值37小时，不到2天，最大1.5天
		diff = diff - (day * day_diff);
		rtc_sf_calculate_days(date_buf, day);
    }

    //计算剩余相差小时
    if(diff >= hour_diff)
    {
        hour = diff / hour_diff;
		diff = diff - (hour * hour_diff);	// 最大24 * 115200000还未溢出
		rtc_sf_calculate_hours(date_buf, hour);
    }

    //计算相差分钟
    if(diff >= minute_diff)
    {
    	minute = diff / minute_diff;	//不可能大于60
		diff = diff - (minute * minute_diff);
		rtc_sf_calculate_mins(date_buf, minute);
    }

    //计算剩余相差秒数
    if(diff >= second_diff)
    {
		second = diff / second_diff;	//不可能大于60秒
		diff  = diff - (second * second_diff);
		rtc_sf_calculate_secs(date_buf, second);
    }

    //计算剩余相差毫秒数
    if(diff >= milliseconds_diff)
    {
		milliseconds = (RTC_SF_A_SEC_DIFF_TICK / (diff * 1000));
		diff = diff - (milliseconds * milliseconds_diff);
		rtc_sf_calculate_mlisecs(date_buf, milliseconds);
    }

    //计算剩余相差微秒数
    if(diff > 0)
    {
    	useconds = (1000000 / (RTC_SF_A_SEC_DIFF_TICK * diff));	// 计算有多少个us, 一个tick有RTC_SF_A_TICK_DIFF_USEC us
		diff = diff - diff;		//最后变为了0
		rtc_sf_calculate_ussecs(date_buf, useconds);
	}
}

/**
 * @brief rtc时钟循环,进行计算当前时间
 * @param None
 * @return None
 * @note 此函数通过控制半边沿来检测是否套圈，检测周期不能大于(RTC_SF_TIMER_TICK_MAX / 2)
 */
static void rtc_sf_calculat_loop(void)
{
	unsigned int diff_init_tick = 0, diff_mid_tick = 0, curr_tick = 0, i = 0;
	curr_tick = RTC_SF_GET_TIMER_TICK();
	diff_init_tick = curr_tick - rtc_sf.rec_init_tick;
	diff_mid_tick  = curr_tick - rtc_sf.rec_init_mid_tick;
	if (diff_init_tick >= (RTC_SF_TIMER_TICK_MAX / 2) && diff_mid_tick < (RTC_SF_TIMER_TICK_MAX / 2)) {
		rtc_sf.tick_exec_flag = 1;
	}
	if (diff_init_tick < (RTC_SF_TIMER_TICK_MAX / 2) && diff_mid_tick >= (RTC_SF_TIMER_TICK_MAX / 2)) {
		if (rtc_sf.tick_exec_flag == 1) rtc_sf.rec_tick_num++;	// 从一轮次进行跳变直接加一轮
		rtc_sf.tick_exec_flag = 0;
	}
	memcpy(&rtc_sf.curr_date, &rtc_sf.init_date, sizeof(struct _rtc_date_t));
	for (i = 0; i < rtc_sf.rec_tick_num; i++) {
		rtc_sf_update_time(RTC_SF_TIMER_TICK_MAX, &rtc_sf.init_date, &rtc_sf.curr_date);
	}
	// 计算剩余tick
	rtc_sf_update_time(curr_tick - rtc_sf.rec_init_tick, &rtc_sf.init_date, &rtc_sf.curr_date);

	/* 检查到需要保存时间 */
	if (rtc_sf.need_save_flag && RTC_SF_IS_ALLOW_WARIT()) {
		rtc_sf.need_save_flag = 0;
		struct _dev_rtc_sf_t tmp_rtc_sf;
		memcpy(&tmp_rtc_sf, &rtc_sf, sizeof(struct _dev_rtc_sf_t));
		tmp_rtc_sf.rtc_valid_sign		= 0xA5B5;
		tmp_rtc_sf.rec_tick_num 		= 0;
		tmp_rtc_sf.tick_exec_flag 		= 0;	// 这个半区溢出执行标志下次上电时一定是0
		tmp_rtc_sf.need_save_flag		= 0;
		RTC_SF_WARIT_INFO((unsigned char *)&tmp_rtc_sf, sizeof(struct _dev_rtc_sf_t));
	}
}

/**
 * @brief rtc获取当前时间和日期
 * @param date 日期buf
 * @return 一定返回0
 */
int rtc_sf_get_date(struct _rtc_date_t *date)
{
	rtc_sf.curr_date.day_of_week = rtc_sf_get_cur_week(rtc_sf.curr_date.year, rtc_sf.curr_date.month, rtc_sf.curr_date.day_of_month);
	memcpy(date, &rtc_sf.curr_date, sizeof(struct _rtc_date_t));
	return 0;
}

/**
 * @brief rtc设置当前时间和日期
 * @param date 日期buf
 * @return 一定返回0
 */
int rtc_sf_set_date(struct _rtc_date_t *date)
{
	memcpy(&rtc_sf.init_date, date, sizeof(struct _rtc_date_t));
	rtc_sf.init_date.day_of_week = rtc_sf_get_cur_week(rtc_sf.init_date.year, rtc_sf.init_date.month, rtc_sf.init_date.day_of_month);
	rtc_sf.rec_tick_num 		= 0;
	rtc_sf.tick_exec_flag 		= 0;
	rtc_sf.rec_init_tick 		= RTC_SF_GET_TIMER_TICK();
	rtc_sf.rec_init_mid_tick 	= RTC_SF_GET_TIMER_TICK() + (RTC_SF_TIMER_TICK_MAX / 2);
	// 申请保存到flash
	rtc_sf.need_save_flag 		= 1;
	return 0;
}

/**
 * @brief rtc控制循环
 * @return None
 */
void rtc_sf_ctrl_loop(void)
{
	static unsigned int loop_tick = 0;
	if (RTC_SF_TICKCHECK_MS(loop_tick, 1000)) {
		loop_tick = RTC_SF_GET_CURTICK();
		rtc_sf_calculat_loop();
	}
}
