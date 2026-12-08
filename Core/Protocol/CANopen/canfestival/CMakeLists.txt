add_library(canfestival STATIC
    src/dcf.c
    src/emcy.c
    src/lifegrd.c
    src/lss.c
    src/nmtMaster.c
    src/nmtSlave.c
    src/objacces.c
    src/pdo.c
    src/sdo.c
    src/states.c
    src/sync.c
    src/timer.c
)

target_include_directories(canfestival PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/include/cm4
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(canfestival PRIVATE
    CANOPEN_LITTLE_ENDIAN=1
)
