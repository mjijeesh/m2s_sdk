set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m3)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Auto-discover any version of xPack GNU Arm Embedded GCC installed under C:/xpack or ~/.local/xPacks
file(GLOB _XPACK_BINS
    "C:/xpack/xpack-arm-none-eabi-gcc-*/bin"
    "$ENV{USERPROFILE}/AppData/Roaming/xPacks/@xpack-dev-tools/arm-none-eabi-gcc/*/\.content/bin"
    "$ENV{HOME}/.local/xPacks/@xpack-dev-tools/arm-none-eabi-gcc/*/.content/bin"
    "/opt/xpack-arm-none-eabi-gcc-*/bin"
)
if(_XPACK_BINS)
    list(SORT _XPACK_BINS COMPARE NATURAL ORDER DESCENDING)
endif()

# Search order: 1. TOOLCHAIN_BIN env var -> 2. xPack GCC (primary) -> 3. PATH -> 4. SoftConsole fallback
find_program(_ARM_GCC arm-none-eabi-gcc
    PATHS
        "$ENV{TOOLCHAIN_BIN}"
        ${_XPACK_BINS}
    NO_DEFAULT_PATH
)

if(NOT _ARM_GCC)
    find_program(_ARM_GCC arm-none-eabi-gcc
        HINTS
            "C:/Microchip/SoftConsole-v2022.2-RISC-V-747/arm-none-eabi-gcc/bin"
            "C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin"
    )
endif()

if(_ARM_GCC)
    get_filename_component(_TC_DIR "${_ARM_GCC}" DIRECTORY)
    set(_PREFIX "${_TC_DIR}/arm-none-eabi-")
    message(STATUS "[SDK] Using ARM GCC toolchain: ${_TC_DIR}")
else()
    set(_PREFIX "arm-none-eabi-")
endif()

if(WIN32)
    set(_EXT ".exe")
else()
    set(_EXT "")
endif()

set(CMAKE_C_COMPILER   "${_PREFIX}gcc${_EXT}")
set(CMAKE_ASM_COMPILER "${_PREFIX}gcc${_EXT}")
set(CMAKE_OBJCOPY      "${_PREFIX}objcopy${_EXT}" CACHE FILEPATH "objcopy")
set(CMAKE_OBJDUMP      "${_PREFIX}objdump${_EXT}" CACHE FILEPATH "objdump")
set(CMAKE_SIZE         "${_PREFIX}size${_EXT}"    CACHE FILEPATH "size")
