cmake_minimum_required(VERSION 3.21)
project(plainroot_godot VERSION 0.1.0 LANGUAGES CXX)

if(NOT TARGET godot::cpp)
    set(GODOT_CPP_DIR "" CACHE PATH "Pinned godot-cpp source checkout")
    set(GODOTCPP_DEFAULT_API_VERSION "4.8")
    set(GODOTCPP_BUILD_PROFILE "${CMAKE_CURRENT_SOURCE_DIR}/build-profile.json")
    add_subdirectory("${GODOT_CPP_DIR}" godot-cpp EXCLUDE_FROM_ALL)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(PLAINROOT_API REQUIRED plainroot-config plainroot-core plainroot-render
    plainroot-settings-client plainroot-ui>=0.48.0 plainroot-game-scores)

add_library(plainroot_godot SHARED
    src/extension.cpp src/preferences.cpp src/score_table.cpp src/theme.cpp src/pause_panel.cpp)
target_compile_features(plainroot_godot PRIVATE cxx_std_23)
foreach(include_dir IN LISTS PLAINROOT_API_INCLUDE_DIRS)
    if(IS_DIRECTORY "${include_dir}")
        target_include_directories(plainroot_godot SYSTEM PRIVATE "${include_dir}")
    endif()
endforeach()
target_compile_options(plainroot_godot PRIVATE ${PLAINROOT_API_CFLAGS_OTHER})
target_link_libraries(plainroot_godot PRIVATE godot::cpp ${PLAINROOT_API_LINK_LIBRARIES})
target_link_options(plainroot_godot PRIVATE ${PLAINROOT_API_LDFLAGS_OTHER}
    "LINKER:--disable-new-dtags")
set_target_properties(plainroot_godot PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    BUILD_RPATH_USE_ORIGIN ON
    INSTALL_RPATH "$ORIGIN"
)
install(TARGETS plainroot_godot LIBRARY DESTINATION bin)
install(FILES addon/plainroot.gdextension addon/pause_overlay.gd addon/plainroot_score_rows.gd DESTINATION .)
