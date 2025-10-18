#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../ui.h"
#include "ui_comp_weather.h"

LV_FONT_DECLARE(arial_40);

// 天气信息结构体
typedef struct {
    char date[20];
    char weather[50];
    char temperature[20];
} weather_info_t;

// 组件结构体定义
typedef struct {
    lv_obj_t* container;
    lv_timer_t* timer;
} weather_component_t;

// 全局变量
static weather_info_t weather_data[5];
static lv_obj_t* weather_labels[5];
static int current_display_index = 0;
static lv_timer_t* weather_timer;
// 添加组件实例的全局变量
static weather_component_t* last_weather_component = NULL;

// 函数声明
static void update_weather_display(void);
static void weather_timer_cb(lv_timer_t* timer);
void update_weather_info(int index, const char* date, const char* weather, const char* temperature);
// 修改函数声明，使其与头文件一致，返回lv_obj_t*
lv_obj_t * ui_comp_create_weather(lv_obj_t* parent);
void ui_comp_weather_update(int index, const char* date, const char* weather, const char* temperature);
void stop_weather_updates(void);
void start_weather_updates(void);
void cleanup_weather_component(void);

// 更新天气显示函数
static void update_weather_display(void)
{
    
    // 只显示当前索引的天气信息
    if (weather_labels[0] && weather_data[current_display_index].date[0] != '\0') {
        char text_buf[256];
        lv_snprintf(text_buf, sizeof(text_buf), "%s %s %s", 
                   weather_data[current_display_index].date,
                   weather_data[current_display_index].weather,
                   weather_data[current_display_index].temperature);
        lv_label_set_text(weather_labels[0], text_buf);
    } else if (weather_labels[0]) {
        lv_label_set_text(weather_labels[0], "天气信息加载中...");
    }
}

// 定时器回调函数，轮播显示不同天的天气
static void weather_timer_cb(lv_timer_t* timer)
{
    
    // 轮换显示索引
    current_display_index = (current_display_index + 1) % 5;
    update_weather_display();
}

// 异步更新天气信息的回调函数
void update_weather_info(int index, const char* date, const char* weather, const char* temperature)
{
    printf("进入update_weather_info函数: index=%d\n", index);
    
    // 参数检查
    if(index < 0 || index >= 5 || !date || !weather || !temperature) {
        printf("参数检查失败\n");
        return;
    }
    printf("参数检查通过: date=%s, weather=%s, temperature=%s\n", date, weather, temperature);
    
    // 更新天气信息到指定索引
    strncpy(weather_data[index].date, date, sizeof(weather_data[index].date) - 1);
    weather_data[index].date[sizeof(weather_data[index].date) - 1] = '\0';
    
    strncpy(weather_data[index].weather, weather, sizeof(weather_data[index].weather) - 1);
    weather_data[index].weather[sizeof(weather_data[index].weather) - 1] = '\0';
    
    strncpy(weather_data[index].temperature, temperature, sizeof(weather_data[index].temperature) - 1);
    weather_data[index].temperature[sizeof(weather_data[index].temperature) - 1] = '\0';
    
    printf("更新天气信息到索引 %d: %s: %s %s\n", index, 
           weather_data[index].date, 
           weather_data[index].weather, 
           weather_data[index].temperature);
    
    // 强制刷新显示，无论当前是否是该索引
    update_weather_display();  // 修改：强制刷新显示
    
    printf("离开update_weather_info函数\n");
}

// 修改函数定义，使其与头文件一致，返回lv_obj_t*
lv_obj_t * ui_comp_create_weather(lv_obj_t* parent)
{
    printf("开始创建天气组件\n");
    
    // 验证父对象
    if (!parent) {
        printf("父对象验证失败\n");
        return NULL;
    }
    printf("父对象验证通过\n");
    
    // 初始化所有变量和缓存
    memset(weather_data, 0, sizeof(weather_data));
    current_display_index = 0;
    memset(weather_labels, 0, sizeof(weather_labels)); // 添加初始化weather_labels数组
    printf("已初始化所有变量和缓存\n");
    
    // 创建天气容器
    lv_obj_t* cont = lv_obj_create(parent);
    if (!cont) {
        printf("创建天气容器对象失败\n");
        return NULL;
    }
    printf("成功创建天气容器对象\n");
    
    // 调整容器位置和大小以适应顶部单行显示
    // 恢复容器完整宽度，因为不再需要担心覆盖其他元素
    lv_obj_set_size(cont, LV_HOR_RES, 30);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0xf0f0f0), 0);
    lv_obj_set_style_border_width(cont, 1, 0);
    lv_obj_set_style_radius(cont, 0, 0);
    lv_obj_set_style_pad_all(cont, 5, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE); /// 禁止滚动
    lv_obj_align(cont, LV_ALIGN_TOP_MID, 0, 10);
    printf("已设置天气容器样式\n");
    
    // 创建单个天气标签用于显示当前天气
    weather_labels[0] = lv_label_create(cont);
    if (weather_labels[0]) {
        lv_label_set_long_mode(weather_labels[0], LV_LABEL_LONG_SCROLL_CIRCULAR);
        lv_label_set_text(weather_labels[0], "天气信息加载中...");
        lv_obj_set_style_text_font(weather_labels[0], &arial_40, 0);
        lv_obj_set_style_bg_color(weather_labels[0], lv_color_hex(0xe0e0e0), 0);
        lv_obj_set_style_radius(weather_labels[0], 5, 0);
        lv_obj_set_style_pad_all(weather_labels[0], 5, 0);
        lv_obj_center(weather_labels[0]);
    }
    
    // 创建定时器，每3秒切换一次显示
    weather_timer = lv_timer_create(weather_timer_cb, 3000, NULL);
    if (weather_timer) {
        printf("成功创建天气定时器 (间隔3秒)\n");
    } else {
        printf("创建天气定时器失败\n");
    }
    
    // 初始化组件实例
    if (last_weather_component == NULL) {
        last_weather_component = (weather_component_t*)malloc(sizeof(weather_component_t));
    }
    if (last_weather_component) {
        last_weather_component->container = cont;
        last_weather_component->timer = weather_timer;
    }
    
    printf("天气组件创建完成 - 所有组件初始化成功\n");
    
    // 返回创建的容器对象
    return cont;
}

// 提供外部接口用于更新天气数据
void ui_comp_weather_update(int index, const char* date, const char* weather, const char* temperature)
{
    if(index < 0 || index >= 5) return;
    
    strncpy(weather_data[index].date, date ? date : "", sizeof(weather_data[index].date) - 1);
    weather_data[index].date[sizeof(weather_data[index].date) - 1] = '\0';
    
    strncpy(weather_data[index].weather, weather ? weather : "", sizeof(weather_data[index].weather) - 1);
    weather_data[index].weather[sizeof(weather_data[index].weather) - 1] = '\0';
    
    strncpy(weather_data[index].temperature, temperature ? temperature : "", sizeof(weather_data[index].temperature) - 1);
    weather_data[index].temperature[sizeof(weather_data[index].temperature) - 1] = '\0';
    
    // 强制刷新显示
    update_weather_display();  // 修改：强制刷新显示
}

// 停止天气更新
void stop_weather_updates(void)
{
    printf("停止天气更新功能\n");
    // 简化版本，不执行任何操作
    return;
    /*// 在实际实现中，这里需要找到对应的组件实例并停止其定时器
    if (last_weather_component && last_weather_component->timer) {
        lv_timer_pause(last_weather_component->timer);
    }*/
}

// 启动天气更新
void start_weather_updates(void)
{
    printf("启动天气更新功能\n");
    // 简化版本，不执行任何操作
    return;
    /*// 在实际实现中，这里需要找到对应的组件实例并启动其定时器
    if (last_weather_component && last_weather_component->timer) {
        lv_timer_resume(last_weather_component->timer);
    }*/
}

// 添加清理函数，用于释放天气组件内存
void cleanup_weather_component(void)
{
    printf("开始清理天气组件\n");
    if (last_weather_component) {
        printf("清理天气组件资源\n");
        if (last_weather_component->timer) {
            printf("删除天气定时器\n");
            lv_timer_del(last_weather_component->timer);
            last_weather_component->timer = NULL;
        }
        if (last_weather_component->container) {
            printf("删除天气容器对象\n");
            lv_obj_del(last_weather_component->container);
            last_weather_component->container = NULL;
        }
        printf("释放天气组件内存\n");
        free(last_weather_component);
        last_weather_component = NULL;
        printf("天气组件清理完成\n");
    } else {
        printf("没有需要清理的天气组件\n");
    }
}