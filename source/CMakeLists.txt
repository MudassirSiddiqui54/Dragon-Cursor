cmake_minimum_required(VERSION 3.24)
project(DesktopDragon VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
include(CTest)

find_package(Qt6 REQUIRED COMPONENTS Core DBus Gui Quick Svg Widgets)
find_package(KWin 6.8.3 EXACT REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(KF6KCMUtils REQUIRED)

add_library(dragon_art STATIC dragon.cpp settings.cpp)
set_target_properties(dragon_art PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(dragon_art PUBLIC Qt6::Gui Qt6::Svg KF6::ConfigCore)
qt_add_resources(dragon_art dragon_assets PREFIX "/desktop-dragon"
    FILES assets/head.svg assets/fin.svg assets/spine.svg)

add_library(desktopdragon MODULE effect.cpp tracking.cpp)
set_target_properties(desktopdragon PROPERTIES PREFIX "")
target_link_libraries(desktopdragon PRIVATE dragon_art KWin::kwin KF6::CoreAddons)
target_link_options(desktopdragon PRIVATE -Wl,--no-undefined)

get_target_property(qtpaths Qt6::qtpaths IMPORTED_LOCATION)
if(NOT qtpaths)
    get_target_property(qtpaths Qt6::qtpaths IMPORTED_LOCATION_RELWITHDEBINFO)
endif()
execute_process(COMMAND "${qtpaths}" --query QT_INSTALL_PLUGINS
    OUTPUT_VARIABLE default_plugin_path OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
set(DESKTOP_DRAGON_PLUGIN_DIR "${default_plugin_path}/kwin/effects/plugins"
    CACHE PATH "KWin native effects plugin directory")
install(TARGETS desktopdragon LIBRARY DESTINATION "${DESKTOP_DRAGON_PLUGIN_DIR}")

add_library(kwin_desktopdragon_config MODULE config.cpp)
set_target_properties(kwin_desktopdragon_config PROPERTIES PREFIX "")
target_link_libraries(kwin_desktopdragon_config PRIVATE dragon_art KF6::KCMUtils Qt6::DBus Qt6::Widgets)
target_link_options(kwin_desktopdragon_config PRIVATE -Wl,--no-undefined)
install(TARGETS kwin_desktopdragon_config LIBRARY DESTINATION "${default_plugin_path}/kwin/effects/configs")

if(BUILD_TESTING)
    add_executable(desktop_dragon_tests tests/check.cpp tracking.cpp)
    target_include_directories(desktop_dragon_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(desktop_dragon_tests PRIVATE dragon_art KWin::kwin KF6::CoreAddons)
    add_test(NAME desktop-dragon COMMAND desktop_dragon_tests "$<TARGET_FILE:desktopdragon>")
    set_tests_properties(desktop-dragon PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(dragon_config_tests tests/config_check.cpp)
    target_include_directories(dragon_config_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(dragon_config_tests PRIVATE dragon_art KF6::KCMUtils Qt6::Widgets)
    add_test(NAME dragon-settings COMMAND dragon_config_tests "$<TARGET_FILE:desktopdragon>" "$<TARGET_FILE:kwin_desktopdragon_config>")
    set_tests_properties(dragon-settings PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
