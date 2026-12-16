idf_component_register(
    SRCS
        "main.c"
        "my_sleep.cpp"
        "salt_485.cpp"
        "salt_tab_main.cpp"
        "salt_term.cpp"
        "salt_kbd.cpp"
        "salt_key_engine.cpp"
        "../components/waveshare_rgb_lcd_port.c"
        "fonts/source_code_pro_14.c"
    INCLUDE_DIRS
        "."
        "../components"
        "../vendor/ghostty/include")

idf_build_get_property(build_components BUILD_COMPONENTS)
if("lvgl" IN_LIST build_components)
    idf_component_get_property(lvgl_lib lvgl COMPONENT_LIB)
elseif("lvgl__lvgl" IN_LIST build_components)
    idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
endif()

if(lvgl_lib)
    target_compile_options(${lvgl_lib} PRIVATE -Wno-format)
endif()

# idf_component_register()
add_prebuilt_library(ghostty_vt_lib "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/ghostty/lib/libghostty-vt.a")
target_include_directories(ghostty_vt_lib INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/ghostty/include") # TODO: dup
target_link_libraries(${COMPONENT_LIB} INTERFACE ghostty_vt_lib)
