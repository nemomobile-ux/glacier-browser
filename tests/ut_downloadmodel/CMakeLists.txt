set(TESTNAME downloadmodel)
set(SRC
    ut_${TESTNAME}.cpp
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

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(NEMOTRANSFERENGINE nemotransferengine-qt6)
endif()
if(NEMOTRANSFERENGINE_FOUND)
    target_include_directories(ut_${TESTNAME} PRIVATE ${NEMOTRANSFERENGINE_INCLUDE_DIRS})
    target_link_libraries(ut_${TESTNAME} ${NEMOTRANSFERENGINE_LIBRARIES})
    target_compile_definitions(ut_${TESTNAME} PRIVATE HAVE_NEMO_TRANSFERENGINE)
endif()

add_test(NAME ut_${TESTNAME} COMMAND ut_${TESTNAME})
# A QGuiApplication: without a display it needs the offscreen platform
set_tests_properties(ut_${TESTNAME} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
