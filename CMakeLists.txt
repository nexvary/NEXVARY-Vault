cmake_minimum_required(VERSION 3.24)
project(NEXVARYVault VERSION 1.0.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "This development build targets Windows x64 with MSVC.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(/W4 /WX /utf-8)

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

add_library(password_generator STATIC src/password_generator.cpp)
target_include_directories(password_generator PUBLIC src)
target_link_libraries(password_generator PRIVATE bcrypt)

qt_add_executable(NEXVARYVault WIN32 src/main.cpp)
target_link_libraries(NEXVARYVault PRIVATE Qt6::Widgets password_generator)

include(CTest)
if(BUILD_TESTING)
    add_executable(password_generator_test tests/password_generator_test.cpp)
    target_link_libraries(password_generator_test PRIVATE password_generator)
    add_test(NAME password_generator COMMAND password_generator_test)
    add_test(NAME application_startup COMMAND NEXVARYVault --smoke-test)
    set_tests_properties(application_startup PROPERTIES TIMEOUT 20)
endif()

install(TARGETS NEXVARYVault RUNTIME DESTINATION .)
install(FILES docs/DEVELOPMENT-BUILD.md DESTINATION .)
qt_generate_deploy_app_script(TARGET NEXVARYVault OUTPUT_SCRIPT deploy_script)
install(SCRIPT "${deploy_script}")

set(CPACK_PACKAGE_NAME "NEXVARY Vault Development")
set(CPACK_PACKAGE_VENDOR "NEXVARY")
set(CPACK_PACKAGE_FILE_NAME "NEXVARY-Vault-${PROJECT_VERSION}-development-windows-x64")
set(CPACK_NSIS_DISPLAY_NAME "NEXVARY Vault Development")
set(CPACK_PACKAGE_EXECUTABLES "NEXVARYVault;NEXVARY Vault Development")
set(CPACK_NSIS_MUI_FINISHPAGE_RUN "NEXVARYVault.exe")
set(CPACK_GENERATOR "NSIS;ZIP")
include(CPack)
