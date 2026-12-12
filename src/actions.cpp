#include "actions.h"
#include "screens.h"



extern "C"{


    void action_change_screen(lv_event_t * e){
        lv_event_code_t code=lv_event_get_code(e);
        lv_obj_t *currentscr=lv_event_get_target(e);
        if(code == LV_EVENT_CLICKED){
            if(currentscr==objects.batter){
                lv_scr_load(objects.main_screen);
            }
        }
        else if(code == LV_EVENT_GESTURE){
            lv_dir_t dir=lv_indev_get_gesture_dir(lv_indev_get_act());
            lv_obj_t *targetscr=nullptr;
            lv_scr_load_anim_t anim_type=LV_SCR_LOAD_ANIM_NONE;
            uint32_t time_ms=300;
            if(currentscr==objects.main_screen)                         //返回导航栏
            {
                switch (dir)
                {
                case LV_DIR_RIGHT:
                    anim_type=LV_SCR_LOAD_ANIM_MOVE_RIGHT;
                    targetscr=objects.navigation_screen;
                    break;
                default:
                    break;
                }
                if(targetscr!=nullptr)lv_scr_load_anim(targetscr,anim_type,time_ms,0,false);
            }
        }
    }
}