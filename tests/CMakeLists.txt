include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(ut_tabmodel)
add_subdirectory(ut_historymodel)
add_subdirectory(ut_bookmarksmodel)
add_subdirectory(ut_searchenginemodel)
add_subdirectory(ut_downloadmodel)
add_subdirectory(ut_browsersettings)
