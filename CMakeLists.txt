cmake_minimum_required(VERSION 3.21)
# VERSION holds the version; scripts/release bumps it.
file(STRINGS VERSION RICE_VERSION LIMIT_COUNT 1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION)
project(rice-qt6 VERSION ${RICE_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(GNUInstallDirs)
option(RICE_QT6_TESTS "Build the tests" ON)
option(RICE_QT6_WERROR "Treat warnings as errors" ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Qml)
find_package(PkgConfig REQUIRED)
# rice-colors, linked as the shared library (design: rice-qt6, "Colors and rice-colors").
pkg_check_modules(RICECOL REQUIRED IMPORTED_TARGET rice-colors)
pkg_check_modules(RICEINI REQUIRED IMPORTED_TARGET rice-ini)
pkg_check_modules(RICEDES REQUIRED IMPORTED_TARGET rice-design)

add_compile_options(-Wall -Wextra -Wpedantic)
if(RICE_QT6_WERROR)
  add_compile_options(-Werror)
endif()

# Everything the plugins share: no plugin header is included from here.
# The element ids of the two manifests, as a table: [Element.<id>] is checked against it.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(RICE_ELEMENTS_TABLE ${CMAKE_BINARY_DIR}/generated/elements-table.cpp)
set(RICE_ELEMENT_HOOKS ${CMAKE_BINARY_DIR}/generated/element-hooks-table.cpp)
add_custom_command(OUTPUT ${RICE_ELEMENTS_TABLE} ${RICE_ELEMENT_HOOKS}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/generated
  COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/src/core/elements.py
          ${CMAKE_CURRENT_SOURCE_DIR}/data/element-hooks.yaml
          ${CMAKE_CURRENT_SOURCE_DIR}/data/element-hooks-quick.yaml ${RICE_ELEMENTS_TABLE} ${RICE_ELEMENT_HOOKS}
  DEPENDS src/core/elements.py data/element-hooks.yaml data/element-hooks-quick.yaml
  COMMENT "Generating the element tables")

add_library(rice-core STATIC
  src/core/ini.cpp src/core/design.cpp src/core/rules.cpp src/core/theme.cpp src/core/exportenv.cpp
  src/core/elements.cpp ${RICE_ELEMENTS_TABLE})
target_include_directories(rice-core PUBLIC src/core)
target_compile_definitions(rice-core PUBLIC RICE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
  RICE_DESIGN_DIR="${CMAKE_INSTALL_FULL_DATADIR}/rice-qt6/designs")
target_link_libraries(rice-core PUBLIC Qt6::Gui PkgConfig::RICECOL PkgConfig::RICEINI PkgConfig::RICEDES)

if(RICE_QT6_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# --- env generator: [Export] in qt6.conf -> rice-qt6.env, validated ---
add_executable(rice-qt6-env src/tools/rice-qt6-env.cpp)
target_link_libraries(rice-qt6-env PRIVATE rice-core)
set_target_properties(rice-qt6-env PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out/bin)

# --- platform theme plugin (private Qt API: rebuild per Qt minor) ---
find_package(Qt6 REQUIRED COMPONENTS GuiPrivate)
add_library(rice-theme MODULE src/plugin/themeplugin.cpp)
set_target_properties(rice-theme PROPERTIES OUTPUT_NAME rice
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out/platformthemes PREFIX "")
target_link_libraries(rice-theme PRIVATE rice-core Qt6::GuiPrivate)

# --- style plugin ---
file(GLOB RICE_PAINTERS CONFIGURE_DEPENDS src/style/painters/*.cpp)
add_library(rice-style-core STATIC src/style/ricestyle.cpp ${RICE_PAINTERS} ${RICE_ELEMENT_HOOKS})
target_include_directories(rice-style-core PUBLIC src/style)
target_link_libraries(rice-style-core PUBLIC rice-core Qt6::Widgets)
add_library(rice-style MODULE src/plugin/styleplugin.cpp)
set_target_properties(rice-style PROPERTIES OUTPUT_NAME rice
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out/styles PREFIX "")
target_link_libraries(rice-style PRIVATE rice-style-core)

# --- Quick Controls style: qml/rice/ is a style directory (QT_QUICK_CONTROLS_STYLE=<path>) ---
add_library(ricequick MODULE src/quick/ricequick.cpp)
set_target_properties(ricequick PROPERTIES OUTPUT_NAME ricequick
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out/qml/rice)
target_link_libraries(ricequick PRIVATE rice-core Qt6::Qml)
file(GLOB RICE_QML CONFIGURE_DEPENDS src/quick/qml/*)
add_custom_target(ricequick-qml ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${RICE_QML} ${CMAKE_BINARY_DIR}/out/qml/rice
  COMMENT "Copying the Rice Quick Controls style")
add_dependencies(ricequick ricequick-qml)

# --- install: everything under CMAKE_INSTALL_PREFIX, nothing in the system's own Qt directories ---
include(GNUInstallDirs)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON) # the installed plugins and tool find rice-colors and rice-ini
set(RICE_ROOT ${CMAKE_INSTALL_LIBDIR}/rice-qt6)
install(TARGETS rice-theme LIBRARY DESTINATION ${RICE_ROOT}/plugins/platformthemes)
install(TARGETS rice-style LIBRARY DESTINATION ${RICE_ROOT}/plugins/styles)
install(TARGETS rice-qt6-env RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY data/designs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/rice-qt6/designs FILES_MATCHING PATTERN "*.ini")
install(FILES data/qt6.conf data/qt6-palette.ini DESTINATION ${CMAKE_INSTALL_DATADIR}/rice-qt6)
install(TARGETS ricequick LIBRARY DESTINATION ${RICE_ROOT}/qml/rice)
install(DIRECTORY ${CMAKE_BINARY_DIR}/out/qml/rice/ DESTINATION ${RICE_ROOT}/qml/rice
  FILES_MATCHING PATTERN "*.qml" PATTERN "qmldir")
