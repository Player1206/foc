add_library(canopen_od STATIC
    FocSlave.c
)

target_include_directories(canopen_od PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(canopen_od PUBLIC
    canfestival
)
