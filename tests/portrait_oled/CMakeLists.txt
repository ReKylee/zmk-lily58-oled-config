cmake_minimum_required(VERSION 3.20)
project(portrait_oled_tests C)
enable_testing()

# Use the same LVGL checkout and assets as the firmware, with a memory display.
set(LV_CONF_SKIP ON)
set(LV_CONF_BUILD_DISABLE_DEMOS ON)
set(LV_CONF_BUILD_DISABLE_EXAMPLES ON)
set(LV_CONF_BUILD_DISABLE_THORVG_INTERNAL ON)
add_subdirectory("${WEST_TOPDIR}/modules/lib/gui/lvgl" lvgl)
target_compile_definitions(lvgl PUBLIC LV_COLOR_DEPTH=1 LV_USE_THEME_DEFAULT=0
  LV_USE_THEME_SIMPLE=0 LV_USE_THEME_MONO=0 LV_DRAW_BUF_ALIGN=4 LV_DRAW_BUF_STRIDE_ALIGN=1)

set(shield ../../boards/shields/portrait_oled)
set(art "${WEST_TOPDIR}/zmk-nice-oled/boards/shields/nice_oled")
foreach(side IN ITEMS left right)
  add_executable(${side} check.c ${shield}/screen.c
    ${art}/assets/crystal.c ${art}/assets/bolt_big.c
    ${art}/src/fonts/pixel_operator_mono_12.c ${art}/src/fonts/pixel_operator_mono_16.c)
  target_include_directories(${side} PRIVATE ${shield})
  target_link_libraries(${side} PRIVATE lvgl)
  add_test(NAME ${side} COMMAND ${side})
  set_tests_properties(${side} PROPERTIES TIMEOUT 10)
endforeach()
target_compile_definitions(left PRIVATE CONFIG_ZMK_WPM_PERIPHERAL=1)
