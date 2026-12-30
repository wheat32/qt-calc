# 3.21 covers every current distro (Ubuntu 22.04 ships 3.22, Debian 12 ships
# 3.25). Nothing in this project needs anything newer, and requiring a version
# newer than the distro's blocks source builds for no benefit.
cmake_minimum_required(VERSION 3.21)
project(qt_calc CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF) # Strict conformance, no GNU/MSVC extensions
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 COMPONENTS
        Core
        Gui
        Network
        Widgets
        Svg
        DBus
        REQUIRED)

# Arbitrary precision arithmetic (GNU MPFR, on top of GMP). MPFR has shipped a
# pkg-config file only since 4.0.2, and no CMake package at all, so it is
# looked up by hand.
find_path(MPFR_INCLUDE_DIR mpfr.h REQUIRED)
find_library(MPFR_LIBRARY mpfr REQUIRED)
find_library(GMP_LIBRARY gmp REQUIRED)

# Without the Linguist tools the app is built in English only. The packages
# pass -DREQUIRE_TRANSLATIONS=ON, so none can be built that way unnoticed.
option(REQUIRE_TRANSLATIONS "Stop the build if the translations cannot be compiled" OFF)
if(REQUIRE_TRANSLATIONS)
    find_package(Qt6 COMPONENTS LinguistTools REQUIRED)
else()
    find_package(Qt6 COMPONENTS LinguistTools QUIET)
endif()

# Everything without a window: compiled once, for the app and for the tests.
set(LOGIC_SOURCES
        appConfig.h
        appConfig.cpp
        appMode.h
        appMode.cpp
        appVersion.h
        debug.h
        historyStore.h
        historyStore.cpp
        jsonFile.h
        keyboardInput.h
        keyboardInput.cpp
        localization.h
        localization.cpp
        releaseFeed.h
        releaseFeed.cpp
        releaseVersion.h
        releaseVersion.cpp
        engine/calculatorEngine.h
        engine/calculatorEngine.cpp
        engine/infixEngine.h
        engine/memoryStore.h
        engine/numberEntry.h
        engine/numberEntry.cpp
        engine/programmerEngine.h
        engine/programmerEngine.cpp
        engine/sharedMemory.h
        math/constants.h
        math/constants.cpp
        math/contour.h
        math/contour.cpp
        math/dateDifference.h
        math/dateDifference.cpp
        math/expression.h
        math/expression.cpp
        math/graphMath.h
        math/graphMath.cpp
        math/graphParameter.h
        math/graphParameter.cpp
        math/keyPoints.h
        math/keyPoints.cpp
        math/number.h
        math/number.cpp
        math/numberFormat.h
        math/numberFormat.cpp
        math/region.h
        math/region.cpp
        math/statistics.h
        math/statistics.cpp
        math/unitConversion.h
        math/unitConversion.cpp
        platform/appearanceParsing.h
        platform/appearanceParsing.cpp
        platform/packageUtils.h
        update/appImageReplacer.h
        update/appImageReplacer.cpp
)

set(APP_SOURCES
        main.cpp
        browser.h
        mainWindow.h
        mainWindow.cpp
        modeInfo.h
        modeInfo.cpp
        themeManager.h
        themeManager.cpp
        pages/calcPage.h
        pages/calcPage.cpp
        pages/calculatorPage.h
        pages/calculatorPage.cpp
        pages/converterPage.h
        pages/converterPage.cpp
        pages/datePage.h
        pages/datePage.cpp
        pages/expressionPage.h
        pages/expressionPage.cpp
        pages/graphingPage.h
        pages/graphingPage.cpp
        pages/programmerPage.h
        pages/programmerPage.cpp
        pages/settingsPage.h
        pages/settingsPage.cpp
        pages/statisticsPage.h
        pages/statisticsPage.cpp
        platform/desktopAppearance.h
        platform/desktopAppearance.cpp
        platform/keepOnTop.h
        platform/keepOnTop.cpp
        update/updater.h
        update/updater.cpp
        widgets/bitPanel.h
        widgets/bitPanel.cpp
        widgets/calcButton.h
        widgets/calcButton.cpp
        widgets/constantPicker.h
        widgets/constantPicker.cpp
        widgets/displayLabel.h
        widgets/displayLabel.cpp
        widgets/flyout.h
        widgets/flyout.cpp
        widgets/graphPanels.h
        widgets/graphPanels.cpp
        widgets/graphView.h
        widgets/graphView.cpp
        widgets/keypad.h
        widgets/keypad.cpp
        widgets/navigationPane.h
        widgets/navigationPane.cpp
        widgets/numberField.h
        widgets/numberField.cpp
        widgets/numpadPoint.h
        widgets/numpadPoint.cpp
        widgets/parameterRow.h
        widgets/parameterRow.cpp
        widgets/recordList.h
        widgets/recordList.cpp
        widgets/sidePanel.h
        widgets/sidePanel.cpp
        widgets/svgIcon.h
        widgets/svgIcon.cpp
        widgets/toggleSwitch.h
        widgets/toggleSwitch.cpp
        widgets/updatePanel.h
        widgets/updatePanel.cpp
        resources.qrc
)

# The tree is warning-clean under these; keeping them on means it stays that way.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Qt links OpenGL into every app, which then does not start on systems without
# libOpenGL.so.0 (Ubuntu does not install it by default). Nothing here uses it.
get_target_property(qt_gui_libraries Qt6::Gui INTERFACE_LINK_LIBRARIES)
list(FILTER qt_gui_libraries EXCLUDE REGEX "WrapOpenGL")
set_target_properties(Qt6::Gui PROPERTIES INTERFACE_LINK_LIBRARIES "${qt_gui_libraries}")

add_library(calc_logic STATIC ${LOGIC_SOURCES})
target_include_directories(calc_logic
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
        PUBLIC ${MPFR_INCLUDE_DIR}
)
target_link_libraries(calc_logic
        PUBLIC Qt6::Core
        PUBLIC Qt6::Gui
        PUBLIC ${MPFR_LIBRARY}
        PUBLIC ${GMP_LIBRARY}
)

add_executable(qt-calc ${APP_SOURCES})

# Where the app looks for newer releases. For forks, and for testing an update
# before it is released.
set(UPDATE_FEED_URL "https://api.github.com/repos/wheat32/qt-calc/releases" CACHE STRING
        "GitHub API address of the list of releases")
target_compile_definitions(qt-calc PRIVATE UPDATE_FEED_URL="${UPDATE_FEED_URL}")

if(Qt6LinguistTools_FOUND)
    # The app's languages, as codes, each with its i18n/qt_calc_<code>.ts and its name in the
    # list in localization.cpp. After adding one, build the update_translations target to fill its
    # file. "en" is the template of every string.
    set(APP_LANGUAGES
            af am ar az be bg bn bs ca cs cy da de de_CH el en en_GB eo es es_419 et eu fa fi fil fr
            fr_CA ga gl gu he hi hr hu hy id is it ja ka kk km kn ko lt lv mk ml mn mr ms my nb ne
            nl nn pa pl pt_BR pt_PT ro ru si sk sl sq sr sr_Latn sv sw ta te th tr uk ur uz vi zh_CN
            zh_HK zh_TW
    )
    set(APP_TS_FILES "")
    foreach(language IN LISTS APP_LANGUAGES)
        set(ts_file "${CMAKE_CURRENT_SOURCE_DIR}/i18n/qt_calc_${language}.ts")
        # A new language's file starts out knowing its language: Qt would guess it from the file
        # name, and lrelease could then get the plural rules wrong.
        if(NOT EXISTS "${ts_file}")
            file(WRITE "${ts_file}" "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<!DOCTYPE TS>\n"
                                    "<TS version=\"2.1\" language=\"${language}\" sourcelanguage=\"en\"/>\n")
        endif()
        list(APPEND APP_TS_FILES "${ts_file}")
    endforeach()
    # The strings of both targets, compiled into the app.
    qt_add_lupdate(SOURCE_TARGETS qt-calc calc_logic
            TS_FILES ${APP_TS_FILES}
            LUPDATE_TARGET update_translations
            NO_GLOBAL_TARGET
    )
    qt_add_lrelease(TS_FILES ${APP_TS_FILES}
            QM_FILES_OUTPUT_VARIABLE APP_QM_FILES
            NO_GLOBAL_TARGET
    )
    qt_add_resources(qt-calc translations
            PREFIX "/i18n"
            BASE "${CMAKE_CURRENT_BINARY_DIR}"
            FILES ${APP_QM_FILES}
    )
else()
    message(WARNING "Qt6LinguistTools not found - translations will not be compiled.")
endif()

target_link_libraries(qt-calc PRIVATE
        calc_logic
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::Widgets
        Qt6::Svg
        Qt6::DBus
)

install(TARGETS qt-calc
        RUNTIME DESTINATION bin
)

# The desktop file and icon are installed under the app ID, matching the
# metainfo's <launchable> and the names Flatpak requires.
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../io.github.wheat32.QtCalc.desktop
        DESTINATION share/applications
)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../io.github.wheat32.QtCalc.svg
        DESTINATION share/icons/hicolor/scalable/apps
)

# The metainfo is generated so its release always matches version.json. The
# release date is the date of the commit being built: releases are tagged on the
# commit pushed to main, so for a release it's the day it was published. Without
# git (e.g. a source archive), it falls back to the build date.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/version.json VERSION_JSON)
string(JSON APP_VERSION GET "${VERSION_JSON}" app_version)
string(JSON APP_PRERELEASE_VERSION ERROR_VARIABLE PRERELEASE_ERROR GET "${VERSION_JSON}" prerelease_version)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS version.json)

# The same rule as AppVersion::Info::fullVersion() and the release workflow:
# an empty or missing prerelease_version is a normal release.
if(PRERELEASE_ERROR OR "${APP_PRERELEASE_VERSION}" STREQUAL "")
    set(APP_FULL_VERSION "${APP_VERSION}")
    set(APP_RELEASE_TYPE "stable")
else()
    set(APP_FULL_VERSION "${APP_VERSION}-${APP_PRERELEASE_VERSION}")
    set(APP_RELEASE_TYPE "development")
endif()

find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(COMMAND ${GIT_EXECUTABLE} log -1 --format=%cd --date=short
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE APP_RELEASE_DATE
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
    )
endif()
if("${APP_RELEASE_DATE}" STREQUAL "")
    string(TIMESTAMP APP_RELEASE_DATE "%Y-%m-%d" UTC)
endif()

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/../io.github.wheat32.QtCalc.metainfo.xml.in
        ${CMAKE_CURRENT_BINARY_DIR}/io.github.wheat32.QtCalc.metainfo.xml
        @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.wheat32.QtCalc.metainfo.xml
        DESTINATION share/metainfo
)

#  Tests (packages that only install the app pass -DBUILD_TESTING=OFF)
option(BUILD_TESTING "Build the unit tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
