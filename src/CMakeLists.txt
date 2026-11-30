set(SRC bookmarksmodel.cpp
    browseradaptor.cpp
    browsersettings.cpp
    dbadapter.cpp
    downloadmodel.cpp
    historymodel.cpp
    main.cpp
    searchenginemodel.cpp
    tabmodel.cpp
)

qt_add_resources(RESOURCES qml/glacier-browser.qrc)

add_executable(glacier-browser ${SRC} ${RESOURCES})

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(NEMOTRANSFERENGINE nemotransferengine-qt6)
endif()

target_link_libraries(glacier-browser
	Qt6::Gui
	Qt6::Qml
	Qt6::Quick
	Qt6::WebEngineQuick
	Qt6::Sql
	Qt6::Network
	Qt6::DBus
	Glacier::App)

if(NEMOTRANSFERENGINE_FOUND)
    target_include_directories(glacier-browser PRIVATE ${NEMOTRANSFERENGINE_INCLUDE_DIRS})
    target_link_libraries(glacier-browser ${NEMOTRANSFERENGINE_LIBRARIES})
    target_compile_definitions(glacier-browser PRIVATE HAVE_NEMO_TRANSFERENGINE)
endif()

install(TARGETS glacier-browser RUNTIME
	DESTINATION ${CMAKE_INSTALL_BINDIR})
