find_package(Qt6 COMPONENTS QuickTest REQUIRED)

add_executable(tst_pdfviewer tst_pdfviewer.cpp)
target_compile_definitions(tst_pdfviewer PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(tst_pdfviewer
    Qt6::Quick
    Qt6::QuickTest
    Qt6::WebEngineQuick
)

add_test(NAME tst_pdfviewer COMMAND tst_pdfviewer)
