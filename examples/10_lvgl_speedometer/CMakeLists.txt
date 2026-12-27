sdk_add_example(10_lvgl_speedometer
    SRCS
        main.c
        ui/speedometer_ui.c
        app/speedometer_ctrl.c
    INCS
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
        ${CMAKE_CURRENT_SOURCE_DIR}/app
)

sdk_target_use_lvgl(10_lvgl_speedometer
    CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config
)
