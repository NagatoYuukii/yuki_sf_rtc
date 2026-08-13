# YUKI SORTWARE RTC 简单实现的一个软件RTC时钟

编写原因：开发中使用的某个蓝牙芯片居然没有硬件rtc且读写还不能在蓝牙连接的时候进行控制否则会断。。而且没找到好用的软件rtc代码，只能手搓一个时钟了。


这是一个基于tick时钟实现的软件rtc/精度取决于tick的精度/只进行了简单测试
* 基本上可以在裸机和操作系统中运行，没有限制
* 精度取决于tick的精度理论上，因为没有数据磨损，永远都是对初始tick进行计算

### 使用方法
首先需要实现`.h`文件中的相关函数和定义
下面详细解释一下各部分含义
* 时间tick定义(根据时钟频率不同而不同)，如下面是32768HZ的时钟
```
#define RTC_SF_A_DAY_DIFF_TICK                  (2831155200)    // 一天有多少tick
#define RTC_SF_A_HOUR_DIFF_TICK                 (117964800)     // 一小时有多少tick
#define RTC_SF_A_MIN_DIFF_TICK                  (1966080)       // 一分钟有多少tick
#define RTC_SF_A_SEC_DIFF_TICK                  (32768)         // 一秒有多少tick
#define RTC_SF_A_MSEC_DIFF_TICK                 (32768/1000)    // 一毫秒有多少tick
```
* 获取时间tick函数
```
#define RTC_SF_GET_TIMER_TICK()                 // 例如 pm_get_32k_tick() 获取当前定时器tick
#define RTC_SF_TIMER_TICK_MAX                   // 例如 (0xFFFFFFFF) 定时器最大tick数, 例如32k定时器最大值为0xFFFFFFFF, 也就是2^32-1

```
* 读写保存函数/用于保存当前时间，只在每次校时的时候进行保存
```
#define RTC_SF_WARIT_INFO(info, info_len)       // 例如 dev_flash_write(DEV_RTC_INFO_ADDR, info_len, info) rtc信息保存函数
#define RTC_SF_READ_INFO(info, info_buf_len)    // 例如 dev_flash_read(DEV_RTC_INFO_ADDR, info_buf_len, info) rtc信息读取函数
```
* 时间检查相关函数
```
#define RTC_SF_DELAY_MS(x)                      // 延时函数，可以不进行实现，代码中未使用只是预留而已
#define RTC_SF_TICKCHECK_MS(tick,time)          // 例如 clock_time_exceed(tick, (time * 1000)) 时间抵达检测函数，判断某个tick有没有到这个ms
#define RTC_SF_GET_CURTICK()                    // 例如 clock_time()    // 获取当前tick
```
* 写入条件函数/这个函数是为了有些情况不允许保存数据，只能在条件允许的情况下保存，这里进行一个宏定义，如果不需要，置为1即可
```
#define RTC_SF_IS_ALLOW_WARIT()                 // 例如 只能在蓝牙断开时进行写入保存 ((blc_ll_getCurrentState() != BLS_LINK_STATE_CONN) ? 1 : 0)
```
* 在上电时运行软件初始化，然后在运行时将loop放入while中进行循环轮询
```
    rtc_sf_software_init();
    while(1) {
        rtc_sf_ctrl_loop();
    }
```

