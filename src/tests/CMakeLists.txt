find_package(Qt6 COMPONENTS Test REQUIRED)

#  Helper macro
# add_qt_test(name)
# Creates the test <name> from <name>.cpp, links it with calc_logic and
# Qt6::Test, and registers it with CTest so `ctest` picks it up.
macro(add_qt_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE
        calc_logic
        Qt6::Core
        Qt6::Test
    )
    add_test(NAME ${name} COMMAND ${name})
endmacro()

add_qt_test(tst_appearanceParsing)
add_qt_test(tst_appImageReplacer)
add_qt_test(tst_appVersion)
# Embeds the real version.json.
target_sources(tst_appVersion PRIVATE ../resources.qrc)
add_qt_test(tst_calculatorEngine)
add_qt_test(tst_constants)
add_qt_test(tst_dateDifference)
add_qt_test(tst_expression)
add_qt_test(tst_contour)
add_qt_test(tst_graphMath)
add_qt_test(tst_graphParameter)
add_qt_test(tst_keyboardInput)
add_qt_test(tst_keyPoints)
add_qt_test(tst_localization)
# Compares the languages in the code with the translations there are.
target_compile_definitions(tst_localization PRIVATE TRANSLATIONS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../i18n")
add_qt_test(tst_number)
add_qt_test(tst_numberFormat)
add_qt_test(tst_packageUtils)
add_qt_test(tst_programmerEngine)
add_qt_test(tst_region)
add_qt_test(tst_releaseFeed)
add_qt_test(tst_releaseVersion)
add_qt_test(tst_statistics)
add_qt_test(tst_stores)
add_qt_test(tst_unitConversion)
