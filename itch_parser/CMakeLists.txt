cmake_minimum_required(VERSION 3.14)
project(itch_parser VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- library: itch_parser ----
add_library(itch_parser
    src/file.cpp
)
add_library(itch_parser::itch_parser ALIAS itch_parser)

target_include_directories(itch_parser
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(itch_parser PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(itch_parser PRIVATE /W4)
else()
    target_compile_options(itch_parser PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- executable: links against the library ----
add_executable(itch_parser_cli
    apps/main.cpp
)
target_link_libraries(itch_parser_cli PRIVATE itch_parser)
set_target_properties(itch_parser_cli PROPERTIES OUTPUT_NAME itch_parser)

if(MSVC)
    target_compile_options(itch_parser_cli PRIVATE /W4)
else()
    target_compile_options(itch_parser_cli PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- install (optional) ----
include(GNUInstallDirs)
install(TARGETS itch_parser itch_parser_cli
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
