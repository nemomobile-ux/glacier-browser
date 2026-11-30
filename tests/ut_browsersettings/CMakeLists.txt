set(TESTNAME browsersettings)
set(SRC
    ut_${TESTNAME}.cpp
    ${CMAKE_SOURCE_DIR}/src/browsersettings.cpp
    ${CMAKE_SOURCE_DIR}/src/downloadmodel.cpp
)

add_executable(ut_${TESTNAME} ${SRC})
target_link_libraries(ut_${TESTNAME}
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::WebEngineQuick
    Qt6::Test
)

add_test(NAME ut_${TESTNAME} COMMAND ut_${TESTNAME})
