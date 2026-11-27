find_package(Qt6 REQUIRED COMPONENTS Test)

foreach(t ini rules theme exportenv design)
  add_executable(test-${t} test-${t}.cpp)
  target_link_libraries(test-${t} PRIVATE rice-core Qt6::Test)
  add_test(NAME test-${t} COMMAND test-${t})
  set_tests_properties(test-${t} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

add_executable(test-render test-render.cpp)
target_link_libraries(test-render PRIVATE rice-style-core Qt6::Test)
add_test(NAME test-render COMMAND test-render)
set_tests_properties(test-render PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Real widgets under a pointer: hover has to reach every painter.
add_executable(test-hover test-hover.cpp)
target_link_libraries(test-hover PRIVATE rice-style-core Qt6::Test)
add_test(NAME test-hover COMMAND test-hover)
set_tests_properties(test-hover PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The platform theme plugin as an application loads it: the application font follows the theme.
find_package(Qt6 REQUIRED COMPONENTS Gui)
add_executable(test-themefont test-themefont.cpp)
target_link_libraries(test-themefont PRIVATE Qt6::Gui)
add_dependencies(test-themefont rice-theme)
foreach(c "default;10;empty.conf" "design;14;themefont.conf")
  list(GET c 0 name)
  list(GET c 1 pt)
  list(GET c 2 conf)
  add_test(NAME test-themefont-${name} COMMAND test-themefont)
  set_tests_properties(test-themefont-${name} PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=rice;QT_PLUGIN_PATH=${CMAKE_BINARY_DIR}/out;EXPECT_PT=${pt};RICE_QT6_CONFIG=${CMAKE_CURRENT_SOURCE_DIR}/data/${conf};XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/no-config")
endforeach()

# The Quick Controls style, rendered with the software scene graph, under the platform theme as an
# application has it (it decides whether Quick controls react to the pointer at all).
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)
add_executable(test-quick test-quick.cpp)
target_link_libraries(test-quick PRIVATE rice-core Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_dependencies(test-quick ricequick rice-theme)
foreach(c "default;empty.conf" "configured;quick.conf" "radio;quick-radio.conf" "radiosquare;quick-radio-square.conf" "switchsquare;quick-switch-square.conf")
  list(GET c 0 name)
  list(GET c 1 conf)
  add_test(NAME test-quick-${name} COMMAND test-quick)
  set_tests_properties(test-quick-${name} PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORMTHEME=rice;QT_PLUGIN_PATH=${CMAKE_BINARY_DIR}/out;RICE_QUICK_CASE=${name};RICE_QUICK_QML=${CMAKE_BINARY_DIR}/out/qml;RICE_QT6_CONFIG=${CMAKE_CURRENT_SOURCE_DIR}/data/${conf};XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/no-config")
endforeach()

