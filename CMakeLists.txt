cmake_minimum_required(VERSION 3.16)
project(xmdv VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0)
include(GNUInstallDirs)

# MD4C, pinned to the same commit and hash as WinMDV.
include(FetchContent)
FetchContent_Declare(md4c
    URL https://codeload.github.com/mity/md4c/tar.gz/7fc1815a5eeba2af7d6120a76202bf59f3b6e6e4
    URL_HASH SHA256=924d9a5443b7fa44a341feb027ae7bfd5db7696278920b17474799dce06ed959
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR unused
)
FetchContent_MakeAvailable(md4c)
add_library(xmdv_parser STATIC
    "${md4c_SOURCE_DIR}/src/md4c.c"
    "${md4c_SOURCE_DIR}/src/entity.c"
)
target_include_directories(xmdv_parser PUBLIC "${md4c_SOURCE_DIR}/src")
set_target_properties(xmdv_parser PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(XMDV_WARNINGS $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)

add_library(xmdv_core STATIC src/core/MdDocument.cpp src/core/Highlight.cpp src/core/Emoji.cpp)
target_include_directories(xmdv_core PUBLIC src)
target_link_libraries(xmdv_core PUBLIC xmdv_parser PkgConfig::GLIB)
target_compile_options(xmdv_core PRIVATE ${XMDV_WARNINGS})

add_executable(xmdv
    src/main.cpp
    src/XmdvApp.cpp
    src/HelpWindow.cpp
)
target_include_directories(xmdv PRIVATE src)
target_link_libraries(xmdv PRIVATE xmdv_core PkgConfig::GTKMM)
target_compile_definitions(xmdv PRIVATE
    XMDV_INSTALL_ASSET_DIR="${CMAKE_INSTALL_FULL_DATADIR}/xmdv/assets"
    XMDV_VERSION="${PROJECT_VERSION}"
)
target_compile_options(xmdv PRIVATE ${XMDV_WARNINGS})

install(TARGETS xmdv RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY assets/ DESTINATION ${CMAKE_INSTALL_DATADIR}/xmdv/assets)
install(
    FILES data/org.tianwang.xmdv.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(
    DIRECTORY assets/icons/hicolor/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor
)
install(
    FILES LICENSE THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

# Lets the program find its icon when run straight from the build tree.
add_custom_command(TARGET xmdv POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:xmdv>/assets"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(xmdv_document_tests tests/DocumentTests.cpp)
    target_link_libraries(xmdv_document_tests PRIVATE xmdv_core)
    target_compile_options(xmdv_document_tests PRIVATE ${XMDV_WARNINGS})
    add_test(NAME markdown_rendering COMMAND xmdv_document_tests)
endif()
