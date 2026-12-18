cmake_minimum_required(VERSION 3.24)
project(NEXVARYVault VERSION 1.0.0 LANGUAGES C CXX)
set(NEXVARY_RC_VERSION "${PROJECT_VERSION}-rc.2")

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "This development build targets Windows x64 with MSVC.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()
include(cmake/KeePassXC.cmake)
add_compile_options(/W4 /WX /utf-8)

add_library(password_generator STATIC src/password_generator.cpp)
target_include_directories(password_generator PUBLIC src)
target_link_libraries(password_generator PRIVATE bcrypt)

add_library(windows_session STATIC src/windows_session.cpp)
target_include_directories(windows_session PUBLIC src)
target_link_libraries(windows_session PUBLIC Qt6::Widgets PRIVATE wtsapi32)

qt_add_executable(NEXVARYVault WIN32 src/main.cpp)
target_link_libraries(NEXVARYVault PRIVATE password_generator windows_session)
target_compile_definitions(NEXVARYVault PRIVATE NEXVARY_RC_VERSION="${NEXVARY_RC_VERSION}")

add_library(vault_session STATIC src/vault_session.cpp)
target_include_directories(vault_session PUBLIC src)

add_library(vault_page STATIC src/vault_page.cpp)
target_link_libraries(vault_page PUBLIC vault_session Qt6::Widgets)

add_library(kdbx_storage STATIC src/kdbx_storage.cpp)
target_include_directories(kdbx_storage SYSTEM PRIVATE "${keepassxc_SOURCE_DIR}/src" "${keepassxc_BINARY_DIR}/src" "${BOTAN_INCLUDE_DIR}")
target_link_libraries(kdbx_storage PUBLIC vault_session PRIVATE keepassxc_core Qt6::Core bcrypt crypt32 ws2_32)
target_link_libraries(NEXVARYVault PRIVATE kdbx_storage vault_page)

include(CTest)
if(BUILD_TESTING)
    add_executable(kdbx_storage_test tests/kdbx_storage_test.cpp)
    target_include_directories(kdbx_storage_test SYSTEM PRIVATE "${keepassxc_SOURCE_DIR}/src" "${keepassxc_BINARY_DIR}/src" "${BOTAN_INCLUDE_DIR}")
    target_link_libraries(kdbx_storage_test PRIVATE kdbx_storage keepassxc_core Qt6::Core)
    add_dependencies(kdbx_storage_test keepassxc-cli)
    add_test(NAME kdbx_storage COMMAND kdbx_storage_test "$<TARGET_FILE:keepassxc-cli>")
    set_tests_properties(kdbx_storage PROPERTIES TIMEOUT 90)

    add_executable(vault_windows_test tests/vault_windows_test.cpp)
    target_link_libraries(vault_windows_test PRIVATE kdbx_storage vault_page windows_session)
    add_test(NAME vault_windows COMMAND vault_windows_test)
    set_tests_properties(vault_windows PROPERTIES TIMEOUT 225 RESOURCE_LOCK windows_clipboard)

    add_executable(vault_session_test tests/vault_session_test.cpp)
    target_link_libraries(vault_session_test PRIVATE vault_session)
    add_test(NAME vault_session COMMAND vault_session_test)
    add_executable(vault_page_test tests/vault_page_test.cpp)
    target_link_libraries(vault_page_test PRIVATE vault_page)
    add_test(NAME vault_page COMMAND vault_page_test)
    set_tests_properties(vault_page PROPERTIES TIMEOUT 20)

    add_executable(password_generator_test tests/password_generator_test.cpp)
    target_link_libraries(password_generator_test PRIVATE password_generator)
    add_test(NAME password_generator COMMAND password_generator_test)
    add_test(NAME application_startup COMMAND NEXVARYVault --smoke-test)
    set_tests_properties(application_startup PROPERTIES TIMEOUT 20)
    add_test(NAME generator_display_expiry COMMAND NEXVARYVault --test-display-expiry)
    set_tests_properties(generator_display_expiry PROPERTIES TIMEOUT 80)
    add_executable(windows_session_test tests/windows_session_test.cpp)
    target_link_libraries(windows_session_test PRIVATE password_generator windows_session)
    add_test(NAME windows_session COMMAND windows_session_test)
    set_tests_properties(windows_session PROPERTIES TIMEOUT 210 RESOURCE_LOCK windows_clipboard)
endif()

install(TARGETS NEXVARYVault RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES docs/DEVELOPMENT-BUILD.md LICENSE THIRD-PARTY-NOTICES.md DESTINATION .)
if(EXISTS "${CMAKE_BINARY_DIR}/SOURCE-REVISION.txt")
    install(FILES "${CMAKE_BINARY_DIR}/SOURCE-REVISION.txt" DESTINATION .)
endif()
file(GLOB keepassxc_notices "${keepassxc_SOURCE_DIR}/LICENSE.*")
install(FILES ${keepassxc_notices} "${keepassxc_SOURCE_DIR}/COPYING" DESTINATION licenses/KeePassXC)
foreach(port botan libqrencode minizip zlib)
    install(FILES "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/${port}/copyright"
        DESTINATION "licenses/${port}")
endforeach()
include(InstallRequiredSystemLibraries)
qt_generate_deploy_app_script(
    TARGET NEXVARYVault
    OUTPUT_SCRIPT deploy_script
    NO_COMPILER_RUNTIME
    DEPLOY_TOOL_OPTIONS
        --no-system-d3d-compiler --no-system-dxc-compiler --no-opengl-sw
        --skip-plugin-types generic,tls,networkinformation
)
install(SCRIPT "${deploy_script}")
if(EXISTS "${CMAKE_BINARY_DIR}/qt-licenses")
    install(DIRECTORY "${CMAKE_BINARY_DIR}/qt-licenses/" DESTINATION licenses)
endif()

set(CPACK_PACKAGE_NAME "NEXVARY Vault Release Candidate")
set(CPACK_PACKAGE_VENDOR "Nexvary Inc.")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_FILE_NAME "NEXVARY-Vault-${NEXVARY_RC_VERSION}-windows-x64")
set(CPACK_NSIS_DISPLAY_NAME "NEXVARY Vault Release Candidate")
set(CPACK_PACKAGE_EXECUTABLES "NEXVARYVault;NEXVARY Vault Release Candidate")
set(CPACK_GENERATOR "NSIS;ZIP")
include(CPack)
