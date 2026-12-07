add_library(canopen STATIC
    bsp_can.c
    can_test.c
)

target_include_directories(canopen PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(canopen PUBLIC
    stm32cubemx
)
