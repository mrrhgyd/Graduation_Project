#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_NAVIGATION_SCREEN = 1,
    SCREEN_ID_MAIN_SCREEN = 2,
    SCREEN_ID_HISTORY_CURRENT = 3,
    _SCREEN_ID_LAST = 3
};

typedef struct _objects_t {
    lv_obj_t *navigation_screen;
    lv_obj_t *main_screen;
    lv_obj_t *history_current;
    lv_obj_t *batter;
    lv_obj_t *history;
    lv_obj_t *battery_curve;
    lv_obj_t *time;
    lv_obj_t *obj0;
    lv_obj_t *voltage_percentage;
    lv_obj_t *voltage;
    lv_obj_t *amp;
} objects_t;

extern objects_t objects;

void create_screen_navigation_screen();
void tick_screen_navigation_screen();

void create_screen_main_screen();
void tick_screen_main_screen();

void create_screen_history_current();
void tick_screen_history_current();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/