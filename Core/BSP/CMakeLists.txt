add_library(bsp STATIC
    Can/bsp_can.c
    Adc/bsp_adc1.c
    Spi/bsp_spi1.c
    Uart/bsp_uart3.c
    Key/bsp_key.c
    Tim/bsp_tim1.c
    Tim/bsp_tim2.c
    Tim/bsp_tim3.c
)

target_include_directories(bsp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Can
    ${CMAKE_CURRENT_SOURCE_DIR}/Adc
    ${CMAKE_CURRENT_SOURCE_DIR}/Spi
    ${CMAKE_CURRENT_SOURCE_DIR}/Uart
    ${CMAKE_CURRENT_SOURCE_DIR}/Key
    ${CMAKE_CURRENT_SOURCE_DIR}/Tim
    ${CMAKE_SOURCE_DIR}/Core/Inc
)

target_link_libraries(bsp PUBLIC
    stm32cubemx
)
