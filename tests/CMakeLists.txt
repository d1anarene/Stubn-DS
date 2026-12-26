# Native unit tests (host only). Each test_*.cpp is its own executable and
# CTest test; tests/support/test.hpp is a tiny dependency-free test harness.
file(GLOB_RECURSE STUBN_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*/test_*.cpp")

foreach(source IN LISTS STUBN_TEST_SOURCES)
    get_filename_component(name "${source}" NAME_WE)
    get_filename_component(dir "${source}" DIRECTORY)
    get_filename_component(group "${dir}" NAME)
    set(target "${group}_${name}")
    add_executable(${target} "${source}")
    target_include_directories(${target} PRIVATE support)
    # Each app's tests link only that app (both have e.g. an app.hpp).
    if(group STREQUAL "raafn")
        set(app_core raafn_core)
    elseif(group STREQUAL "code")
        set(app_core code_core)
    elseif(group STREQUAL "home")
        set(app_core home_core)
    elseif(group STREQUAL "studio")
        set(app_core studio_core)
    else()
        set(app_core kortnen_core)
    endif()
    if(group STREQUAL "studio")
        # The simulated sound hardware, shared with studio-preview.
        target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/apps/studio/src/host")
    endif()
    # The app core brings the packages (ui, gfx, audio, ...) with it.
    target_link_libraries(${target} PRIVATE ${app_core})
    # Lets tests read files from the repository, e.g. code examples in docs.
    target_compile_definitions(${target} PRIVATE STUBN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME "${group}.${name}" COMMAND ${target})
endforeach()
