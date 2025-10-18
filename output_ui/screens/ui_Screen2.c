// SquareLine Studio version: SquareLine Studio 1.5.3
// LVGL version: 8.3.11
// Project name: SquareLine_Project

#include "../ui.h"
#include <stdio.h>

// ------------------
extern char * online_list[1024];
extern int online_count;


// 天气显示组件对象
lv_obj_t * ui_weather_display2 = NULL;

// ================

lv_obj_t * uic_To1Label;
lv_obj_t * uic_MsgItemMy;
lv_obj_t * uic_MsgLabel;
lv_obj_t * uic_NameLabel1;
lv_obj_t * uic_MsgItem;
lv_obj_t * uic_MsgList;
lv_obj_t * uic_PortLabel;
lv_obj_t * uic_NameLabel;
lv_obj_t * uic_UserItem;
lv_obj_t * uic_UesrList;
lv_obj_t * ui_Screen2    = NULL;
lv_obj_t * ui_UesrList   = NULL;
lv_obj_t * ui_UserItem   = NULL;
lv_obj_t * ui_NameLabel  = NULL;
lv_obj_t * ui_PortLabel  = NULL;
lv_obj_t * ui_MsgList    = NULL;
lv_obj_t * ui_MsgItem    = NULL;
lv_obj_t * ui_NameLabel1 = NULL;
lv_obj_t * ui_MsgLabel   = NULL;
lv_obj_t * ui_MsgItemMy  = NULL;
lv_obj_t * ui_NameLabel2 = NULL;
lv_obj_t * ui_MsgLabel1  = NULL;
lv_obj_t * ui_To1Label   = NULL;
lv_obj_t * ui_Container1 = NULL;
lv_obj_t * ui_TextArea1  = NULL;
lv_obj_t * ui_Button3    = NULL;
lv_obj_t * ui_Label3     = NULL;
lv_obj_t *kb = NULL;  // 声明全局键盘对象

// 新增：附件菜单相关对象
lv_obj_t * ui_AttachmentButton = NULL;
lv_obj_t * ui_AttachmentMenu = NULL;
lv_obj_t * ui_FileButton = NULL;
lv_obj_t * ui_PhotoButton = NULL;
lv_obj_t * ui_VideoButton = NULL;

LV_FONT_DECLARE(arial_40)

// 全局变量：保存发送框原始位置（初始化为-1表示尚未设置）
// static lv_coord_t container_original_y = -1;  // 注释掉未使用的变量
// static bool is_sending = false; // 注释掉未使用的变量

// 添加函数原型声明
void screen_change_async(void * user_data);

// 新增：附件菜单相关事件处理函数声明
void ui_event_AttachmentButton(lv_event_t * e);
void ui_event_FileButton(lv_event_t * e);
void ui_event_PhotoButton(lv_event_t * e);
void ui_event_VideoButton(lv_event_t * e);
void ui_event_AttachmentMenu(lv_event_t * e);


// 新增：附件按钮事件处理
void ui_event_AttachmentButton(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_CLICKED) {
        // 显示附件菜单
        lv_obj_clear_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(ui_AttachmentMenu);

        // 阻止键盘弹出：确保输入框失去焦点
        lv_obj_clear_state(ui_TextArea1, LV_STATE_FOCUSED);
        lv_keyboard_set_textarea(kb, NULL);  // 确保键盘不关联到任何输入框
    }
}

// 新增：附件菜单项事件处理
void ui_event_FileButton(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_CLICKED) {
        printf("点击了发送文件选项\n");
        // 隐藏菜单
        lv_obj_add_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN);
        // TODO: 实现发送文件功能
    }
}

void ui_event_PhotoButton(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_CLICKED) {
        printf("点击了发送照片选项\n");
        // 隐藏菜单
        lv_obj_add_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN);
        // TODO: 实现发送照片功能
    }
}

void ui_event_VideoButton(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_CLICKED) {
        printf("点击了发送视频选项\n");
        // 隐藏菜单
        lv_obj_add_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN);
        // TODO: 实现发送视频功能
    }
}

// 新增：点击菜单外区域隐藏菜单
void ui_event_AttachmentMenu(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_CLICKED) {
        lv_obj_t * target = lv_event_get_target(e);
        // 如果点击的是菜单本身(不是菜单项)，则隐藏菜单
        if(target == ui_AttachmentMenu) {
            lv_obj_add_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

// 发送按钮点击事件（核心修复：发送时阻止失焦隐藏）
void ui_event_Button3(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    // 执行发送逻辑
    sendMsgEventHandler(e);

    // 清空输入框（使用正确API）
    lv_textarea_set_text(ui_TextArea1, "");

    // 关键修复：发送后强制保持发送框可见
    lv_obj_clear_flag(ui_Container1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ui_Container1); // 防止被其他控件遮挡
    //printf("发送按钮点击：容器已设置为可见并前置\n");
    
    // 如果键盘可见，保持容器在固定位置
    if (!lv_obj_has_flag(kb, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_set_y(ui_Container1, 0);
        //printf("键盘可见，容器位置已设置为0\n");
    } else {
        // 如果键盘不可见，恢复容器到位置155
        lv_obj_set_y(ui_Container1, 155);
        //printf("键盘不可见，容器位置已恢复到155\n");
    }

    // 可选：保持输入框焦点，允许连续输入
    lv_obj_add_state(ui_TextArea1, LV_STATE_FOCUSED);
}

// 输入框事件处理
static void ta_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target(e);
    lv_obj_t *kb_param = lv_event_get_user_data(e);  // 重命名变量避免阴影警告

    if (code == LV_EVENT_FOCUSED) {
        //printf("输入框获得焦点，显示键盘\n");
        lv_keyboard_set_textarea(kb_param, ta);
        lv_obj_clear_flag(kb_param, LV_OBJ_FLAG_HIDDEN);
        
        // 确保键盘和容器都在最前层
        lv_obj_move_foreground(kb_param);
        lv_obj_clear_flag(ui_Container1, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(ui_Container1);
        
        // 调整容器位置到固定位置0
        lv_obj_set_y(ui_Container1, -20);
        //printf("容器位置已设置为Y=0\n");
    }
    else if (code == LV_EVENT_DEFOCUSED) {
        //printf("输入框失去焦点\n");
        // 不再这里隐藏键盘，让点击事件处理
    }
}

// 屏幕点击事件（防止点击其他区域隐藏发送框）
static void ui_screen2_click_event(lv_event_t *e) {
    lv_obj_t *target = lv_event_get_target(e);
    
    // 新增：检查是否点击了附件菜单或其子元素
    bool is_attachment_menu_or_child = false;
    lv_obj_t * parent = target;
    while(parent) {
        if(parent == ui_AttachmentMenu) {
            is_attachment_menu_or_child = true;
            break;
        }
        parent = lv_obj_get_parent(parent);
    }
    
    // 如果点击的不是附件菜单及其子元素，则隐藏附件菜单
    if (!is_attachment_menu_or_child && !lv_obj_has_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN);
    }
    
    // 手动检查target是否为ui_TextArea1或kb的子对象
    parent = target;
    bool is_child_of_textarea = false;
    bool is_child_of_keyboard = false;
    
    // 检查是否为textarea的子对象
    while(parent) {
        if(parent == ui_TextArea1) {
            is_child_of_textarea = true;
            break;
        }
        parent = lv_obj_get_parent(parent);
    }
    
    // 检查是否为keyboard的子对象
    parent = target;
    while(parent) {
        if(parent == kb) {
            is_child_of_keyboard = true;
            break;
        }
        parent = lv_obj_get_parent(parent);
    }
    
    bool is_input_area = (target == ui_TextArea1) || (target == ui_Button3) || 
                         (target == kb) || is_child_of_textarea || is_child_of_keyboard ||
                         (target == ui_AttachmentButton) || (target == ui_FileButton) ||
                         (target == ui_PhotoButton) || (target == ui_VideoButton);

    if (!is_input_area) {
        //printf("点击非输入区域，隐藏键盘\n");
        // 点击其他区域时，隐藏键盘
        lv_keyboard_set_textarea(kb, NULL);
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        
        // 恢复输入框容器的位置并保持可见
        lv_obj_set_y(ui_Container1, 155);
        lv_obj_clear_flag(ui_Container1, LV_OBJ_FLAG_HIDDEN);
        //printf("容器位置已恢复到155，可见性标志已清除\n");
        
        // 再次确保容器可见
        if (lv_obj_has_flag(ui_Container1, LV_OBJ_FLAG_HIDDEN)) {
            //printf("警告：容器仍然被隐藏\n");
        } else {
            //printf("确认：容器可见\n");
        }
        
        // 确保容器在最前层
        lv_obj_move_foreground(ui_Container1);
    }
}

// ===========================

void ui_Screen2_screen_init(void)
{
    printf("开始初始化 Screen2\n");
    ui_Screen2 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Screen2, LV_OBJ_FLAG_SCROLLABLE); /// 禁止滚动
    lv_obj_set_style_text_align(ui_Screen2, LV_TEXT_ALIGN_AUTO, LV_PART_MAIN | LV_STATE_DEFAULT);// 居中

    //用户列表
    ui_UesrList = lv_obj_create(ui_Screen2);
    lv_obj_remove_style_all(ui_UesrList);//移除LVGL样式 方便自定义外观
    lv_obj_set_width(ui_UesrList, 176);
    lv_obj_set_height(ui_UesrList, 378);
    lv_obj_set_x(ui_UesrList, -274);
    lv_obj_set_y(ui_UesrList, -8);
    lv_obj_set_align(ui_UesrList, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_UesrList, LV_OBJ_FLAG_CLICKABLE); /// 禁用点击
    lv_obj_set_scroll_dir(ui_UesrList, LV_DIR_VER);//设置滚动方向
    lv_obj_set_style_bg_color(ui_UesrList, lv_color_hex(0xE1DFDF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_UesrList, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    //消息列表
    ui_MsgList = lv_obj_create(ui_Screen2);
    lv_obj_remove_style_all(ui_MsgList);
    lv_obj_set_width(ui_MsgList, 458);
    lv_obj_set_height(ui_MsgList, 320);
    lv_obj_set_x(ui_MsgList, 88);
    lv_obj_set_y(ui_MsgList, -37);
    lv_obj_set_align(ui_MsgList, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_MsgList, LV_OBJ_FLAG_CLICKABLE); /// Flags
    lv_obj_set_scroll_dir(ui_MsgList, LV_DIR_VER);//设置滚动方向
    lv_obj_set_style_bg_color(ui_MsgList, lv_color_hex(0xFFDDDD), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_MsgList, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 确保消息列表可以滚动
    lv_obj_set_scrollbar_mode(ui_MsgList, LV_SCROLLBAR_MODE_AUTO);


    //底部发送位置
    ui_Container1 = lv_obj_create(ui_Screen2);
    lv_obj_remove_style_all(ui_Container1);
    lv_obj_set_width(ui_Container1, 458);
    lv_obj_set_height(ui_Container1, 50);
    lv_obj_set_x(ui_Container1, 90);
    lv_obj_set_y(ui_Container1, 155);
    lv_obj_set_align(ui_Container1, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Container1, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_style_bg_color(ui_Container1, lv_color_hex(0xE3DEDE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Container1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    //文本输入框
    ui_TextArea1 = lv_textarea_create(ui_Container1);
    lv_obj_set_width(ui_TextArea1, 300); // 修改宽度为300
    lv_obj_set_height(ui_TextArea1, LV_SIZE_CONTENT); /// 70
    lv_obj_set_x(ui_TextArea1, 30); // 修改：将x坐标从6改为30，使文本框向右移动
    lv_obj_set_y(ui_TextArea1, -4);
    lv_obj_set_align(ui_TextArea1, LV_ALIGN_BOTTOM_LEFT);
    lv_textarea_set_placeholder_text(ui_TextArea1, "Placeholder...");
    lv_textarea_set_one_line(ui_TextArea1, true);

    // 新增：附件按钮
    ui_AttachmentButton = lv_btn_create(ui_Container1);
    lv_obj_set_size(ui_AttachmentButton, 30, 30);
    lv_obj_set_align(ui_AttachmentButton, LV_ALIGN_LEFT_MID);
    lv_obj_set_style_radius(ui_AttachmentButton, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(ui_AttachmentButton, lv_color_hex(0xCCCCCC), 0);

    // 添加"+"图标到附件按钮
    lv_obj_t * plusLabel = lv_label_create(ui_AttachmentButton);
    lv_label_set_text(plusLabel, "+");
    lv_obj_center(plusLabel);

    // 调整附件按钮的层级，确保其在最前层
    lv_obj_move_foreground(ui_AttachmentButton);

    // 发送按钮
    ui_Button3 = lv_btn_create(ui_Container1);
    lv_obj_set_width(ui_Button3, 100);
    lv_obj_set_height(ui_Button3, 42);
    lv_obj_set_x(ui_Button3, 166);
    lv_obj_set_y(ui_Button3, 2);
    lv_obj_set_align(ui_Button3, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Button3, LV_OBJ_FLAG_SCROLL_ON_FOCUS); /// Flags
    lv_obj_clear_flag(ui_Button3, LV_OBJ_FLAG_SCROLLABLE);    /// Flags

    // Label3
    ui_Label3 = lv_label_create(ui_Button3);
    lv_obj_set_width(ui_Label3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Label3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_Label3, -4);
    lv_obj_set_y(ui_Label3, -1);
    lv_obj_set_align(ui_Label3, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label3, "SEND");

    lv_obj_add_event_cb(ui_Button3, ui_event_Button3, LV_EVENT_CLICKED, NULL);
    uic_UesrList   = ui_UesrList;
    uic_UserItem   = ui_UserItem;
    uic_NameLabel  = ui_NameLabel;
    uic_PortLabel  = ui_PortLabel;
    uic_MsgList    = ui_MsgList;
    uic_MsgItem    = ui_MsgItem;
    uic_NameLabel1 = ui_NameLabel1;
    uic_MsgLabel   = ui_MsgLabel;
    uic_MsgItemMy  = ui_MsgItemMy;
    uic_To1Label   = ui_To1Label;

    // 新增：添加附件按钮事件回调
    lv_obj_add_event_cb(ui_AttachmentButton, ui_event_AttachmentButton, LV_EVENT_CLICKED, NULL);

    // 新增：创建附件菜单
    ui_AttachmentMenu = lv_obj_create(ui_Screen2);
    //添加高度
    lv_obj_set_height(ui_AttachmentMenu, 450);
    //添加宽度
    lv_obj_set_width(ui_AttachmentMenu, 458);
    //lv_obj_set_size(ui_AttachmentMenu, 458, 450); // 修改宽度为458，与ui_MsgList相同
    lv_obj_set_style_bg_color(ui_AttachmentMenu, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(ui_AttachmentMenu, 1, 0);
    lv_obj_set_style_radius(ui_AttachmentMenu, 5, 0);
    lv_obj_set_style_pad_all(ui_AttachmentMenu, 5, 0);
    lv_obj_set_style_shadow_width(ui_AttachmentMenu, 10, 0);
    lv_obj_add_flag(ui_AttachmentMenu, LV_OBJ_FLAG_HIDDEN); // 初始隐藏
    lv_obj_clear_flag(ui_AttachmentMenu, LV_OBJ_FLAG_CLICKABLE);
    //可以上下滚动
    lv_obj_set_scroll_dir(ui_AttachmentMenu, LV_DIR_VER);

    // 计算菜单位置，使其位于附件按钮下方
    lv_area_t btn_coords;
    lv_obj_get_coords(ui_AttachmentButton, &btn_coords);
    lv_point_t btn_pos = {btn_coords.x1, btn_coords.y2};
    lv_obj_set_pos(ui_AttachmentMenu, btn_pos.x, btn_pos.y + 5);

    // 创建菜单项
    ui_FileButton = lv_btn_create(ui_AttachmentMenu);
    lv_obj_set_size(ui_FileButton, 448, 50); // 修改宽度为448（458-10 padding）
    lv_obj_set_pos(ui_FileButton, 5, 5);
    lv_obj_t * fileLabel = lv_label_create(ui_FileButton);
    lv_label_set_text(fileLabel, "发送文件");
    lv_obj_center(fileLabel);
    lv_obj_set_style_text_font(fileLabel, &arial_40, 0); // 已设置为 arial_40

    ui_PhotoButton = lv_btn_create(ui_AttachmentMenu);
    lv_obj_set_size(ui_PhotoButton, 448, 50); // 修改宽度为448
    lv_obj_set_pos(ui_PhotoButton, 5, 65);
    lv_obj_t * photoLabel = lv_label_create(ui_PhotoButton);
    lv_label_set_text(photoLabel, "发送照片");
    lv_obj_center(photoLabel);
    lv_obj_set_style_text_font(photoLabel, &arial_40, 0); // 已设置为 arial_40

    ui_VideoButton = lv_btn_create(ui_AttachmentMenu);
    lv_obj_set_size(ui_VideoButton, 448, 50); // 修改宽度为448
    lv_obj_set_pos(ui_VideoButton, 5, 125);
    lv_obj_t * videoLabel = lv_label_create(ui_VideoButton);
    lv_label_set_text(videoLabel, "发送视频");
    lv_obj_center(videoLabel);
    lv_obj_set_style_text_font(videoLabel, &arial_40, 0); // 已设置为 arial_40

    // 添加菜单项事件回调
    lv_obj_add_event_cb(ui_FileButton, ui_event_FileButton, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(ui_PhotoButton, ui_event_PhotoButton, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(ui_VideoButton, ui_event_VideoButton, LV_EVENT_CLICKED, NULL);

    // 添加菜单点击事件
    lv_obj_add_event_cb(ui_AttachmentMenu, ui_event_AttachmentMenu, LV_EVENT_CLICKED, NULL);

    // 创建全局键盘并关联到输入框
    kb = lv_keyboard_create(ui_Screen2);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN); // 初始隐藏
    lv_obj_add_event_cb(ui_TextArea1, ta_event_cb, LV_EVENT_ALL, kb);

    // 添加屏幕点击事件，用于点击空白处收起键盘
    lv_obj_add_event_cb(ui_Screen2, ui_screen2_click_event, LV_EVENT_CLICKED, NULL);

    // 初始化时强制显示发送框并设置初始位置
    lv_obj_clear_flag(ui_Container1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_y(ui_Container1, 155);
    
    // 确保容器在最前层
    lv_obj_move_foreground(ui_Container1);
    //printf("容器已初始化并前置显示，当前Y坐标: %d\n", lv_obj_get_y(ui_Container1));

    // 创建天气显示组件
    ui_weather_display2 = ui_comp_create_weather(ui_Screen2);
    lv_obj_align(ui_weather_display2, LV_ALIGN_TOP_MID, 0, 10);
}


void ui_Screen2_screen_destroy(void)
{
    if(ui_Screen2) lv_obj_del(ui_Screen2);

    // NULL screen variables
    ui_Screen2     = NULL;
    uic_UesrList   = NULL;
    ui_UesrList    = NULL;
    uic_UserItem   = NULL;
    ui_UserItem    = NULL;
    uic_NameLabel  = NULL;
    ui_NameLabel   = NULL;
    uic_PortLabel  = NULL;
    ui_PortLabel   = NULL;
    uic_MsgList    = NULL;
    ui_MsgList     = NULL;
    uic_MsgItem    = NULL;
    ui_MsgItem     = NULL;
    uic_NameLabel1 = NULL;
    ui_NameLabel1  = NULL;
    uic_MsgLabel   = NULL;
    ui_MsgLabel    = NULL;
    uic_MsgItemMy  = NULL;
    ui_MsgItemMy   = NULL;
    ui_NameLabel2  = NULL;
    ui_MsgLabel1   = NULL;
    uic_To1Label   = NULL;
    ui_Container1  = NULL;
    ui_TextArea1   = NULL;
    ui_Button3     = NULL;
    ui_Label3      = NULL;
    kb = NULL;
    
    // 新增：清空附件相关对象指针
    ui_AttachmentButton = NULL;
    ui_AttachmentMenu = NULL;
    ui_FileButton = NULL;
    ui_PhotoButton = NULL;
    ui_VideoButton = NULL;
}
