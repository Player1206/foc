add_library(canfestival_port STATIC
    canfestival_can.c
    canfestival_timer.c
)

target_include_directories(canfestival_port PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(canfestival_port PUBLIC
    canfestival
    bsp
    stm32cubemx
)
