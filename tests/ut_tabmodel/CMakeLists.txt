set(TESTNAME tabmodel)
set(SRC
    ut_${TESTNAME}.cpp
    ${CMAKE_SOURCE_DIR}/src/tabmodel.cpp
)

add_executable(ut_${TESTNAME} ${SRC})
target_link_libraries(ut_${TESTNAME}
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

add_test(NAME ut_${TESTNAME} COMMAND ut_${TESTNAME})
