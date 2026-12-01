include(FetchContent)

# Use upstream's core target and its full dependency configuration. The only
# upstream CMake adaptation is making root paths relative to its own project.
FetchContent_Declare(keepassxc
    URL https://codeload.github.com/keepassxreboot/keepassxc/tar.gz/1c2f23ef5914c0f442a00533def1689857afb5a7
    URL_HASH SHA256=33a2408d638bcf0c70ad02a64e5f2e6e4d093acd2767771cd521d983830b212e
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    PATCH_COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_LIST_DIR}/KeePassXCSubproject.cmake"
)
FetchContent_GetProperties(keepassxc)
if(NOT keepassxc_POPULATED)
    FetchContent_Populate(keepassxc)
endif()

if(WIN32 AND VCPKG_TARGET_TRIPLET MATCHES "^x64-(windows-static-md|nexvary-release)$")
    # The pinned Windows ports provide distinct MSVC runtimes by configuration.
    # KeePassXC's generic library search otherwise finds debug Botan first.
    set(port_root "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
    set(BOTAN_LIBRARY "${port_root}/lib/botan-3.lib")
    set(BOTAN_LIBRARY_DEBUG "${port_root}/debug/lib/botan-3.lib")
    if(VCPKG_TARGET_TRIPLET STREQUAL "x64-nexvary-release")
        if(NOT CMAKE_CONFIGURATION_TYPES STREQUAL "Release")
            message(FATAL_ERROR "The x64-nexvary-release dependency triplet requires a Release-only build")
        endif()
        # Upstream find modules ask for both library variants on Windows.
        set(BOTAN_LIBRARY_DEBUG "${BOTAN_LIBRARY}")
        set(QRENCODE_LIBRARY_DEBUG "${port_root}/lib/qrencode.lib")
    endif()
    find_package(minizip CONFIG REQUIRED)
    set(MINIZIP_LIBRARIES MINIZIP::minizipstatic)
endif()

set(KPXC_MINIMAL ON)
set(KPXC_FEATURE_NETWORK OFF)
set(KPXC_FEATURE_UPDATES OFF)
set(KPXC_FEATURE_DOCS OFF)
set(WITH_TESTS OFF)
set(GIT_HEAD_OVERRIDE 1c2f23e)
add_subdirectory("${keepassxc_SOURCE_DIR}" "${keepassxc_BINARY_DIR}" EXCLUDE_FROM_ALL)
