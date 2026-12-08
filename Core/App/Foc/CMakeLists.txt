add_library(user_foc STATIC
    UserFoc.c
    FocEncoder.c
    FOC_math.c
    Motor.c
    PID.c
    Cia402.c
)

target_include_directories(user_foc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Core/Inc
)

target_link_libraries(user_foc PUBLIC
    bsp
    stm32cubemx
)
