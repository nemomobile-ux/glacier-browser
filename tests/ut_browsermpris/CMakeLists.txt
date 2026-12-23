set(TESTNAME browsermpris)

add_executable(ut_${TESTNAME} ut_${TESTNAME}.cpp)
target_link_libraries(ut_${TESTNAME}
    Qt6::Core
    Qt6::DBus
    Qt6::Qml
    Qt6::Test
)
# BrowserMpris.qml from the sources; Amber/Mpris is a stub of the Amber.Mpris module
target_compile_definitions(ut_${TESTNAME} PRIVATE
    BROWSER_MPRIS_QML="${CMAKE_SOURCE_DIR}/src/qml/components/BrowserMpris.qml"
    STUB_IMPORT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

add_test(NAME ut_${TESTNAME} COMMAND ut_${TESTNAME})
