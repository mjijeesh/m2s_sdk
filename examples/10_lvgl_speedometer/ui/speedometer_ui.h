/**
 * @file speedometer_ui.h
 * @brief Hardware-Agnostic LVGL v9 Speedometer View Module (`ui/`).
 */
#ifndef SPEEDOMETER_UI_H
#define SPEEDOMETER_UI_H

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

#define SPEEDO_MIN_KMH          0
#define SPEEDO_MAX_KMH          270
#define SPEEDO_DEFAULT_KMH      135
#define SPEEDO_DEFAULT_ODO_KM   9138u

typedef enum {
    SPEEDO_GEAR_P = 0u,
    SPEEDO_GEAR_R = 1u,
    SPEEDO_GEAR_N = 2u,
    SPEEDO_GEAR_D = 3u,
    SPEEDO_GEAR_COUNT = 4u
} speedo_gear_t;

typedef struct {
    void (*on_speed_dragged)(int32_t new_speed_kmh, void *user_ctx);
    void (*on_gear_selected)(speedo_gear_t gear, void *user_ctx);
    void (*on_center_tapped)(void *user_ctx);
    void  *user_ctx;
} speedo_ui_callbacks_t;

void        speedometer_ui_create(lv_obj_t *parent,
                                  int32_t hor_res,
                                  int32_t ver_res,
                                  const speedo_ui_callbacks_t *cbs);
void        speedometer_ui_set_speed(int32_t speed_kmh);
void        speedometer_ui_set_odometer(uint32_t distance_km);
void        speedometer_ui_set_gear(speedo_gear_t gear);
void        speedometer_ui_set_status_text(const char *status_txt);
const char *speedometer_ui_gear_name(speedo_gear_t gear);

#endif /* SPEEDOMETER_UI_H */
