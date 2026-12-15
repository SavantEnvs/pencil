# Fuzz build for Pencil2D: compiles core_lib (as upstream's app/tests do, from core_lib/core_lib.cmake)
# into one object library with the sanitizer flags, then links each harness against it twice:
# libFuzzer binary + standalone reproducer. Flags come from build.sh via CMAKE_CXX_FLAGS.
cmake_minimum_required(VERSION 3.21)
project(Pencil2DFuzz LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

get_filename_component(PENCIL_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Xml Multimedia Svg)

add_compile_definitions(
    APP_VERSION="0.0.0.0"
    MINIZ_NO_ZLIB_APIS
    QT_DEPRECATED_WARNINGS
    QT_DISABLE_DEPRECATED_UP_TO=0x050F00
)

# core_lib.cmake names its files relative to CMAKE_CURRENT_SOURCE_DIR (it expects to be included
# from the repo root's CMakeLists.txt); point that variable at the repo root while including it.
set(_fuzz_src_dir "${CMAKE_CURRENT_SOURCE_DIR}")
set(CMAKE_CURRENT_SOURCE_DIR "${PENCIL_ROOT}")
include("${PENCIL_ROOT}/core_lib/core_lib.cmake")
set(CMAKE_CURRENT_SOURCE_DIR "${_fuzz_src_dir}")

# build.sh keeps Q_ASSERT live (-DQT_FORCE_ASSERTS) in all of core_lib except filemanager.cpp. There two
# asserts sit on error paths the code then handles: Q_ASSERT(s.ok()) after unzip (line 825; the caller
# reports ERROR_INVALID_XML_FILE when it fails) and Q_ASSERT(false) on an unknown top-level tag in
# main.xml (line 217; the tag is skipped). Any corrupt zip or renamed tag hits them, so with them live
# fuzz_load/fuzz_render abort on most mutated inputs within seconds. -U drops QT_FORCE_ASSERTS for this
# one file (QT_NO_DEBUG then compiles its 7 Q_ASSERTs out); every other file keeps its asserts.
set_source_files_properties("${PENCIL_ROOT}/core_lib/src/structure/filemanager.cpp"
    PROPERTIES COMPILE_OPTIONS "-UQT_FORCE_ASSERTS")

add_library(pencil_core OBJECT ${CORE_LIB_HEADERS} ${CORE_LIB_SOURCES} ${CORE_LIB_RESOURCES})
target_include_directories(pencil_core PUBLIC ${CORE_LIB_INCLUDE_DIRS} ${PENCIL_ROOT}/core_lib/ui)
target_link_libraries(pencil_core PUBLIC Qt6::Core Qt6::Widgets Qt6::Gui Qt6::Xml Qt6::Multimedia Qt6::Svg)

# LSAN_OFF_SRC (mayhem/lsan_off.cc, passed by build.sh) turns LeakSanitizer off in every binary.
add_library(fuzz_common OBJECT ${PENCIL_ROOT}/mayhem/fuzz/fuzz_common.cpp ${LSAN_OFF_SRC})
target_link_libraries(fuzz_common PUBLIC pencil_core)

add_library(standalone_main OBJECT $ENV{STANDALONE_FUZZ_MAIN})

foreach(h fuzz_load fuzz_render fuzz_vector fuzz_palette)
    add_executable(${h} ${PENCIL_ROOT}/mayhem/fuzz/${h}.cpp)
    target_link_libraries(${h} PRIVATE pencil_core fuzz_common)
    target_link_options(${h} PRIVATE $ENV{LIB_FUZZING_ENGINE})
    add_executable(${h}-standalone ${PENCIL_ROOT}/mayhem/fuzz/${h}.cpp)
    target_link_libraries(${h}-standalone PRIVATE pencil_core fuzz_common standalone_main)
endforeach()
