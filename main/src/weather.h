#ifndef WEATHER_H
#define WEATHER_H

#ifdef __cplusplus
extern "C" {
#endif

// 天气功能函数声明
int fetch_and_display_weather(void);
void init_weather_function(void);
void weather_update_timer_cb(lv_timer_t * timer); // 保留声明以避免编译错误

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif