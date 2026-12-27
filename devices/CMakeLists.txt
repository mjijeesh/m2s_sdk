# ==============================================================================
# devices/CMakeLists.txt - Zero-Edit Controller Module Auto-Discovery
# ==============================================================================
# Every subfolder `<ctrl>/CMakeLists.txt` registers `dev::<ctrl>` automatically:
#   dev::bus, dev::gfx, dev::keypad, dev::sst26,
#   dev::ili9488, dev::maxtouch, dev::hx8347d, dev::xpt2046
# ==============================================================================
add_subdirectory(bus)
add_subdirectory(gfx)

file(GLOB _DEV_DIRS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *)
list(SORT _DEV_DIRS)
foreach(_d ${_DEV_DIRS})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_d}"
       AND NOT _d STREQUAL "bus"
       AND NOT _d STREQUAL "gfx"
       AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_d}/CMakeLists.txt")
        message(STATUS "[SDK] Registered device module: dev::${_d}")
        add_subdirectory(${_d})
    endif()
endforeach()
