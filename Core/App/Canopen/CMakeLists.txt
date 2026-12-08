add_library(canopen_app STATIC
    canopen_app.c
    canopen_inputs.c
    canopen_outputs.c
    can_test.c
)

target_include_directories(canopen_app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Core/App/Foc
    ${CMAKE_SOURCE_DIR}/Core/Inc
)

target_link_libraries(canopen_app PUBLIC
    canopen_od
    canfestival_port
    user_foc
)
