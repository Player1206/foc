set(CMAKE_SYSTEM_NAME               Generic)
set(CMAKE_SYSTEM_PROCESSOR          arm)

# Allow a specific installation to be selected without changing PATH.
set(STM32_GNU_TOOLCHAIN_ROOT "" CACHE PATH
    "Root directory of the GNU Tools for STM32 installation")

if(NOT STM32_GNU_TOOLCHAIN_ROOT AND DEFINED ENV{STM32_GNU_TOOLCHAIN_ROOT})
    set(STM32_GNU_TOOLCHAIN_ROOT "$ENV{STM32_GNU_TOOLCHAIN_ROOT}")
endif()

# The STM32 VS Code extension stores its toolchain in this location.
if(NOT STM32_GNU_TOOLCHAIN_ROOT AND CMAKE_HOST_WIN32)
    file(GLOB _stm32_gcc_roots LIST_DIRECTORIES true
        "$ENV{LOCALAPPDATA}/stm32cube/bundles/gnu-tools-for-stm32/*")
    list(SORT _stm32_gcc_roots COMPARE NATURAL ORDER DESCENDING)
    foreach(_stm32_gcc_root IN LISTS _stm32_gcc_roots)
        if(EXISTS "${_stm32_gcc_root}/bin/arm-none-eabi-gcc.exe")
            set(STM32_GNU_TOOLCHAIN_ROOT "${_stm32_gcc_root}")
            break()
        endif()
    endforeach()
endif()

set(_stm32_gcc_hints)
if(STM32_GNU_TOOLCHAIN_ROOT)
    list(APPEND _stm32_gcc_hints "${STM32_GNU_TOOLCHAIN_ROOT}/bin")
endif()

find_program(STM32_GCC
    NAMES arm-none-eabi-gcc
    HINTS ${_stm32_gcc_hints}
)
find_program(STM32_GXX
    NAMES arm-none-eabi-g++
    HINTS ${_stm32_gcc_hints}
)
find_program(STM32_OBJCOPY
    NAMES arm-none-eabi-objcopy
    HINTS ${_stm32_gcc_hints}
)
find_program(STM32_SIZE
    NAMES arm-none-eabi-size
    HINTS ${_stm32_gcc_hints}
)

if(NOT STM32_GCC)
    message(FATAL_ERROR
        "arm-none-eabi-gcc was not found. Set STM32_GNU_TOOLCHAIN_ROOT "
        "to the GNU Tools for STM32 installation directory or add its bin "
        "directory to PATH.")
endif()

set(CMAKE_C_COMPILER                "${STM32_GCC}" CACHE FILEPATH "C compiler" FORCE)
set(CMAKE_ASM_COMPILER              "${STM32_GCC}" CACHE FILEPATH "ASM compiler" FORCE)
set(CMAKE_CXX_COMPILER              "${STM32_GXX}" CACHE FILEPATH "C++ compiler" FORCE)
set(CMAKE_LINKER                    "${STM32_GXX}" CACHE FILEPATH "Linker" FORCE)
set(CMAKE_OBJCOPY                   "${STM32_OBJCOPY}" CACHE FILEPATH "objcopy" FORCE)
set(CMAKE_SIZE                      "${STM32_SIZE}" CACHE FILEPATH "size" FORCE)

set(CMAKE_EXECUTABLE_SUFFIX_ASM     ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C       ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX     ".elf")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# MCU specific flags
set(TARGET_FLAGS "-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard ")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${TARGET_FLAGS}")
set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic -fdata-sections -ffunction-sections")

set(CMAKE_C_FLAGS_DEBUG "-O0 -g3")
set(CMAKE_C_FLAGS_RELEASE "-Os -g0")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g3")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -g0")

set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics")

set(CMAKE_C_LINK_FLAGS "${TARGET_FLAGS}")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -T \"${CMAKE_SOURCE_DIR}/STM32G474XX_FLASH.ld\"")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nano.specs")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lc -lm -Wl,--end-group")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--print-memory-usage")

set(CMAKE_CXX_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lstdc++ -lsupc++ -Wl,--end-group")

set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -u _printf_float") # 支持浮点数打印
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -lm")