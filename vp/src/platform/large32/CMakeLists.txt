file(GLOB_RECURSE HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

add_executable(large32-vp
        large32_main.cpp
        ${HEADERS})

target_link_libraries(large32-vp rv32 platform-common gdb-mc
	${Boost_LIBRARIES} systemc pthread)

INSTALL(TARGETS large32-vp RUNTIME DESTINATION bin)
