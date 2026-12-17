# Cache the pinned Xiph release across isolated validation builds.
set(archive "${CMAKE_CURRENT_LIST_DIR}/../build/opus-1.5.2.tar.gz")
set(digest "65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1")
if(NOT EXISTS "${archive}")
    file(DOWNLOAD https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz
         "${archive}" EXPECTED_HASH SHA256=${digest} TLS_VERIFY ON)
endif()
file(SHA256 "${archive}" actual)
if(NOT actual STREQUAL digest)
    message(FATAL_ERROR "Invalid Opus source archive: ${archive}")
endif()
set(opus "${CMAKE_CURRENT_BINARY_DIR}/opus-1.5.2")
if(NOT EXISTS "${opus}/include/opus.h")
    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
endif()
include("${opus}/cmake/OpusFunctions.cmake")
get_opus_sources(SILK_SOURCES "${opus}/silk_sources.mk" silk)
get_opus_sources(CELT_SOURCES "${opus}/celt_sources.mk" celt)
set(sources ${silk} ${celt} src/opus.c src/opus_decoder.c src/extensions.c)
list(TRANSFORM sources PREPEND "${opus}/")
add_library(poem_opus STATIC ${sources})
target_compile_definitions(poem_opus PRIVATE OPUS_BUILD FIXED_POINT DISABLE_FLOAT_API
                           USE_ALLOCA HAVE_ALLOCA_H)
# GCC 14 cannot prove that the SILK order-10 and order-16 permutations fill every slot.
target_compile_options(poem_opus PRIVATE -O2 -Wno-error=maybe-uninitialized)
target_include_directories(poem_opus PUBLIC "${opus}/include" PRIVATE
    "${opus}" "${opus}/silk" "${opus}/silk/fixed" "${opus}/celt")
target_link_libraries(poem_opus PRIVATE idf::newlib)
target_link_libraries(${COMPONENT_LIB} PRIVATE poem_opus)
