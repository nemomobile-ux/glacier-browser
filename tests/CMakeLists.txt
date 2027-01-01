include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(ut_tabmodel)
add_subdirectory(ut_historymodel)
add_subdirectory(ut_bookmarksmodel)
add_subdirectory(ut_searchenginemodel)
add_subdirectory(ut_downloadmodel)
add_subdirectory(ut_browsersettings)
add_subdirectory(ut_browsermpris)

add_test(NAME desktop_file COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/desktop-file.sh ${CMAKE_SOURCE_DIR}/glacier-browser.desktop)

# A second start with a link: dbus-run-session gives the two starts a session bus of their own
add_test(NAME second_start COMMAND dbus-run-session -- ${CMAKE_CURRENT_SOURCE_DIR}/second-start.sh
    ${CMAKE_CURRENT_BINARY_DIR}/second-start-home $<TARGET_FILE:glacier-browser>)
set(SECOND_START_ENVIRONMENT
    QT_QPA_PLATFORM=offscreen
    QTWEBENGINE_DISABLE_SANDBOX=1
    GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/steps/second-start.steps)
set_tests_properties(second_start PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "${SECOND_START_ENVIRONMENT}")

# UI steps: steps/glacier-browser.steps runs in the application (libglacierapp 1.2.11 runs GLACIER_TEST_STEPS) in a
# home folder with local web pages. Screenshots go to build/screenshots, which the CI uploads.
find_package(Glacier 1.2.11 COMPONENTS App REQUIRED)

add_test(NAME ui_steps COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/ui-steps-home.sh ${CMAKE_CURRENT_BINARY_DIR}/ui-steps-home
    $<TARGET_FILE:glacier-browser>)
set(UI_STEPS_ENVIRONMENT
    QT_QPA_PLATFORM=offscreen
    QTWEBENGINE_DISABLE_SANDBOX=1
    GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/steps/glacier-browser.steps
    GLACIER_TEST_DIR=${CMAKE_BINARY_DIR}/screenshots)
set_tests_properties(ui_steps PROPERTIES
    TIMEOUT 300
    ENVIRONMENT "${UI_STEPS_ENVIRONMENT}")

# A private tab gets the user agent and the download folder of the settings
add_test(NAME private_profile COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/ui-steps-home.sh
    ${CMAKE_CURRENT_BINARY_DIR}/private-profile-home $<TARGET_FILE:glacier-browser>)
set(PRIVATE_PROFILE_ENVIRONMENT
    QT_QPA_PLATFORM=offscreen
    QTWEBENGINE_DISABLE_SANDBOX=1
    GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/steps/private-profile.steps)
set_tests_properties(private_profile PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "${PRIVATE_PROFILE_ENVIRONMENT}")
add_subdirectory(tst_pdfviewer)
add_subdirectory(tst_webprofile)
add_subdirectory(tst_addressline)
