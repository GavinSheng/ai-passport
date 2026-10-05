idf_component_register(
    SRCS "main.c"
         "tangshi_data.c"
    INCLUDE_DIRS "."
    REQUIRES bsp
)

target_sources(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/tangshi_font_16.c"
)
