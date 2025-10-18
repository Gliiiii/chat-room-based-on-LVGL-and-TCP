#ifndef _UI_COMP_WEATHER_H
#define _UI_COMP_WEATHER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "../ui.h"

// 天气显示组件函数声明
lv_obj_t * ui_comp_create_weather(lv_obj_t * parent);
void update_weather_info(int index, const char* date, const char* weather, const char* temperature);
void stop_weather_updates(void);
void start_weather_updates(void);
void cleanup_weather_component(void);

// 外部变量声明
extern lv_obj_t * ui_weatherContainer;
extern lv_obj_t * ui_weatherLabel;

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif