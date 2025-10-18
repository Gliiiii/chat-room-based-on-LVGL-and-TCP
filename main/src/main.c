/**
 * @file main.c
 * @example main.c
 * @brief Main file of the project.
 */
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>  // 添加这一行以支持int8_t类型
// =========

#include <lvgl.h>
#include <lv_drivers/display/monitor.h>
#include <lv_drivers/indev/mouse.h>
#include <lv_drivers/indev/keyboard.h>
#include <lv_drivers/indev/mousewheel.h>

// =========

/**
 * @file main
 *
 */

/*********************
 *      INCLUDES
 *********************/
#ifndef _DEFAULT_SOURCE
# define _DEFAULT_SOURCE /* needed for usleep() */
#endif
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include "lv_drv_conf.h"
#include "lvgl/lvgl.h"
#include "lvgl/examples/lv_examples.h"
#include "lvgl/demos/lv_demos.h"
#include <time.h>
#include <sys/time.h>

#include <stdio.h>
#include <sys/types.h> /* See NOTES */
#include <sys/socket.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <stdlib.h>
#include <errno.h>
#include <stddef.h>  // 添加这个头文件以确保size_t可用

// 使用LVGL标准方式声明中文字体
LV_FONT_DECLARE(arial_40);

#include "output_ui/ui.h"
// 包含天气组件头文件
#include "../output_ui/components/ui_comp_weather.h"

// 天气功能相关函数声明
int fetch_and_display_weather(void);
void init_weather_function(void);
void weather_update_timer_cb(lv_timer_t * timer);

// 添加函数原型声明以解决警告
void screen_change_async(void * user_data);
void * recv_from_server_routine(void * args);
void user_item_click_event_handler(lv_event_t * e);
uint32_t custom_tick_get(void);
void log_print(const char * buf);
void refresh_ui_UesrList(void);
void refresh_ui_MsgList(void);
// 添加这两个函数的前置声明以解决隐式声明警告
static void save_messages_to_file(void);
void load_history_after_login(void);

#if USE_SDL
  #define SDL_MAIN_HANDLED /*To fix SDL's "undefined reference to WinMain" issue*/
  #include <SDL2/SDL.h>
  #include "lv_drivers/sdl/sdl.h"
#elif USE_X11
  #include "lv_drivers/x11/x11.h"
#endif
// #include "lv_drivers/display/monitor.h"
// #include "lv_drivers/indev/mouse.h"
// #include "lv_drivers/indev/keyboard.h"
// #include "lv_drivers/indev/mousewheel.h




/* 将时间戳转换为毫秒 */
uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }

    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms;
    now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;

    return time_ms;
}

// 日志打印函数
void log_print(const char * buf)
{
    printf("%s", buf);
    fflush(stdout);
}

#define SERVER_IP "192.168.73.89"
#define SERVER_PORT 11111

int sockfd = -1;              // 套接字
int target_fd = 0;           // 聊天目标用户FD，-1表示群发
char current_username[32] = ""; // 当前登录的用户名
int login_success_flag = 0;
int message_count = 0;  // 定义消息计数变量

// 正确初始化online_list数组
char * online_list[1024] = {0};  // 初始化所有指针为NULL
int online_count = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; // 静态初始化互斥锁
pthread_cond_t cond   = PTHREAD_COND_INITIALIZER;  // 静态初始化条件变量

// MsgList_t 结构体已在上面定义，这里不再重复定义
// ChatMessage_t 结构体已在上面定义，这里不再重复声明

ChatMessage_t chat_messages[100];  // 定义消息存储数组
/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void hal_init(void);
static void hal_deinit(void);
// static void* tick_thread(void *data);

/**********************
 *  STATIC VARIABLES
 **********************/
static pthread_t thr_tick;    /* thread */
static bool end_tick = false; /* flag to terminate thread */

// 添加消息文件路径常量
#define MESSAGE_FILE "/mnt/hgfs/code/lv_port_pc_vscode-master/ui/chat_messages.txt"

// 添加tick_thread函数的实现
static void* tick_thread(void *data)
{
    (void)data;

    while(!end_tick) {
        usleep(5 * 1000);   /*Sleep for 5 millisecond*/
        lv_tick_inc(5);      /*Tell LVGL that 5 milliseconds were elapsed*/
    }

    return NULL;
}

static void hal_deinit(void)
{
  end_tick = true;
  pthread_join(thr_tick, NULL);

#if USE_SDL
  // nop
#elif USE_X11
  lv_x11_deinit();
#endif
}

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *      VARIABLES
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * ui_UesrList;
void refresh_ui_UesrList()
{
    if(!ui_UesrList) return;
    
    lv_obj_clean(ui_UesrList); // 高效删除所有子项，保留列表本身

    const char* preset_users[] = {
        "群聊",
        "alice",
        "bob", 
        "charlie",
        "david",
        "eva"
    };
    const int user_fds[] = {-1, 1, 2, 3, 4, 5};
    const int total_users = 6;

    // 启用滚动功能
    lv_obj_set_scrollbar_mode(ui_UesrList, LV_SCROLLBAR_MODE_AUTO);
    
    for(int i = 0; i < total_users; i++) {
        lv_obj_t * user_item = lv_obj_create(ui_UesrList);
        lv_obj_remove_style_all(user_item);
        lv_obj_set_width(user_item, 152);
        lv_obj_set_height(user_item, 60);
        lv_obj_set_x(user_item, 8);
        lv_obj_set_y(user_item, 10 + i * 70);
        lv_obj_set_align(user_item, LV_ALIGN_TOP_LEFT);
        lv_obj_clear_flag(user_item, LV_OBJ_FLAG_SCROLLABLE);

        bool is_online = false;
        char user_addr[64] = "offline";
        char online_name[32] = "";

        // 群聊特殊处理
        if(i == 0) {
            // 群聊始终在线
            is_online = true;
            strcpy(user_addr, "group");
        } else {
            for(int j = 0; j < online_count; j++) {
                int online_fd;
                char online_addr[64];
                
                int sscanf_res = sscanf(online_list[j], "%d,%[^,],%s", &online_fd, online_name, online_addr);
                if(sscanf_res == 3 && strcmp(online_name, preset_users[i]) == 0) {
                    is_online = true;
                    strcpy(user_addr, online_addr);
                    break;
                }
            }
        }

        // 设置用户项背景颜色 - 根据状态设置不同颜色
        if (i == 0 && target_fd == -1) {
            // 群聊且当前在群聊界面，显示粉蓝色背景
            lv_obj_set_style_bg_color(user_item, lv_color_hex(0xB0E0E6), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else if (strcmp(preset_users[i], current_username) == 0) {
            // 当前登录用户显示红色背景
            lv_obj_set_style_bg_color(user_item, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else if (!is_online) {
            // 未登录用户显示白色背景
            lv_obj_set_style_bg_color(user_item, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else if (target_fd == user_fds[i]) {
            // 当前聊天对象显示粉蓝色背景
            lv_obj_set_style_bg_color(user_item, lv_color_hex(0xB0E0E6), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else if (i == 0) {
            // 群聊未选中时显示粉红色
            lv_obj_set_style_bg_color(user_item, lv_color_hex(0xF9DADA), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else {
            // 其他在线用户显示粉色背景
            lv_obj_set_style_bg_color(user_item, lv_color_hex(0xF9DADA), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        
        lv_obj_set_style_bg_opa(user_item, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

        lv_obj_set_user_data(user_item, (void*)(intptr_t)user_fds[i]);
        lv_obj_add_event_cb(user_item, user_item_click_event_handler, LV_EVENT_CLICKED, NULL);

        lv_obj_t * name_label = lv_label_create(user_item);
        lv_obj_set_width(name_label, LV_SIZE_CONTENT);
        lv_obj_set_height(name_label, LV_SIZE_CONTENT);
        lv_obj_set_x(name_label, 7);
        lv_obj_set_y(name_label, -13);
        lv_obj_set_align(name_label, LV_ALIGN_LEFT_MID);
        lv_label_set_text(name_label, preset_users[i]);

        // 明确指定使用中文字体
        lv_obj_set_style_text_font(name_label, &arial_40, LV_PART_MAIN | LV_STATE_DEFAULT);

        lv_obj_t * port_label = lv_label_create(user_item);
        lv_obj_set_width(port_label, LV_SIZE_CONTENT);
        lv_obj_set_height(port_label, LV_SIZE_CONTENT);
        lv_obj_set_x(port_label, 0);
        lv_obj_set_y(port_label, 14);
        lv_obj_set_align(port_label, LV_ALIGN_LEFT_MID);
        lv_label_set_text(port_label, is_online ? user_addr : "offline");

        // 明确指定使用中文字体
        lv_obj_set_style_text_font(port_label, &arial_40, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

extern lv_obj_t * ui_MsgList;  // 引用UI生成代码中的ui_MsgList

// 根据当前数组刷新消息列表
void refresh_ui_MsgList()
{
    printf("刷新消息列表: 当前消息数量=%d, target_fd=%d\n", message_count, target_fd);
    printf("ui_MsgList指针地址: %p\n", ui_MsgList);
    printf("[DEBUG] 使用target_fd=%d来过滤显示的消息\n", target_fd);
    if(!ui_MsgList) {
        printf("错误: ui_MsgList未初始化或已销毁\n");
        return;
    }
    
    // 检查ui_MsgList对象是否有效
    if(lv_obj_is_valid(ui_MsgList) == false) {
        printf("错误: ui_MsgList对象无效\n");
        return;
    }
    
    printf("开始清理消息列表\n");
    lv_obj_clean(ui_MsgList); // 高效删除所有子项，保留列表本身
    printf("消息列表清理完成\n");

    // 打印所有存储的消息
    printf("当前存储的所有消息:\n");
    for(int i = 0; i < message_count; i++) {
        if (i >= 100) {  // 防止访问超出数组边界
            printf("警告: 消息索引超出范围\n");
            break;
        }
        
        ChatMessage_t * msg = &chat_messages[i];
        // 添加对消息结构体字段的安全检查
        if (msg) {
            printf("  消息[%d]: is_self=%d, from_fd=%d, from_name=%s, message=%s, target_fd=%d\n", 
                   i, msg->is_self, msg->from_fd, 
                   msg->from_name ? msg->from_name : "NULL", 
                   msg->message ? msg->message : "NULL",
                   msg->target_fd);
        } else {
            printf("  消息[%d]: 指针为NULL\n", i);
        }
    }

    // 只显示当前聊天对象的消息或自己发送给当前聊天对象的消息
    int display_index = 0;
    for(int i = 0; i < message_count && i < 100; i++)  // 添加边界检查
    {
        ChatMessage_t * msg = &chat_messages[i];
        
        // 检查消息指针是否有效
        if (!msg) {
            printf("警告: 消息指针为NULL，索引=%d\n", i);
            continue;
        }
        
        // 检查消息字段是否有效
        if (!msg->from_name || !msg->message) {
            printf("警告: 消息字段为NULL，索引=%d\n", i);
            continue;
        }

        // 添加调试信息：打印 from_name 是否有效
        printf("消息[%d]: from_name='%s', is_self=%d, from_fd=%d, target_fd=%d\n", 
               i, msg->from_name, msg->is_self, msg->from_fd, msg->target_fd);

        // 消息过滤逻辑
        int should_display = 0;
        
        // 判断是否为自己发送的消息，基于用户名比较而不是is_self字段
        int is_self_message = (strcmp(msg->from_name, current_username) == 0);
        
        // 群聊界面显示规则
        if (target_fd == -1) {
            printf("[DEBUG] 当前处于群聊模式 (target_fd=-1)\n");
            // 在群聊界面只显示群发消息
            if (msg->target_fd == -1) {
                should_display = 1;
                printf("[DEBUG] 显示群聊消息\n");
            }
        } 
        // 私聊界面显示规则
        else {
            printf("[DEBUG] 当前处于私聊模式 (target_fd=%d)\n", target_fd);
            // 修正消息过滤逻辑，确保显示与当前聊天对象相关的所有消息
            // 包括：我发给TA的消息，TA发给我的消息，以及系统消息
            if ((msg->from_fd == target_fd && msg->target_fd == target_fd) ||     // 接收自目标用户的消息（群聊格式）
                (msg->from_fd == target_fd && msg->target_fd == 5) ||             // 接收自目标用户的消息（alice->eva）
                (is_self_message && msg->target_fd == target_fd) ||               // 自己发送给目标用户的消息
                (is_self_message && msg->from_fd == 5 && msg->target_fd == target_fd) || // 自己发送给目标用户的消息(另一种情况)
                msg->from_fd == 0) {                                              // 系统消息总是显示
                should_display = 1;
                printf("[DEBUG] 显示与用户%d的私聊消息\n", target_fd);
            }
        }
        
        if(should_display) {
            if(is_self_message && msg->from_fd == -1) {  // 自己发送的群发消息
                // 自己发送的群发消息，靠右显示
                lv_obj_t * msg_item_my = lv_obj_create(ui_MsgList);
                if (!msg_item_my) continue;
                lv_obj_remove_style_all(msg_item_my);
                lv_obj_set_width(msg_item_my, 289);
                lv_obj_set_height(msg_item_my, 50);
                lv_obj_set_x(msg_item_my, -14);
                lv_obj_set_y(msg_item_my, 10 + display_index * 60);
                lv_obj_set_align(msg_item_my, LV_ALIGN_TOP_RIGHT);
                lv_obj_clear_flag(msg_item_my, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                lv_obj_set_style_bg_color(msg_item_my, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_bg_opa(msg_item_my, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

                lv_obj_t * name_label = lv_label_create(msg_item_my);
                if (!name_label) {
                    lv_obj_del(msg_item_my);
                    continue;
                }
                lv_obj_set_width(name_label, LV_SIZE_CONTENT);
                lv_obj_set_height(name_label, LV_SIZE_CONTENT);
                lv_obj_set_x(name_label, -30);
                lv_obj_set_y(name_label, 0);
                lv_obj_set_align(name_label, LV_ALIGN_TOP_RIGHT);
                lv_label_set_text(name_label, current_username);  // 使用实际用户名替代"Me"

                lv_obj_t * msg_label = lv_label_create(msg_item_my);
                if (!msg_label) {
                    lv_obj_del(msg_item_my);
                    continue;
                }
                lv_obj_set_width(msg_label, 240);
                lv_obj_set_height(msg_label, LV_SIZE_CONTENT);
                lv_obj_set_x(msg_label, -8);
                lv_obj_set_y(msg_label, 10);
                lv_obj_set_align(msg_label, LV_ALIGN_LEFT_MID);
                lv_label_set_text(msg_label, msg->message);
                lv_obj_set_style_text_align(msg_label, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
            } else if(is_self_message) {
                // 自己发送的消息，靠右显示
                lv_obj_t * msg_item_my = lv_obj_create(ui_MsgList);
                if (!msg_item_my) continue;
                lv_obj_remove_style_all(msg_item_my);
                lv_obj_set_width(msg_item_my, 289);
                lv_obj_set_height(msg_item_my, 50);
                lv_obj_set_x(msg_item_my, -14);
                lv_obj_set_y(msg_item_my, 10 + display_index * 60);
                lv_obj_set_align(msg_item_my, LV_ALIGN_TOP_RIGHT);
                lv_obj_clear_flag(msg_item_my, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                lv_obj_set_style_bg_color(msg_item_my, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_bg_opa(msg_item_my, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

                lv_obj_t * name_label = lv_label_create(msg_item_my);
                if (!name_label) {
                    lv_obj_del(msg_item_my);
                    continue;
                }
                lv_obj_set_width(name_label, LV_SIZE_CONTENT);
                lv_obj_set_height(name_label, LV_SIZE_CONTENT);
                lv_obj_set_x(name_label, -30);
                lv_obj_set_y(name_label, 0);
                lv_obj_set_align(name_label, LV_ALIGN_TOP_RIGHT);
                lv_label_set_text(name_label, current_username);  // 使用实际用户名替代"Me"

                lv_obj_t * msg_label = lv_label_create(msg_item_my);
                if (!msg_label) {
                    lv_obj_del(msg_item_my);
                    continue;
                }
                lv_obj_set_width(msg_label, 240);
                lv_obj_set_height(msg_label, LV_SIZE_CONTENT);
                lv_obj_set_x(msg_label, -8);
                lv_obj_set_y(msg_label, 10);
                lv_obj_set_align(msg_label, LV_ALIGN_LEFT_MID);
                lv_label_set_text(msg_label, msg->message);
                lv_obj_set_style_text_align(msg_label, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
            } else {
                // 接收到的消息，靠左显示
                lv_obj_t * msg_item = lv_obj_create(ui_MsgList);
                if (!msg_item) continue;
                lv_obj_remove_style_all(msg_item);
                lv_obj_set_width(msg_item, 289);
                lv_obj_set_height(msg_item, 50);
                lv_obj_set_x(msg_item, 11);
                lv_obj_set_y(msg_item, 10 + display_index * 60);
                lv_obj_set_align(msg_item, LV_ALIGN_TOP_LEFT);
                lv_obj_clear_flag(msg_item, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                lv_obj_set_style_bg_color(msg_item, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_bg_opa(msg_item, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

                lv_obj_t * name_label = lv_label_create(msg_item);
                if (!name_label) {
                    lv_obj_del(msg_item);
                    continue;
                }
                lv_obj_set_width(name_label, LV_SIZE_CONTENT);
                lv_obj_set_height(name_label, LV_SIZE_CONTENT);
                lv_obj_set_x(name_label, 0);
                lv_obj_set_y(name_label, 0);
                lv_obj_set_align(name_label, LV_ALIGN_TOP_LEFT);
                // 确保 from_name 不为空
                if (msg->from_name && strlen(msg->from_name) > 0) {
                    lv_label_set_text(name_label, msg->from_name);
                    printf("设置发送者标签: %s\n", msg->from_name);
                } else {
                    // 改为使用当前用户名作为默认值
                    lv_label_set_text(name_label, current_username);
                    printf("发送者名称为空，使用默认值 '%s'\n", current_username);
                }

                lv_obj_t * msg_label = lv_label_create(msg_item);
                if (!msg_label) {
                    lv_obj_del(msg_item);
                    continue;
                }
                lv_obj_set_width(msg_label, 225);
                lv_obj_set_height(msg_label, LV_SIZE_CONTENT);
                lv_obj_set_x(msg_label, 10);
                lv_obj_set_y(msg_label, 9);
                lv_obj_set_align(msg_label, LV_ALIGN_LEFT_MID);
                lv_label_set_text(msg_label, msg->message);
            }
            
            display_index++;
        }
    }
    
    printf("总共显示消息数量: %d\n", display_index);

    // 滚动到最新消息
    if(display_index > 0) {
        lv_obj_t* last_child = lv_obj_get_child(ui_MsgList, -1);
        if(last_child) {
            printf("滚动到最新消息\n");
            lv_obj_scroll_to_view_recursive(last_child, LV_ANIM_ON);
        }
    }
    
    printf("消息列表刷新完成\n");
}

// 异步回调函数（在主线程执行）
void screen_change_async(void * user_data)
{
    // 在这里执行屏幕切换（主线程环境）
    _ui_screen_change(&ui_Screen2, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_Screen2_screen_init);
}

void * recv_from_server_routine(void * args)
{
    pthread_detach(pthread_self()); // 设置了线程的分离属性
    printf("recv子线程 start\n");

    char recv_buffer[4096] = {0};  // 增大接收缓冲区
    int buffer_pos = 0;            // 缓冲区当前位置

    // 服务器向客户端发送数据
    while(1) 
    {
        char buf[1024] = {0};
        int recv_res   = recv(sockfd, buf, sizeof(buf)-1, 0);//获取字节数

        if(recv_res < 0) 
        {
            printf("recv error: %s\n", strerror(errno));
            break; // 出错时应该退出循环
        }

        if(recv_res == 0) // 服务器断开连接
        {
            printf("服务器断开连接\n");
            break; // 服务器断开连接时应该退出循环
        }

        // 检查是否会超出缓冲区
        if (buffer_pos + recv_res >= sizeof(recv_buffer)) {
            printf("接收缓冲区溢出，重置缓冲区\n");
            buffer_pos = 0;
        }

        // 将接收到的数据添加到缓冲区
        memcpy(recv_buffer + buffer_pos, buf, recv_res);
        buffer_pos += recv_res;
        recv_buffer[buffer_pos] = '\0';
        
        printf("缓冲区内容: %s\n", recv_buffer);
        
        // 处理缓冲区中的完整消息
        char *msg_start = recv_buffer;
        char *msg_end;
        
        while((msg_end = strstr(msg_start, "\n")) != NULL) 
        {
            // 找到一个完整的消息
            char msg_copy[1024] = {0};
            int msg_len = msg_end - msg_start;
            if (msg_len >= sizeof(msg_copy)) {
                msg_len = sizeof(msg_copy) - 1;
            }
            strncpy(msg_copy, msg_start, msg_len);
            msg_copy[msg_len] = '\0';
            
            msg_start = msg_end + 1;

            // 跳过空消息
            if(strlen(msg_copy) == 0) continue;

            // 解析消息
            int from_fd; // 消息来源客户端的connectfd
            char msg_content[1024] = {0};
            int sscanf_res = sscanf(msg_copy, "%d:%[^\n]", &from_fd, msg_content); // 修复：使用%[^\n]获取整行消息内容
            printf("解析消息: 原始消息='%s', 解析结果=%d, from_fd=%d, msg='%s'\n", msg_copy, sscanf_res, from_fd, msg_content);

            if(sscanf_res != 2) 
            {
                printf("普通消息: %s\n", msg_copy); // 不是转发的消息 是服务器给客户端的响应 直接打印
                
                // 特殊处理欢迎消息，避免多次刷新UI
                // 检查是否是欢迎消息的一部分
                if (strstr(msg_copy, "欢迎加入聊天室") != NULL || 
                    strstr(msg_copy, "使用格式") != NULL ||
                    strstr(msg_copy, "群发") != NULL ||
                    strstr(msg_copy, "私聊") != NULL) {
                        // 检测到欢迎消息，直接跳过处理
                        printf("检测到欢迎消息，直接跳过处理\n");
                        continue;
                    }
                
                // 对于普通消息，我们也存储到消息列表中
                if(message_count < 100) 
                {
                    chat_messages[message_count].from_fd = 0;  // 普通消息来源为0
                    // 使用strncpy并确保字符串以null结尾，考虑message字段的实际大小
                    strncpy(chat_messages[message_count].message, msg_copy, sizeof(chat_messages[message_count].message) - 1);
                    chat_messages[message_count].message[sizeof(chat_messages[message_count].message) - 1] = '\0';
                    
                    strncpy(chat_messages[message_count].from_name, "System", sizeof(chat_messages[message_count].from_name) - 1);
                    chat_messages[message_count].from_name[sizeof(chat_messages[message_count].from_name) - 1] = '\0';
                    
                    chat_messages[message_count].is_self = 0; // 系统消息不是自己发送的
                    chat_messages[message_count].target_fd = 0; // 系统消息target_fd为0
                    message_count++;
                    printf("收到系统消息，存储到索引: %d\n", message_count-1);
                }
                
                // 异步通知主线程刷新消息列表
                printf("调用消息列表刷新\n");
                lv_async_call((lv_async_cb_t)refresh_ui_MsgList, NULL);
            } 
            else 
            {
                printf("解析到格式正确的消息: from_fd=%d, msg='%s'\n", from_fd, msg_content);
                // -2:xxx  -2登录 -3注册  -4在线列表更新
                if(from_fd == -2) // 登录的回复
                {
                    // 修复：正确处理消息内容，去除可能的换行符和回车符
                    // 使用更安全的方式比较消息内容
                    printf("登录响应: from_fd=%d, msg=%s\n", from_fd, msg_content);
                    if(strcmp(msg_content, "login_success") == 0 || 
                       (strlen(msg_content) >= 13 && strncmp(msg_content, "login_success", 13) == 0)) 
                    {
                        printf("登录成功=====\n");
                        // 登录成功后加载历史消息
                        load_history_after_login();
                        // 关键：通过 lv_async_call 向主线程发送 UI 操作请求
                        lv_async_call(screen_change_async, NULL);
                        printf("跳转到 聊天页面=====\n");
                    } 
                    else 
                    {
                        printf("登录响应: %s\n", msg_content);
                    }
                }

                else if(from_fd == -4) 
                {
                    printf("收到在线列表 %s\n", msg_content);
                    
                    // 第一步：清空之前的在线列表，释放内存
                    for(int i = 0; i < online_count && i < 1024; i++) 
                    {
                        if(online_list[i] != NULL) 
                        {
                            free(online_list[i]);
                            online_list[i] = NULL; // 设置为 NULL，防止重复释放
                        }
                    }
                    online_count = 0;
                    
                    // 检查消息是否为空或只包含空白字符
                    bool is_empty = true;
                    for(int i = 0; msg_content[i] != '\0'; i++) {
                        if(msg_content[i] != ' ' && msg_content[i] != '\t' && msg_content[i] != '\n' && msg_content[i] != '\r') {
                            is_empty = false;
                            break;
                        }
                    }
                    
                    if(is_empty) {
                        lv_async_call((lv_async_cb_t)refresh_ui_UesrList, NULL);
                        continue;
                    }
                    
                    // 复制消息内容，避免strtok修改原缓冲区
                    char *temp_msg = strdup(msg_content);
                    if(temp_msg == NULL) {
                        printf("内存分配失败\n");
                        continue;
                    }

                    // 使用strtok解析在线用户列表
                    char *token = strtok(temp_msg, "|");
                    while(token != NULL) 
                    {
                        // 确保token不为空且长度大于0
                        if(token != NULL && strlen(token) > 0) 
                        {
                            // 确保不会超出数组边界
                            if(online_count < 1024) {
                                online_list[online_count] = malloc(strlen(token) + 1);
                                if(online_list[online_count] != NULL) 
                                {
                                    strcpy(online_list[online_count], token);
                                    printf("添加在线用户[%d]: %s\n", online_count, token);
                                    online_count++;
                                } 
                                else 
                                {
                                    printf("内存分配失败 for: %s\n", token);
                                }
                            } else {
                                printf("在线用户数量已达上限\n");
                                break;
                            }
                        }
                        token = strtok(NULL, "|");
                    }
                    free(temp_msg); // 释放 temp_msg 内存
                    
                    // 打印拆分结果
                    printf("拆分后共 %d 个元素：\n", online_count);
                    for(int i = 0; i < online_count; i++) {
                        printf("[%d]: %s\n", i, online_list[i]);
                    }

                    // 子线程中更新数组后，异步通知主线程刷新
                    lv_async_call((lv_async_cb_t)refresh_ui_UesrList, NULL); // 主线程执行刷新
                }

                 // 修改：处理群发消息 (-1:sender_preset_id:message)
                else if(from_fd == -1) 
                {
                    int sender_preset_id;
                    char actual_msg_content[1024] = {0};
                    int group_sscanf_res = sscanf(msg_content, "%d:%[^\n]", &sender_preset_id, actual_msg_content);
                    
                    if(group_sscanf_res == 2) {
                        printf("解析到群发消息: sender_preset_id=%d, msg='%s'\n", sender_preset_id, actual_msg_content);
                        
                        // 查找发送者的名字
                        char from_name[32] = "未知用户";
                        for(int i = 0; i < online_count; i++) 
                        {
                            if(online_list[i] == NULL) continue;
                            
                            int user_preset_id;
                            char user_name[32] = {0};
                            char user_addr[64] = {0};
                            int res = sscanf(online_list[i], "%d,%[^,],%s", &user_preset_id, user_name, user_addr);
                            if(res == 3 && user_preset_id == sender_preset_id) 
                            {
                                strcpy(from_name, user_name);
                                break;
                            }
                        }
                        
                        // 判断是否是自己发送的消息
                        int is_self_msg = (strcmp(current_username, from_name) == 0);

                        // 正确设置 from_fd 为 sender_preset_id
                        if(message_count < 100) 
                        {
                            chat_messages[message_count].from_fd = sender_preset_id;  // ✅ 正确设置为发送者 preset_id
                            strncpy(chat_messages[message_count].message, actual_msg_content, sizeof(chat_messages[message_count].message) - 1);
                            chat_messages[message_count].message[sizeof(chat_messages[message_count].message) - 1] = '\0';
                            
                            strncpy(chat_messages[message_count].from_name, from_name, sizeof(chat_messages[message_count].from_name) - 1);
                            chat_messages[message_count].from_name[sizeof(chat_messages[message_count].from_name) - 1] = '\0';
                            chat_messages[message_count].target_fd = -1; // 群聊消息target_fd为-1
                            chat_messages[message_count].is_self = is_self_msg;
                            message_count++;
                            printf("收到群发消息: [%s]: %s\n", from_name, actual_msg_content);
                        }
                        
                        save_messages_to_file();
                        lv_async_call((lv_async_cb_t)refresh_ui_MsgList, NULL);
                    } else {
                        printf("群发消息格式错误: %s\n", msg_content);
                    }
                }

else if(from_fd >= 0) 
                {
                    // 去除换行符
                    size_t content_len = strlen(msg_content);
                    while(content_len > 0 && (msg_content[content_len-1] == '\n' || msg_content[content_len-1] == '\r')) {
                        msg_content[--content_len] = '\0';
                    }
                    
                    if(content_len == 0) continue;

                    // 查找发送者名字
                    char from_name[32] = "未知用户";
                    for(int i = 0; i < online_count; i++) 
                    {
                        if(online_list[i] == NULL) continue;
                        
                        int user_preset_id;
                        char user_name[32] = {0};
                        char user_addr[64] = {0};
                        int res = sscanf(online_list[i], "%d,%[^,],%s", &user_preset_id, user_name, user_addr);
                        if(res == 3 && user_preset_id == from_fd) 
                        {
                            strcpy(from_name, user_name);
                            break;
                        }
                    }

                    // 判断是否是自己发送的消息
                    int is_self_msg = (strcmp(current_username, from_name) == 0);

                    // 存储消息：from_fd 应为发送者的 preset_id（即 from_fd）
                    if(message_count < 100) 
                    {
                        chat_messages[message_count].from_fd = from_fd;  // ✅ 正确使用 from_fd
                        strncpy(chat_messages[message_count].message, msg_content, sizeof(chat_messages[message_count].message) - 1);
                        chat_messages[message_count].message[sizeof(chat_messages[message_count].message) - 1] = '\0';
                        
                        strncpy(chat_messages[message_count].from_name, from_name, sizeof(chat_messages[message_count].from_name) - 1);
                        chat_messages[message_count].from_name[sizeof(chat_messages[message_count].from_name) - 1] = '\0';
                        
                        // 对于私聊消息，target_fd应该是当前用户的preset_id，这样双方都能看到消息
                        // 查找当前用户的preset_id
                        int current_user_fd = -1;
                        for(int i = 0; i < online_count; i++) {
                            if(online_list[i] != NULL) {
                                int user_preset_id;
                                char user_name[32] = {0};
                                char user_addr[64] = {0};
                                int res = sscanf(online_list[i], "%d,%[^,],%s", &user_preset_id, user_name, user_addr);
                                if(res == 3 && strcmp(user_name, current_username) == 0) {
                                    current_user_fd = user_preset_id;
                                    break;
                                }
                            }
                        }
                        
                        // 设置target_fd为当前用户的preset_id，确保在接收方界面也能显示
                        chat_messages[message_count].target_fd = current_user_fd;
                        chat_messages[message_count].is_self = is_self_msg;
                        message_count++;
                        printf("收到私聊消息: [%s]: %s (target_fd=%d)\n", from_name, msg_content, current_user_fd);
                    }
                    
                    save_messages_to_file();
                    lv_async_call((lv_async_cb_t)refresh_ui_MsgList, NULL);
                }

                else 
                {
                    // 处理其他类型的消息（如欢迎信息等）
                    printf("收到其他类型消息: %s\n", msg_copy);
                }
            }
        }
        
        // 将未处理的数据移到缓冲区开始位置
        if(msg_start != recv_buffer) {
            int remaining = buffer_pos - (msg_start - recv_buffer);
            if(remaining > 0 && remaining < sizeof(recv_buffer)) {  // 添加边界检查
                memmove(recv_buffer, msg_start, remaining);
                buffer_pos = remaining;
            } else {
                buffer_pos = 0;
            }
        } else {
            // 如果没有处理任何消息，确保缓冲区不会无限增长
            if(buffer_pos >= sizeof(recv_buffer) - 1) {
                printf("接收缓冲区已满，重置缓冲区\n");
                buffer_pos = 0;
            }
        }
    }
    
    printf("recv子线程 end\n");
    return NULL;
}

// 添加从文件加载消息的函数
static void load_messages_from_file(void)
{
    FILE *fp = fopen(MESSAGE_FILE, "r");
    if(fp == NULL) {
        printf("消息文件不存在或无法打开\n");
        // 如果文件不存在，创建一个空文件
        fp = fopen(MESSAGE_FILE, "w");
        if(fp != NULL) {
            printf("已创建新的消息文件: %s\n", MESSAGE_FILE);
            fprintf(fp, "0\n"); // 写入消息计数0
            fclose(fp);
        } else {
            printf("创建消息文件失败\n");
        }
        return;
    }
    
    // 读取消息数量
    int count;
    if(fscanf(fp, "%d", &count) != 1) {
        printf("读取消息数量失败\n");
        fclose(fp);
        return;
    }
    
    // 清空现有消息
    message_count = 0;
    
    // 读取每条消息
    for(int i = 0; i < count && i < 100; i++) {
        if(message_count >= 100) break;
        
        int from_fd, is_self;
        // 修改变量名避免与全局变量冲突
        int msg_target_fd;
        char from_name[32] = {0};
        char message[512] = {0};
        
        // 修改读取格式，正确解析target_fd（现在使用msg_target_fd）
        if(fscanf(fp, "%d,%d,%31[^,],%511[^,],%d", &from_fd, &is_self, from_name, message, &msg_target_fd) == 5) {
            // 检查是否超出数组边界
            if(message_count < 100) {
                chat_messages[message_count].from_fd = from_fd;
                chat_messages[message_count].is_self = is_self;
                strncpy(chat_messages[message_count].from_name, from_name, sizeof(chat_messages[message_count].from_name) - 1);
                chat_messages[message_count].from_name[sizeof(chat_messages[message_count].from_name) - 1] = '\0';
                strncpy(chat_messages[message_count].message, message, sizeof(chat_messages[message_count].message) - 1);
                chat_messages[message_count].message[sizeof(chat_messages[message_count].message) - 1] = '\0';
                chat_messages[message_count].target_fd = msg_target_fd;
                message_count++;
            }
        } else {
            // 如果新格式读取失败，尝试旧格式（为了兼容性）
            rewind(fp);
            // 跳过第一行（消息计数）
            char line[10];
            fgets(line, sizeof(line), fp);
            
            // 重新读取所有消息
            message_count = 0;
            for(int j = 0; j < count && j < 100; j++) {
                if(fgets(message, sizeof(message), fp) != NULL) {
                    // 解析旧格式消息
                    int temp_from_fd, temp_is_self;
                    char temp_from_name[32] = {0};
                    if(sscanf(message, "%d,%d,%[^,],%[^,\n]", &temp_from_fd, &temp_is_self, temp_from_name, message) == 4) {
                        chat_messages[message_count].from_fd = temp_from_fd;
                        chat_messages[message_count].is_self = temp_is_self;
                        strncpy(chat_messages[message_count].from_name, temp_from_name, sizeof(chat_messages[message_count].from_name) - 1);
                        chat_messages[message_count].from_name[sizeof(chat_messages[message_count].from_name) - 1] = '\0';
                        strncpy(chat_messages[message_count].message, message, sizeof(chat_messages[message_count].message) - 1);
                        chat_messages[message_count].message[sizeof(chat_messages[message_count].message) - 1] = '\0';
                        // 旧格式没有target_fd，默认设为from_fd（适用于私聊）
                        chat_messages[message_count].target_fd = temp_from_fd;
                        message_count++;
                    }
                }
            }
            break;
        }
    }
    
    fclose(fp);
    printf("成功加载%d条历史消息\n", message_count);
}

static void hal_init(void)
{
  /* mouse input device */
  static lv_indev_drv_t indev_drv_1;
  lv_indev_drv_init(&indev_drv_1);
  indev_drv_1.type = LV_INDEV_TYPE_POINTER;

  /* keyboard input device */
  static lv_indev_drv_t indev_drv_2;
  lv_indev_drv_init(&indev_drv_2);
  indev_drv_2.type = LV_INDEV_TYPE_KEYPAD;

  /* mouse scroll wheel input device */
  static lv_indev_drv_t indev_drv_3;
  lv_indev_drv_init(&indev_drv_3);
  indev_drv_3.type = LV_INDEV_TYPE_ENCODER;

  lv_group_t *g = lv_group_create();
  lv_group_set_default(g);

  lv_disp_t *disp = NULL;

#if USE_SDL
  /* Use the 'monitor' driver which creates window on PC's monitor to simulate a display*/
  sdl_init();

  /*Create a display buffer*/
  static lv_disp_draw_buf_t disp_buf1;
  static lv_color_t buf1_1[MONITOR_HOR_RES * 100];
  static lv_color_t buf1_2[MONITOR_HOR_RES * 100];
  lv_disp_draw_buf_init(&disp_buf1, buf1_1, buf1_2, MONITOR_HOR_RES * 100);

  /*Create a display*/
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv); /*Basic initialization*/
  disp_drv.draw_buf = &disp_buf1;
  disp_drv.flush_cb = sdl_display_flush;
  disp_drv.hor_res = MONITOR_HOR_RES;
  disp_drv.ver_res = MONITOR_VER_RES;
  disp_drv.antialiasing = 1;

  disp = lv_disp_drv_register(&disp_drv);

  /* Add the input device driver */
  // mouse_init();
  indev_drv_1.read_cb = sdl_mouse_read;

  // keyboard_init();
  indev_drv_2.read_cb = sdl_keyboard_read;

  // mousewheel_init();
  indev_drv_3.read_cb = sdl_mousewheel_read;

#elif USE_X11
  lv_x11_init("LVGL Simulator Demo", DISP_HOR_RES, DISP_VER_RES);

  /*Create a display buffer*/
  static lv_disp_draw_buf_t disp_buf1;
  static lv_color_t buf1_1[DISP_HOR_RES * 100];
  static lv_color_t buf1_2[DISP_HOR_RES * 100];
  lv_disp_draw_buf_init(&disp_buf1, buf1_1, buf1_2, DISP_HOR_RES * 100);

  /*Create a display*/
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.draw_buf = &disp_buf1;
  disp_drv.flush_cb = lv_x11_flush;
  disp_drv.hor_res = DISP_HOR_RES;
  disp_drv.ver_res = DISP_VER_RES;
  disp_drv.antialiasing = 1;

  disp = lv_disp_drv_register(&disp_drv);

  /* Add the input device driver */
  indev_drv_1.read_cb = lv_x11_get_pointer;
  indev_drv_2.read_cb = lv_x11_get_keyboard;
  indev_drv_3.read_cb = lv_x11_get_mousewheel;
#endif
  /* Set diplay theme */
  lv_theme_t * th = lv_theme_default_init(disp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), LV_THEME_DEFAULT_DARK, LV_FONT_DEFAULT);
  lv_disp_set_theme(disp, th);

  /* Tick init */
  end_tick = false;
  pthread_create(&thr_tick, NULL, tick_thread, NULL);

  /* register input devices */
  lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);
  lv_indev_t *kb_indev = lv_indev_drv_register(&indev_drv_2);
  lv_indev_t *enc_indev = lv_indev_drv_register(&indev_drv_3);
  lv_indev_set_group(kb_indev, g);
  lv_indev_set_group(enc_indev, g);

  /* Set a cursor for the mouse */
  LV_IMG_DECLARE(mouse_cursor_icon);                   /*Declare the image file.*/
  lv_obj_t * cursor_obj = lv_img_create(lv_scr_act()); /*Create an image object for the cursor*/
  lv_img_set_src(cursor_obj, &mouse_cursor_icon);      /*Set the image source*/
  lv_indev_set_cursor(mouse_indev, cursor_obj);        /*Connect the image  object to the driver*/
}

#if LV_USE_FREETYPE
#include "lvgl/src/extra/libs/freetype/lv_freetype.h"
#endif

/**
 * A task to measure the elapsed time for LVGL
 * @param timer an "empty" timer, registered by the scheduler
 */
int main(int argc, char ** argv)
{
    (void)argc; /*Unused*/
    (void)argv; /*Unused*/

    /*Initialize LVGL*/
    lv_init();

    /*Output prompt information to the console, and a reminder to enable logs in `lv_conf.h`*/
    lv_log_register_print_cb(log_print);

    /* Initialize the display, and the input devices */
    hal_init();

    
    /*Initialize the UI*/
    printf("初始化UI\n");
    ui_init();
    printf("UI初始化完成\n");
    
    /*Initialize weather function*/
    printf("初始化天气功能\n");
    init_weather_function();
    printf("天气功能初始化完成\n");

    /*Handle LSP polling and SDL/Windows events*/
    printf("进入主循环\n");

    // 创建套接字
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd < 0) {
        perror("socket error");
        return -1;
    }
    printf("socket ok...\n");

    // 创建Server端地址结构体
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;              // 使用ipv4
    addr.sin_port        = htons(SERVER_PORT);   // 端口   htons()  主机字节序转网络字节序host to net s16位 端口
    addr.sin_addr.s_addr = inet_addr(SERVER_IP); // ip  inet_addr() 将主机IP 转成 网络IP
    printf("addr.sin_port=%d\n", ntohs(addr.sin_port));

    // 绑定自己的地址和端口【忽略】

    // 建立连接  客户端只关心自己的这一个连接
    int connect_res = connect(sockfd, (struct sockaddr *)&addr, sizeof(addr));
    if(connect_res < 0) {
        perror("connect error");
        return -1;
    }
    printf("connect ok...\n");

    // 创建接收线程
    pthread_t recv_thread;
    int res2 = pthread_create(&recv_thread, NULL, recv_from_server_routine, NULL);
    printf("res2=%d  thread2=%lu\n", res2, recv_thread);

	while(1) {
	/* Periodically call the lv_task handler.
	 * It could be done in a timer interrupt or an OS task too.*/
	lv_timer_handler();  //轮询的方式，进入事件循环，不断监测LVGL产生的各种事件，响应事件
	usleep(5 * 1000);
	}

    // 清理天气组件资源
    printf("程序退出，清理资源\n");
    cleanup_weather_component();
    
	hal_deinit();
	return 0;
}

// 添加保存消息到文件的函数
static void save_messages_to_file(void)
{
    FILE *fp = fopen(MESSAGE_FILE, "w");
    if(fp == NULL) {
        printf("打开消息文件失败\n");
        return;
    }
    
    // 写入消息数量
    fprintf(fp, "%d\n", message_count);
    
    // 写入每条消息
    for(int i = 0; i < message_count && i < 100; i++) {
        ChatMessage_t * msg = &chat_messages[i];
        fprintf(fp, "%d,%d,%s,%s,%d\n", 
                msg->from_fd, 
                msg->is_self, 
                msg->from_name ? msg->from_name : "", 
                msg->message ? msg->message : "", 
                msg->target_fd);
    }
    
    fclose(fp);
    printf("消息已保存到文件: %s\n", MESSAGE_FILE);
}

// 添加在登录成功后加载历史消息的函数
void load_history_after_login(void) {
    load_messages_from_file();
    refresh_ui_MsgList();
}

