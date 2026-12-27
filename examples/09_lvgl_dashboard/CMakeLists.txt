sdk_add_example(09_lvgl_dashboard
    SRCS
        main.c
        ui/dashboard_ui.c
    INCS
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

sdk_target_use_lvgl(09_lvgl_dashboard
    CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config
)
