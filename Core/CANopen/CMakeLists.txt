add_subdirectory(canfestival)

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

add_subdirectory(port)

add_library(canopen_app STATIC
    canopen_app.c
    canopen_inputs.c
    canopen_outputs.c
    od/FocSlave.c
)

target_include_directories(canopen_app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/od
)

target_link_libraries(canopen_app PUBLIC
    canfestival_port
)
