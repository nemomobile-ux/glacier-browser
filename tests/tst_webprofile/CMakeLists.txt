find_package(Qt6 COMPONENTS QuickTest REQUIRED)

add_executable(tst_webprofile
    tst_webprofile.cpp
    ${CMAKE_SOURCE_DIR}/src/browsersettings.cpp
    ${CMAKE_SOURCE_DIR}/src/downloadmodel.cpp
)
target_link_libraries(tst_webprofile
    Qt6::Quick
    Qt6::QuickTest
    Qt6::WebEngineQuick
)

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(NEMOTRANSFERENGINE nemotransferengine-qt6)
endif()
if(NEMOTRANSFERENGINE_FOUND)
    target_include_directories(tst_webprofile PRIVATE ${NEMOTRANSFERENGINE_INCLUDE_DIRS})
    target_link_libraries(tst_webprofile ${NEMOTRANSFERENGINE_LIBRARIES})
    target_compile_definitions(tst_webprofile PRIVATE HAVE_NEMO_TRANSFERENGINE)
endif()

# The second run starts a new process on the same storage: the value of the first run must still be there.
set(STORAGE ${CMAKE_CURRENT_BINARY_DIR}/storage)
add_test(NAME tst_webprofile_clean COMMAND ${CMAKE_COMMAND} -E rm -rf ${STORAGE})
add_test(NAME tst_webprofile COMMAND tst_webprofile -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_webprofile.qml)
add_test(NAME tst_webprofile_restart
    COMMAND tst_webprofile -input ${CMAKE_CURRENT_SOURCE_DIR}/restart/tst_webprofile_restart.qml)
set_tests_properties(tst_webprofile_clean PROPERTIES FIXTURES_SETUP webprofile_clean)
set_tests_properties(tst_webprofile PROPERTIES FIXTURES_REQUIRED webprofile_clean FIXTURES_SETUP webprofile_stored)
set_tests_properties(tst_webprofile_restart PROPERTIES FIXTURES_REQUIRED webprofile_stored)
set_tests_properties(tst_webprofile tst_webprofile_restart PROPERTIES
    ENVIRONMENT "XDG_DATA_HOME=${STORAGE}/data;XDG_CACHE_HOME=${STORAGE}/cache")
