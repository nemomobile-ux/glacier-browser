set(TESTNAME searchenginemodel)
set(SRC
    ut_${TESTNAME}.cpp
    ${CMAKE_SOURCE_DIR}/src/searchenginemodel.cpp
)

add_executable(ut_${TESTNAME} ${SRC})
target_link_libraries(ut_${TESTNAME}
    Qt6::Core
    Qt6::Network
    Qt6::Test
)

add_test(NAME ut_${TESTNAME} COMMAND ut_${TESTNAME})
