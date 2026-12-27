# ==============================================================================
# sync_drivers_config.cmake
# Locates `drivers_config/` inside a Libero project's exported firmware folder,
# copies it cleanly into `boards/<board>/drivers_config/`, and normalizes
# Libero's `#include "../../CMSIS/..."` paths to bare `"m2sxxx.h"` headers so
# CMake compiles out of the box without manual edits.
#
# Usage:
#   cmake -DFPGA_BUILD_DIR=<path>/build -DDESIGN=<design> -DBOARD_DIR=<path>/boards/<board> -P sync_drivers_config.cmake
# ==============================================================================

if(NOT DEFINED FPGA_BUILD_DIR OR NOT DEFINED DESIGN OR NOT DEFINED BOARD_DIR)
    message(FATAL_ERROR "Usage: cmake -DFPGA_BUILD_DIR=... -DDESIGN=... -DBOARD_DIR=... -P sync_drivers_config.cmake")
endif()

# Map legacy aliases if passed
if(DESIGN STREQUAL "maxtouch_ac320007")
    set(EFF_DESIGN "ili9488_maxtouch")
elseif(DESIGN STREQUAL "waveshare_lcd")
    set(EFF_DESIGN "hx8347d_xpt2046")
else()
    set(EFF_DESIGN "${DESIGN}")
endif()

set(PRJ_DIR "${FPGA_BUILD_DIR}/m2s_${EFF_DESIGN}")

# Search both explicit export_firmware location (`export/firmware/drivers_config`)
# and Libero's internal generated location (`firmware/drivers_config`)
set(_CANDIDATES
    "${PRJ_DIR}/export/firmware/drivers_config"
    "${PRJ_DIR}/firmware/drivers_config"
)

set(SRC_DRIVERS_CFG "")
foreach(_cand ${_CANDIDATES})
    if(EXISTS "${_cand}/sys_config/sys_config.c")
        set(SRC_DRIVERS_CFG "${_cand}")
        break()
    endif()
endforeach()

if(NOT SRC_DRIVERS_CFG)
    message(FATAL_ERROR
        "[FPGA-SYNC] Exported drivers_config not found under '${PRJ_DIR}'.\n"
        "Run 'make fpga-export-fw DESIGN=${DESIGN}' (or 'make fpga-sync-fw DESIGN=${DESIGN}') first so Libero exports firmware."
    )
endif()

set(DST_DRIVERS_CFG "${BOARD_DIR}/drivers_config")

message(STATUS "[FPGA-SYNC] Source      : ${SRC_DRIVERS_CFG}")
message(STATUS "[FPGA-SYNC] Destination : ${DST_DRIVERS_CFG}")

# Remove stale drivers_config (e.g. old sys_config_mddr_define.h when switching back to non-DDR design)
file(REMOVE_RECURSE "${DST_DRIVERS_CFG}")
file(MAKE_DIRECTORY "${BOARD_DIR}")
file(COPY "${SRC_DRIVERS_CFG}" DESTINATION "${BOARD_DIR}")

# Patch Libero's hardcoded `#include "../../CMSIS/..."` in sys_config/*.c and *.h
# so out-of-tree CMake builds resolve `m2sxxx.h` and `sys_init_cfg_types.h` via target_include_directories
file(GLOB_RECURSE _SYS_CFG_FILES
    "${DST_DRIVERS_CFG}/*.c"
    "${DST_DRIVERS_CFG}/*.h"
)

foreach(_f ${_SYS_CFG_FILES})
    file(READ "${_f}" _content)
    string(REPLACE "../../CMSIS/" "" _patched "${_content}")
    if(NOT "${_patched}" STREQUAL "${_content}")
        file(WRITE "${_f}" "${_patched}")
        get_filename_component(_fname "${_f}" NAME)
        message(STATUS "[FPGA-SYNC] Normalized CMSIS include paths in ${_fname}")
    endif()
endforeach()

file(GLOB_RECURSE _SYNCED_LIST RELATIVE "${DST_DRIVERS_CFG}" "${DST_DRIVERS_CFG}/*")
list(SORT _SYNCED_LIST)
foreach(_item ${_SYNCED_LIST})
    message(STATUS "[FPGA-SYNC] Synced: drivers_config/${_item}")
endforeach()
