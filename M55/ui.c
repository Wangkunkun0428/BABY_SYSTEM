#include "lvgl.h"
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"

#define MAX_POINTS 20

/* 卡片尺寸 */
#define CARD_W  230
#define CARD_H  190

/* 颜色主题 */
#define COLOR_ENV       lv_color_hex(0x4A90E2)   /* 环境（AHT10）：蓝色 */
#define COLOR_BABY      lv_color_hex(0xFF8C42)   /* 尿不湿（SHTC3）：橙色 */
#define COLOR_ALARM     lv_color_hex(0xFF3333)   /* 报警红色 */

/* ---------- 静态 UI 对象 ---------- */
static lv_obj_t *label_aht_temp_value;
static lv_obj_t *label_aht_humi_value;
static lv_obj_t *label_shtc3_temp_value;
static lv_obj_t *label_shtc3_humi_value;
static lv_obj_t *shtc3_alarm_icon;
static lv_obj_t *card_shtc3_humi;

/* 折线图 */
static lv_obj_t *chart;
static lv_chart_series_t *ser_aht_temp;
static lv_chart_series_t *ser_aht_humi;
static int32_t chart_temp_data[MAX_POINTS];
static int32_t chart_humi_data[MAX_POINTS];

/* ================================================================
 * 辅助：创建一个传感器卡片
 * ================================================================ */
static lv_obj_t *create_sensor_card(lv_obj_t *parent, const char *title,
                                     const char *icon_str, lv_color_t color,
                                     lv_obj_t **value_label)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, CARD_W, CARD_H);
    lv_obj_set_style_radius(card, 20, 0);
    lv_obj_set_style_bg_color(card, lv_color_white(), 0);
    lv_obj_set_style_shadow_width(card, 8, 0);
    lv_obj_set_style_shadow_color(card, lv_color_hex(0x888888), 0);
    lv_obj_set_style_border_width(card, 2, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0xDDDDDD), 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    /* 图标 */
    lv_obj_t *icon = lv_label_create(card);
    lv_label_set_text(icon, icon_str);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(icon, color, 0);
    lv_obj_align(icon, LV_ALIGN_TOP_LEFT, 12, 12);

    /* 标题 */
    lv_obj_t *title_label = lv_label_create(card);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0x555555), 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_LEFT, 42, 16);

    /* 数值大字 */
    *value_label = lv_label_create(card);
    lv_label_set_text(*value_label, "--");
    lv_obj_set_style_text_font(*value_label, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(*value_label, color, 0);
    lv_obj_align(*value_label, LV_ALIGN_CENTER, 0, 5);

    return card;
}

/* ================================================================
 * ui_env_update — 更新 AHT10 环境温湿度（线程安全）
 * ================================================================ */
void ui_env_update(float temp, float humi)
{
    lv_lock();
    char buf[16];

    lv_snprintf(buf, sizeof(buf), "%.1f°C", temp);
    lv_label_set_text(label_aht_temp_value, buf);

    lv_snprintf(buf, sizeof(buf), "%.1f%%", humi);
    lv_label_set_text(label_aht_humi_value, buf);

    /* 平滑滚动折线图 */
    for (int i = 0; i < MAX_POINTS - 1; i++) {
        chart_temp_data[i] = chart_temp_data[i + 1];
        chart_humi_data[i] = chart_humi_data[i + 1];
    }
    chart_temp_data[MAX_POINTS - 1] = (int32_t)temp;
    chart_humi_data[MAX_POINTS - 1] = (int32_t)humi;
    for (int i = 0; i < MAX_POINTS; i++) {
        lv_chart_set_value_by_id(chart, ser_aht_temp, i, chart_temp_data[i]);
        lv_chart_set_value_by_id(chart, ser_aht_humi, i, chart_humi_data[i]);
    }
    lv_unlock();
}

/* ================================================================
 * ui_baby_update — 更新 SHTC3 尿不湿温湿度（线程安全）
 * ================================================================ */
void ui_baby_update(float temp, float humi)
{
    lv_lock();
    char buf[16];

    lv_snprintf(buf, sizeof(buf), "%.1f°C", temp);
    lv_label_set_text(label_shtc3_temp_value, buf);

    lv_snprintf(buf, sizeof(buf), "%.1f%%", humi);
    lv_label_set_text(label_shtc3_humi_value, buf);

    lv_unlock();
}

/* ================================================================
 * ui_baby_set_alarm — 控制 SHTC3 湿度报警指示
 * ================================================================ */
void ui_baby_set_alarm(rt_bool_t alarm)
{
    lv_lock();
    if (alarm) {
        lv_obj_clear_flag(shtc3_alarm_icon, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(card_shtc3_humi, COLOR_ALARM, 0);
        lv_obj_set_style_border_width(card_shtc3_humi, 3, 0);
    } else {
        lv_obj_add_flag(shtc3_alarm_icon, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(card_shtc3_humi, lv_color_hex(0xDDDDDD), 0);
        lv_obj_set_style_border_width(card_shtc3_humi, 2, 0);
    }
    lv_unlock();
}

/* ================================================================
 * ui_env_create — 创建主界面
 * ================================================================ */
void ui_env_create(void)
{
    lv_obj_t *scr = lv_scr_act();

    /* ---- 背景渐变 ---- */
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x4A90E2), 0);
    lv_obj_set_style_bg_grad_color(scr, lv_color_hex(0x50E3C2), 0);
    lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, 0);

    /* ---- 顶部标题 ---- */
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Temp & Humidity Monitor");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, -16, 8);

    /* ================================================================
     * 第一行：AHT10 环境温度 + 环境湿度
     * ================================================================ */
    lv_obj_t *card_aht_temp = create_sensor_card(scr, "Env Temp",
                                                  LV_SYMBOL_WARNING, COLOR_ENV,
                                                  &label_aht_temp_value);
    lv_obj_align(card_aht_temp, LV_ALIGN_TOP_LEFT, 16, 45);

    lv_obj_t *card_aht_humi = create_sensor_card(scr, "Env Humi",
                                                  LV_SYMBOL_HOME, COLOR_ENV,
                                                  &label_aht_humi_value);
    lv_obj_align(card_aht_humi, LV_ALIGN_TOP_RIGHT, -16, 45);

    /* ================================================================
     * 第二行：SHTC3 尿不湿温度 + 尿不湿湿度
     * ================================================================ */
    lv_obj_t *card_shtc3_temp = create_sensor_card(scr, "Diaper Temp",
                                                    LV_SYMBOL_WARNING, COLOR_BABY,
                                                    &label_shtc3_temp_value);
    lv_obj_align(card_shtc3_temp, LV_ALIGN_TOP_LEFT, 16, 255);

    card_shtc3_humi = create_sensor_card(scr, "Diaper Humi",
                                          LV_SYMBOL_HOME, COLOR_BABY,
                                          &label_shtc3_humi_value);
    lv_obj_align(card_shtc3_humi, LV_ALIGN_TOP_RIGHT, -16, 255);

    /* ---- SHTC3 湿度卡的报警图标（右上角，初始隐藏） ---- */
    shtc3_alarm_icon = lv_label_create(card_shtc3_humi);
    lv_label_set_text(shtc3_alarm_icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(shtc3_alarm_icon, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(shtc3_alarm_icon, COLOR_ALARM, 0);
    lv_obj_align(shtc3_alarm_icon, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_add_flag(shtc3_alarm_icon, LV_OBJ_FLAG_HIDDEN);

    /* ================================================================
     * 底部折线图（仅追踪 AHT10 环境数据）
     * ================================================================ */
    chart = lv_chart_create(scr);
    lv_obj_set_size(chart, 420, 220);
    lv_obj_align(chart, LV_ALIGN_BOTTOM_MID, -16, -15);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, MAX_POINTS);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_set_div_line_count(chart, 5, 5);

    ser_aht_temp = lv_chart_add_series(chart, lv_color_hex(0xFF6B6B), LV_CHART_AXIS_PRIMARY_Y);
    ser_aht_humi = lv_chart_add_series(chart, lv_color_hex(0x4A90E2), LV_CHART_AXIS_PRIMARY_Y);

    /* 初始隐藏所有数据点 */
    for (int i = 0; i < MAX_POINTS; i++) {
        chart_temp_data[i] = LV_CHART_POINT_NONE;
        chart_humi_data[i] = LV_CHART_POINT_NONE;
        lv_chart_set_value_by_id(chart, ser_aht_temp, i, LV_CHART_POINT_NONE);
        lv_chart_set_value_by_id(chart, ser_aht_humi, i, LV_CHART_POINT_NONE);
    }

    /* 图例 */
    lv_obj_t *legend_temp = lv_label_create(chart);
    lv_label_set_text(legend_temp, "Env Temp");
    lv_obj_set_style_text_color(legend_temp, lv_color_hex(0xFF6B6B), 0);
    lv_obj_set_style_text_font(legend_temp, &lv_font_montserrat_14, 0);
    lv_obj_align(legend_temp, LV_ALIGN_TOP_RIGHT, -70, 5);

    lv_obj_t *legend_humi = lv_label_create(chart);
    lv_label_set_text(legend_humi, "Env Humi");
    lv_obj_set_style_text_color(legend_humi, lv_color_hex(0x4A90E2), 0);
    lv_obj_set_style_text_font(legend_humi, &lv_font_montserrat_14, 0);
    lv_obj_align(legend_humi, LV_ALIGN_TOP_RIGHT, -5, 5);
}
