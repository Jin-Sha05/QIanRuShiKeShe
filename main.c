#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <sys/time.h>

uint32_t custom_tick_get(void);

#define DISP_BUF_SIZE (128 * 1024)
#define IMG_COUNT 3                // 3张轮播图
#define SWITCH_INTERVAL 1000       // 切换间隔1000ms=1秒
#define SCR_W 1024
#define SCR_H 600

// 三张图片完整路径
const char *img_paths[IMG_COUNT] = {
    "A:/root/all.jpg",
    "A:/root/papa1.jpg",
    "A:/root/papa2.jpg"
};

// 轮播全局变量，定时器初始化为NULL
static lv_obj_t *carousel_img = NULL;
static lv_timer_t *carousel_timer = NULL;
static uint8_t current_idx = 0;

// 轮播切换回调
static void carousel_timer_cb(lv_timer_t *timer)
{
    current_idx = (current_idx + 1) % IMG_COUNT;
    lv_img_set_src(carousel_img, img_paths[current_idx]);
    printf("轮播切换至第 %d 张图片\n", current_idx);
}

void Carousel_Run(void)
{
    lv_obj_clean(lv_scr_act());
    current_idx = 0;

    if(carousel_timer != NULL)
    {
        lv_timer_del(carousel_timer);
        carousel_timer = NULL;
    }

    // 全屏铺满，无背景
    carousel_img = lv_img_create(lv_scr_act());
    lv_obj_set_size(carousel_img, SCR_W, SCR_H);
    lv_obj_set_pos(carousel_img, 0, 0);
    lv_img_set_src(carousel_img, img_paths[0]);

    for(uint8_t i = 0; i < IMG_COUNT; i++)
    {
        lv_img_header_t header;
        lv_res_t res = lv_img_decoder_get_info(img_paths[i], &header);
        if(res == LV_RES_OK)
            printf("【加载成功】第%d张 原图尺寸：%d × %d\n", i, header.w, header.h);
        else
            printf("【加载失败】第%d张：%s\n", i, img_paths[i]);
    }

    carousel_timer = lv_timer_create(carousel_timer_cb, SWITCH_INTERVAL, NULL);
    printf("轮播初始化完成，1秒自动切换\n");
}

// ==================== 3x3 九宫格数字键盘 ====================
static lv_obj_t *keypad_display = NULL;

static const char *keypad_map[] = {
    "1", "2", "3", "\n",
    "4", "5", "6", "\n",
    "7", "8", "9", ""
};

static void keypad_event_cb(lv_event_t *e)
{
    lv_obj_t *btnm = lv_event_get_target(e);
    uint32_t btn_id = lv_btnmatrix_get_selected_btn(btnm);
    const char *txt = lv_btnmatrix_get_btn_text(btnm, btn_id);

    if(txt) {
        char buf[64];
        snprintf(buf, sizeof(buf), "Pressed: %s", txt);
        lv_label_set_text(keypad_display, buf);
        printf("键盘按下: %s\n", txt);
    }
}

void Keypad_3x3_Run(void)
{
    lv_obj_clean(lv_scr_act());

    /* 屏幕背景 */
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0x1a1a2e), 0);

    /* 顶部标题 */
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "3x3 Keypad");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);

    /* 显示区 - 显示按下的键 */
    keypad_display = lv_label_create(lv_scr_act());
    lv_label_set_text(keypad_display, "");
    lv_obj_set_style_text_color(keypad_display, lv_color_hex(0x00FF00), 0);
    lv_obj_set_style_text_font(keypad_display, &lv_font_montserrat_24, 0);
    lv_obj_align(keypad_display, LV_ALIGN_TOP_MID, 0, 85);

    /* 创建按钮矩阵 */
    lv_obj_t *btnm = lv_btnmatrix_create(lv_scr_act());
    lv_btnmatrix_set_map(btnm, keypad_map);
    lv_obj_set_size(btnm, 480, 420);
    lv_obj_center(btnm);
    lv_obj_set_y(btnm, lv_obj_get_y(btnm) + 20);

    /* 按钮矩阵整体样式 */
    lv_obj_set_style_pad_all(btnm, 12, 0);
    lv_obj_set_style_bg_opa(btnm, LV_OPA_TRANSP, 0);

    /* 按钮矩阵内按钮的默认样式 */
    static lv_style_t btn_style;
    lv_style_init(&btn_style);
    lv_style_set_radius(&btn_style, 16);
    lv_style_set_bg_color(&btn_style, lv_color_hex(0x16213e));
    lv_style_set_bg_grad_color(&btn_style, lv_color_hex(0x0f3460));
    lv_style_set_bg_grad_dir(&btn_style, LV_GRAD_DIR_VER);
    lv_style_set_border_color(&btn_style, lv_color_hex(0x533483));
    lv_style_set_border_width(&btn_style, 3);
    lv_style_set_text_color(&btn_style, lv_color_hex(0xFFFFFF));
    lv_style_set_text_font(&btn_style, &lv_font_montserrat_24);
    lv_style_set_pad_all(&btn_style, 8);
    lv_obj_add_style(btnm, &btn_style, LV_PART_ITEMS | LV_STATE_DEFAULT);

    /* 按下时的样式 */
    static lv_style_t btn_pressed_style;
    lv_style_init(&btn_pressed_style);
    lv_style_set_bg_color(&btn_pressed_style, lv_color_hex(0x533483));
    lv_style_set_bg_grad_color(&btn_pressed_style, lv_color_hex(0xe94560));
    lv_style_set_text_color(&btn_pressed_style, lv_color_hex(0xFFFFFF));
    lv_obj_add_style(btnm, &btn_pressed_style, LV_PART_ITEMS | LV_STATE_PRESSED);

    /* 统一按钮宽度 */
    for(int i = 0; i < 9; i++) {
        lv_btnmatrix_set_btn_width(btnm, i, 1);
    }

    /* 事件回调 */
    lv_obj_add_event_cb(btnm, keypad_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    printf("3x3 九宫格键盘初始化完成\n");
}

// 原有方块界面（无改动）
void LVGL_Test()
{
    lv_style_t style_red, style_green, style_blue;

    lv_style_init(&style_red);
    lv_style_set_bg_color(&style_red, lv_color_hex(0xFF0000));
    lv_style_set_border_color(&style_red, lv_color_hex(0x00FF00));
    lv_style_set_border_width(&style_red, 10);
    lv_style_set_radius(&style_red, 10);

    lv_style_init(&style_green);
    lv_style_set_bg_color(&style_green, lv_color_hex(0x00FF00));
    lv_style_set_border_color(&style_green, lv_color_hex(0xFF0000));
    lv_style_set_border_width(&style_green, 20);
    lv_style_set_radius(&style_green, 20);

    lv_style_init(&style_blue);
    lv_style_set_bg_color(&style_blue, lv_color_hex(0x0000FF));
    lv_style_set_border_color(&style_blue, lv_color_hex(0x00FF00));
    lv_style_set_border_width(&style_blue, 30);
    lv_style_set_radius(&style_blue, 30);

    lv_obj_clean(lv_scr_act());
    lv_obj_t *obj1 = lv_obj_create(lv_scr_act());
    lv_obj_set_size(obj1, 300, 250);
    lv_obj_set_pos(obj1, 100, 50);
    lv_obj_add_style(obj1, &style_red, 0);

    lv_obj_t *obj2 = lv_obj_create(lv_scr_act());
    lv_obj_set_size(obj2, 300, 250);
    lv_obj_set_pos(obj2, 400, 300);
    lv_obj_add_style(obj2, &style_green, 0);

    lv_obj_t *obj3 = lv_obj_create(lv_scr_act());
    lv_obj_set_size(obj3, 300, 250);
    lv_obj_set_pos(obj3, 650, 50);
    lv_obj_add_style(obj3, &style_blue, 0);

    lv_obj_t * label1 = lv_label_create(obj1);
    lv_label_set_text(label1, "15");
    lv_obj_set_style_text_color(label1, lv_color_hex(0x00ffff), 0);
    lv_obj_set_style_text_font(label1, &lv_font_montserrat_24, 0);
    lv_obj_center(label1);

    lv_obj_t * label2 = lv_label_create(obj2);
    lv_label_set_text(label2, "LianZhi");
    lv_obj_set_style_text_color(label2, lv_color_hex(0xff00ff), 0);
    lv_obj_set_style_text_font(label2, &lv_font_montserrat_24, 0);
    lv_obj_center(label2);

    lv_obj_t * label3 = lv_label_create(obj3);
    lv_label_set_text(label3, "LiangRengShi");
    lv_obj_set_style_text_color(label3, lv_color_hex(0xffff00), 0);
    lv_obj_set_style_text_font(label3, &lv_font_montserrat_24, 0);
    lv_obj_center(label3);
}

// 单张图片显示（兼容v8.3）
void JPG_Mode()
{
    lv_obj_clean(lv_scr_act());
    lv_obj_t * jpg_img = lv_img_create(lv_scr_act());
    lv_img_set_src(jpg_img, "A:/root/all.jpg");
    lv_obj_set_size(jpg_img, SCR_W, SCR_H);
    lv_obj_set_pos(jpg_img, 0, 0);
}

int main(void)
{
    lv_init();
    fbdev_init();

    static lv_color_t buf1[DISP_BUF_SIZE];
    static lv_color_t buf2[DISP_BUF_SIZE];
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, DISP_BUF_SIZE);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf   = &disp_buf;
    disp_drv.flush_cb   = fbdev_flush;
    disp_drv.hor_res    = 1024;
    disp_drv.ver_res    = 600;
    lv_disp_drv_register(&disp_drv);

    evdev_init();
    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1);
    indev_drv_1.type = LV_INDEV_TYPE_POINTER;
    indev_drv_1.read_cb = evdev_read;
    lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);

    // 鼠标光标，不需要可注释
    LV_IMG_DECLARE(mouse_cursor_icon)
    lv_obj_t * cursor_obj = lv_img_create(lv_scr_act());
    lv_img_set_src(cursor_obj, &mouse_cursor_icon);
    lv_indev_set_cursor(mouse_indev, cursor_obj);

    Keypad_3x3_Run();   // 默认启动九宫格键盘

    // 关键修复：usleep(5000)阻塞定时器，改为1ms保证定时器正常运行
    while(1) {
        lv_timer_handler();
        usleep(1000);
    }

    return 0;
}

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