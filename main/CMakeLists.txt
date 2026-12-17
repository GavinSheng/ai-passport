idf_component_register(
    SRCS "main.c"
         "tangshi_data.c"
    INCLUDE_DIRS "."
    REQUIRES bsp
)

target_sources(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/tangshi_font_16.c"
)

set(voice_pack "${CMAKE_CURRENT_LIST_DIR}/../assets/music/poems.bin")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${voice_pack}")
if(EXISTS "${voice_pack}")
    include(opus.cmake)
    target_add_binary_data(${COMPONENT_LIB} "${voice_pack}" BINARY)
    target_sources(${COMPONENT_LIB} PRIVATE narration.c narration_state.c)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE POEM_AUDIO=1)
else()
    message(WARNING "Reading-only build. Run tools/pack_poems.py and reconfigure for narration.")
endif()

if("$ENV{TANGSHI_UI}" STREQUAL "en")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TANGSHI_EN=1)
endif()
