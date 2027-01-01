find_package(Qt6 COMPONENTS QuickTest REQUIRED)

add_executable(tst_addressline tst_addressline.cpp)
target_compile_definitions(tst_addressline PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(tst_addressline Qt6::QuickTest)

add_test(NAME tst_addressline COMMAND tst_addressline)
set_tests_properties(tst_addressline PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
