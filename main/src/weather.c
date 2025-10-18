#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "./http.h"
#include "./cJSON.h"
#include "../output_ui/components/ui_comp_weather.h"
#include "lvgl.h"

// 包含外部字体声明和天气组件声明
#include "../output_ui/ui.h"
LV_FONT_DECLARE(arial_40);

// 函数声明
int fetch_and_display_weather(void);
void weather_update_timer_cb(lv_timer_t * timer);
void init_weather_function(void);

// 添加用于异步更新UI的数据结构
typedef struct {
    int index;
    char date[32];
    char weather[32];
    char temperature[32];
} weather_update_data_t;

// 异步更新UI的回调函数
static void async_update_weather_info(void * userdata) {
    printf("进入异步更新回调函数\n");
    weather_update_data_t * data = (weather_update_data_t *)userdata;
    if (data) {
        printf("数据有效，准备更新UI: index=%d, date=%s, weather=%s, temperature=%s\n", 
               data->index, data->date, data->weather, data->temperature);
        // 调用更新函数前确保UI组件已初始化
        update_weather_info(data->index, data->date, data->weather, data->temperature);
        printf("UI更新完成，释放数据内存\n");
        free(data);
    } else {
        printf("错误: 异步更新数据为NULL\n");
    }
    printf("异步更新回调函数执行完毕\n");
}

// 定期更新天气的定时器回调函数
void weather_update_timer_cb(lv_timer_t * timer)
{
    // 简化版本，不执行任何操作
    (void)timer; // 避免未使用变量警告
}

// 获取天气数据并在UI中显示
int fetch_and_display_weather()
{
    printf("开始获取天气数据\n");
    char *url = "http://apis.juhe.cn/simpleWeather/query?city=%E5%B9%BF%E5%B7%9E&key=3580fbfc357ef0a2410df134e6c29413";
    http_init(url);
    http_setRawHeader("Host", "apis.juhe.cn");
    http_setRawHeader("Content-Type", "application/x-www-form-urlencoded");
    http_get();

    char *replyData;
    http_reply(&replyData);

    // 检查replyData是否为空
    if (!replyData) {
        printf("HTTP响应数据为空\n");
        return 1;
    }

    // 打印响应数据的前1000个字符用于调试
    int print_len = strlen(replyData) > 1000 ? 1000 : strlen(replyData);
    printf("HTTP响应前%d个字符:\n%.*s\n", print_len, print_len, replyData);

    // 由于http_reply现在直接返回JSON数据，我们不需要再查找HTTP头结束标记
    char *json_data = replyData;

    // 打印JSON数据的前500个字符用于调试
    print_len = strlen(json_data) > 500 ? 500 : strlen(json_data);
    printf("JSON数据前%d个字符:\n%.*s\n", print_len, print_len, json_data);

    // 解析JSON数据
    cJSON *root = cJSON_Parse(json_data);
    if (!root) {
        printf("JSON解析失败\n");
        // 打印cJSON错误信息
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            printf("错误信息: %s\n", error_ptr);
        }
        http_destory();
        return 1;
    }

    cJSON *reason = cJSON_GetObjectItem(root, "reason");
    if (reason) {
        printf("reason:%s\n", reason->valuestring);
    }

    cJSON *error_code = cJSON_GetObjectItem(root, "error_code");
    if (error_code) {
        printf("error_code:%d\n", error_code->valueint);
    }

    cJSON *result = cJSON_GetObjectItem(root, "result");
    if (!result) {
        printf("获取result失败，可能是请求参数错误或API异常\n");
        cJSON_Delete(root);
        http_destory();
        return 1;
    }

    cJSON *future = cJSON_GetObjectItem(result, "future");
    if (!future) {
        printf("获取future数据失败\n");
        cJSON_Delete(root);
        http_destory();
        return 1;
    }

    int len = cJSON_GetArraySize(future);
    printf("获取到%d天的天气预报\n", len);
    
    // 更新天气信息到UI组件
    for (int i = 0; i < len && i < 5; i++) {
        cJSON *futureItem = cJSON_GetArrayItem(future, i);
        if (futureItem) {
            cJSON *dateItem = cJSON_GetObjectItem(futureItem, "date");
            cJSON *weatherItem = cJSON_GetObjectItem(futureItem, "weather");
            cJSON *temperatureItem = cJSON_GetObjectItem(futureItem, "temperature");
            
            // 添加空指针检查
            if (dateItem && weatherItem && temperatureItem && 
                dateItem->valuestring && weatherItem->valuestring && temperatureItem->valuestring) {
                printf("[%d] %s %s %s\n", i, dateItem->valuestring, weatherItem->valuestring, temperatureItem->valuestring);
                
                // 使用异步调用更新UI，确保在主线程中执行
                weather_update_data_t * data = (weather_update_data_t *)malloc(sizeof(weather_update_data_t));
                if (data) {
                    data->index = i;
                    strncpy(data->date, dateItem->valuestring, sizeof(data->date) - 1);
                    data->date[sizeof(data->date) - 1] = '\0';
                    strncpy(data->weather, weatherItem->valuestring, sizeof(data->weather) - 1);
                    data->weather[sizeof(data->weather) - 1] = '\0';
                    strncpy(data->temperature, temperatureItem->valuestring, sizeof(data->temperature) - 1);
                    data->temperature[sizeof(data->temperature) - 1] = '\0';
                    
                    printf("准备异步更新天气信息: index=%d\n", i);
                    lv_res_t res = lv_async_call(async_update_weather_info, data);
                    if(res == LV_RES_OK) {
                        printf("已安排异步UI更新: index=%d\n", i);
                    } else {
                        printf("安排异步UI更新失败: index=%d\n", i);
                        free(data); // 释放未被使用的数据
                    }
                } else {
                    printf("错误: 无法分配内存用于异步更新\n");
                }
            } else {
                printf("警告：第%d天的天气数据不完整\n", i);
                // 打印调试信息
                if (dateItem) printf("  date: %s\n", dateItem->valuestring ? dateItem->valuestring : "NULL");
                if (weatherItem) printf("  weather: %s\n", weatherItem->valuestring ? weatherItem->valuestring : "NULL");
                if (temperatureItem) printf("  temperature: %s\n", temperatureItem->valuestring ? temperatureItem->valuestring : "NULL");
            }
        }
    }

    cJSON_Delete(root);
    http_destory();
    printf("天气数据获取和解析完成\n");

    return 0;
}

// 初始化天气功能
void init_weather_function()
{
    printf("初始化天气功能\n");
    // 只获取一次天气数据，不创建定时器
    fetch_and_display_weather();
    printf("天气功能初始化完成\n");
}