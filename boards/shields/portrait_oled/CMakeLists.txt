if(CONFIG_ZMK_DISPLAY AND CONFIG_SHIELD_PORTRAIT_OLED)
  set(art ${ZEPHYR_NICE_OLED_MODULE_DIR}/boards/shields/nice_oled)
  zephyr_library()
  zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
  zephyr_library_sources(
    status.c
    screen.c
    ${art}/assets/crystal.c
    ${art}/assets/bolt_big.c
    ${art}/src/fonts/pixel_operator_mono_12.c
    ${art}/src/fonts/pixel_operator_mono_16.c
  )
endif()
