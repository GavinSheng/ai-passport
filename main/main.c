#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_pins.h"
#include "lvgl.h"
#include "tangshi_data.h"
#include "narration.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <stdbool.h>
#include <stdio.h>

LV_FONT_DECLARE(tangshi_font_16);

static const char *TAG = "tangshi300";
static const uint32_t INK = 0x17202A;
static const uint32_t PAPER = 0xFFF8E7;
static const uint32_t RED = 0xC94C4C;
static const uint32_t BLUE = 0x285A78;
static const uint32_t GOLD = 0xE9B949;

typedef enum { PAGE_HOME, PAGE_LIST, PAGE_READ, PAGE_RECALL } page_t;
typedef struct { bsp_btn_t button; bsp_btn_ev_t event; } input_event_t;

static QueueHandle_t s_input_queue;
static TaskHandle_t s_input_task;
static lv_obj_t *s_screen;
static lv_obj_t *s_title;
static lv_obj_t *s_body;
static lv_obj_t *s_footer;
static lv_obj_t *s_battery;
static page_t s_page = PAGE_HOME;
static size_t s_poem_index;
static int s_home_choice;
static bool s_recall_revealed;

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_radius(obj, 8, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_pad_all(obj, 6, 0);
    return obj;
}

static lv_obj_t *text(lv_obj_t *parent, const char *value, int size, uint32_t color) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, value);
    lv_obj_set_style_text_font(label, &tangshi_font_16, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_line_space(label, 4, 0);
    (void)size;
    return label;
}

static void clear_screen(void) {
    if (s_screen) lv_obj_delete(s_screen);
    s_body = NULL;
    s_screen = lv_obj_create(NULL);
    lv_obj_remove_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_screen, lv_color_hex(PAPER), 0);
    lv_obj_set_style_border_width(s_screen, 0, 0);
    lv_obj_set_style_pad_all(s_screen, 0, 0);
}

static void add_footer(const char *hint) {
    s_footer = text(s_screen, hint, 16, BLUE);
    lv_obj_set_width(s_footer, 216);
    lv_obj_set_style_text_align(s_footer, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_footer, LV_ALIGN_BOTTOM_MID, 0, -9);
}

static void add_choices(const char **choices) {
    for (int i = 0; i < 3; ++i) {
        lv_obj_t *card = box(s_screen, 22, 112 + i * 42, 196, 34,
                             i == s_home_choice ? GOLD : 0xF3E6C4);
        lv_obj_t *label = text(card, choices[i], 16, INK);
        lv_obj_center(label);
    }
}

#ifdef TANGSHI_EN
static void add_header(const char *heading) {
    lv_obj_t *rule = box(s_screen, 12, 13, 216, 44, BLUE);
    s_title = text(rule, heading, 16, PAPER);
    lv_obj_align(s_title, LV_ALIGN_LEFT_MID, 2, 0);
    s_battery = text(rule, "--%", 16, PAPER);
    int soc = bsp_battery_soc();
    if (soc >= 0) lv_label_set_text_fmt(s_battery, "%d%%", soc);
    lv_obj_align(s_battery, LV_ALIGN_RIGHT_MID, -2, 0);
}

static void build_home(void) {
    clear_screen();
    add_header("300 Tang Poems");
    lv_obj_t *intro = text(s_screen, "Listen and read", 16, RED);
    lv_obj_align(intro, LV_ALIGN_TOP_MID, 0, 74);
    const char *choices[] = { "Library", "Random Poem", "Recite" };
    add_choices(choices);
    add_footer("Up/Down to choose\nOK to open");
}

#ifdef POEM_AUDIO
static void refresh_voice_hint(lv_timer_t *timer) {
    static narration_status_t previous;
    if (s_page != PAGE_READ) return;
    narration_status_t state = narration_status();
    if (timer && previous == state) return;
    previous = state;
    const char *action = state == READING ? "Pause" : state == PAUSED ? "Resume" :
                         state == AUDIO_ERROR ? "Retry" : "Listen";
    lv_label_set_text_fmt(s_footer, "OK: %s   2x OK: Replay\nUp/Down: Scroll   2x: Skip\nHold OK for home", action);
}
#endif

// Keep the original title with the verses so even long titles can scroll.
static void build_poem(void) {
    clear_screen();
    const tangshi_poem_t *poem = &g_tangshi_poems[s_poem_index];
    char heading[32];
    snprintf(heading, sizeof(heading), "%s %u/300",
             s_page == PAGE_LIST ? "Library" : s_page == PAGE_READ ? "Poem" : "Recite",
             (unsigned)s_poem_index + 1);
    add_header(heading);
    lv_obj_t *card = box(s_screen, 14, 66, 212, 172, 0xF3E6C4);
    s_body = text(card, "", 16, INK);
    lv_obj_set_width(s_body, 192);
    lv_label_set_long_mode(s_body, LV_LABEL_LONG_WRAP);
    if (s_page == PAGE_LIST || (s_page == PAGE_RECALL && !s_recall_revealed)) {
        lv_label_set_text_fmt(s_body, "%s\n%s", poem->title, poem->author);
        lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(s_body);
        add_footer(s_page == PAGE_LIST ? "Up/Down to browse\nOK to read\nHold OK for home" :
                                         "Up/Down to browse\nOK to reveal\nHold OK for home");
        return;
    }
    lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(card, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(card, LV_SCROLLBAR_MODE_OFF);
    lv_label_set_text_fmt(s_body, "%s\n%s\n\n%s", poem->title, poem->author, poem->text);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 0);
    if (s_page == PAGE_RECALL) {
        add_footer("OK to hide\nUp/Down to scroll\nHold OK for home");
        return;
    }
#ifdef POEM_AUDIO
    add_footer("");
    refresh_voice_hint(NULL);
#else
    add_footer("Up/Down to scroll\nDouble tap to skip\nHold OK for home");
#endif
}
#else
static void add_header(const char *heading) {
    lv_obj_t *rule = box(s_screen, 12, 13, 216, 44, BLUE);
    s_title = text(rule, heading, 16, PAPER);
    lv_obj_align(s_title, LV_ALIGN_LEFT_MID, 2, 0);
    s_battery = text(s_screen, "--%", 16, BLUE);
    lv_obj_align(s_battery, LV_ALIGN_TOP_RIGHT, -12, 12);
}

static void update_battery(void) {
    if (!s_battery) return;
    int soc = bsp_battery_soc();
    if (soc >= 0) lv_label_set_text_fmt(s_battery, "%d%%", soc);
    else lv_label_set_text(s_battery, "电量--");
}

static void build_home(void) {
    clear_screen();
    add_header("背诵唐诗 300 首");
    lv_obj_t *intro = text(s_screen, "每天一首，读懂诗心", 16, RED);
    lv_obj_align(intro, LV_ALIGN_TOP_MID, 0, 74);
    const char *choices[] = { "读诗库", "随机一首", "背诵挑战" };
    add_choices(choices);
    lv_obj_t *count = text(s_screen, "离线收录 300 首 · 简体中文", 16, BLUE);
    lv_obj_align(count, LV_ALIGN_TOP_MID, 0, 250);
    add_footer("上/下选择   确定进入");
    update_battery();
}

static void build_list(void) {
    clear_screen();
    add_header("诗库 · 选择一首");
    const tangshi_poem_t *poem = &g_tangshi_poems[s_poem_index];
    char index_line[32];
    snprintf(index_line, sizeof(index_line), "第 %03u / 300 首", (unsigned)s_poem_index + 1);
    lv_obj_t *index = text(s_screen, index_line, 16, RED);
    lv_obj_align(index, LV_ALIGN_TOP_MID, 0, 70);
    lv_obj_t *card = box(s_screen, 18, 99, 204, 119, 0xF3E6C4);
    lv_obj_t *title = text(card, poem->title, 16, INK);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 5);
    lv_obj_t *author = text(card, poem->author, 16, BLUE);
    lv_obj_align(author, LV_ALIGN_TOP_MID, 0, 37);
    lv_obj_t *preview = text(card, poem->text, 16, INK);
    lv_label_set_long_mode(preview, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(preview, 180);
    lv_obj_align(preview, LV_ALIGN_TOP_MID, 0, 64);
    add_footer("上/下换诗   确定阅读   确定长按返回");
    update_battery();
}

#ifdef POEM_AUDIO
static void refresh_voice_hint(lv_timer_t *timer) {
    static narration_status_t previous;
    if (s_page != PAGE_READ) return;
    narration_status_t state = narration_status();
    if (timer && previous == state) return;
    previous = state;
    const char *action = state == READING ? "确定暂停" : state == PAUSED ? "确定继续" :
                         state == AUDIO_ERROR ? "声音出错" : "确定听诗";
    lv_label_set_text_fmt(s_footer, "%s  双击重读\n上下移动 双击换诗 长按返回", action);
}
#endif

static void build_read(void) {
    clear_screen();
    const tangshi_poem_t *poem = &g_tangshi_poems[s_poem_index];
    add_header(poem->title);
    lv_obj_t *author = text(s_screen, poem->author, 16, RED);
    lv_obj_align(author, LV_ALIGN_TOP_MID, 0, 71);
    lv_obj_t *card = box(s_screen, 14, 96, 212, 154, 0xF3E6C4);
    lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(card, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(card, LV_SCROLLBAR_MODE_AUTO);
    s_body = text(card, poem->text, 16, INK);
    lv_label_set_long_mode(s_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_body, 192);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 9);
#ifdef POEM_AUDIO
    add_footer("");
    refresh_voice_hint(NULL);
#else
    add_footer("单击滚动   双击换诗   长按返回");
#endif
    update_battery();
}

static void build_recall(void) {
    clear_screen();
    add_header("背诵挑战");
    const tangshi_poem_t *poem = &g_tangshi_poems[s_poem_index];
    lv_obj_t *prompt = text(s_screen, "你能接上下一句吗？", 16, RED);
    lv_obj_align(prompt, LV_ALIGN_TOP_MID, 0, 72);
    lv_obj_t *card = box(s_screen, 14, 104, 212, 130, 0xF3E6C4);
    lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(card, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(card, LV_SCROLLBAR_MODE_AUTO);
    if (s_recall_revealed) {
        s_body = text(card, poem->text, 16, INK);
    } else {
        char question[160];
        snprintf(question, sizeof(question), "%s\n\n（按确定揭晓）", poem->title);
        s_body = text(card, question, 16, INK);
    }
    lv_label_set_long_mode(s_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_body, 192);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 10);
    add_footer("确定揭晓   上/下换题   长按返回");
    update_battery();
}

#endif

static void render_page(void) {
    if (s_page == PAGE_HOME) build_home();
#ifdef TANGSHI_EN
    else build_poem();
#else
    else if (s_page == PAGE_LIST) build_list();
    else if (s_page == PAGE_READ) build_read();
    else build_recall();
#endif
    lv_screen_load(s_screen);
}

static void handle_input(const input_event_t *input) {
    bool click = input->event == BSP_BTN_CLICK;
    bool double_click = input->event == BSP_BTN_DOUBLE;
    bool long_ok = input->button == BSP_BTN_OK && input->event == BSP_BTN_LONG;
    bool render = true;
    if (long_ok) {
#ifdef POEM_AUDIO
        if (s_page == PAGE_READ) narration_request(STOP, s_poem_index);
#endif
        if (s_page != PAGE_HOME) { s_page = PAGE_HOME; render_page(); }
        return;
    }
    if (!click && !double_click) return;
    if (s_page == PAGE_HOME) {
        if (input->button == BSP_BTN_UP) s_home_choice = (s_home_choice + 2) % 3;
        else if (input->button == BSP_BTN_DOWN) s_home_choice = (s_home_choice + 1) % 3;
        else if (input->button == BSP_BTN_OK) {
            s_page = s_home_choice == 0 ? PAGE_LIST :
                     s_home_choice == 1 ? PAGE_READ : PAGE_RECALL;
            if (s_home_choice == 1 || s_home_choice == 2) s_poem_index = (s_poem_index + 37) % 300;
            s_recall_revealed = false;
        }
    } else if (s_page == PAGE_LIST) {
        if (input->button == BSP_BTN_UP) s_poem_index = (s_poem_index + 299) % 300;
        else if (input->button == BSP_BTN_DOWN) s_poem_index = (s_poem_index + 1) % 300;
        else if (input->button == BSP_BTN_OK) s_page = PAGE_READ;
    } else if (s_page == PAGE_READ) {
#ifdef POEM_AUDIO
        if (input->button == BSP_BTN_OK) {
            narration_request(double_click ? RESTART : TOGGLE, s_poem_index);
            return;
        }
        if (double_click) narration_request(STOP, s_poem_index);
#endif
        if (double_click && input->button == BSP_BTN_UP) {
            s_poem_index = (s_poem_index + 299) % 300;
        } else if (double_click && input->button == BSP_BTN_DOWN) {
            s_poem_index = (s_poem_index + 1) % 300;
        } else if (click && s_body &&
                   (input->button == BSP_BTN_UP || input->button == BSP_BTN_DOWN)) {
            lv_obj_t *card = lv_obj_get_parent(s_body);
            lv_obj_scroll_by(card, 0, input->button == BSP_BTN_UP ? -72 : 72, LV_ANIM_ON);
            render = false;
        }
    } else {
        if (input->button == BSP_BTN_OK) s_recall_revealed = !s_recall_revealed;
        else if (s_recall_revealed && s_body &&
                 (input->button == BSP_BTN_UP || input->button == BSP_BTN_DOWN)) {
            lv_obj_t *card = lv_obj_get_parent(s_body);
            lv_obj_scroll_by(card, 0, input->button == BSP_BTN_UP ? -72 : 72, LV_ANIM_ON);
            render = false;
        } else if (input->button == BSP_BTN_UP) { s_poem_index = (s_poem_index + 299) % 300; s_recall_revealed = false; }
        else if (input->button == BSP_BTN_DOWN) { s_poem_index = (s_poem_index + 1) % 300; s_recall_revealed = false; }
    }
    if (render) render_page();
}

static void input_task(void *arg) {
    (void)arg;
    input_event_t input;
    for (;;) if (xQueueReceive(s_input_queue, &input, portMAX_DELAY) == pdTRUE) {
        if (bsp_lvgl_lock(500)) { handle_input(&input); bsp_lvgl_unlock(); }
    }
}

static void on_button(bsp_btn_t button, bsp_btn_ev_t event, void *user) {
    (void)user;
    input_event_t input = { .button = button, .event = event };
    if (s_input_queue) (void)xQueueSend(s_input_queue, &input, 0);
}

void app_main(void) {
    ESP_LOGI(TAG, "Loading Tang Poems, count=%u", (unsigned)g_tangshi_poem_count);
    if (bsp_display_init() != ESP_OK || !bsp_lvgl_init()) {
        ESP_LOGE(TAG, "Display init failed (MOSI=%d SCLK=%d CS=%d DC=%d)",
                 BSP_LCD_MOSI, BSP_LCD_SCLK, BSP_LCD_CS, BSP_LCD_DC);
        return;
    }
    bsp_display_backlight(85);
    (void)bsp_battery_init();
    s_input_queue = xQueueCreate(8, sizeof(input_event_t));
    if (!s_input_queue || xTaskCreate(input_task, "poem_input", 4096, NULL, 5, &s_input_task) != pdPASS ||
        bsp_button_init(on_button, NULL) != ESP_OK) {
        ESP_LOGE(TAG, "Button init failed");
        return;
    }
#ifdef POEM_AUDIO
    narration_init();
#endif
    if (bsp_lvgl_lock(1000)) {
        render_page();
#ifdef POEM_AUDIO
        lv_timer_create(refresh_voice_hint, 150, NULL);
#endif
        bsp_lvgl_unlock();
    }
}
