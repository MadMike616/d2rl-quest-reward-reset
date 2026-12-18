cmake_minimum_required(VERSION 3.29)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" RELEASE_VERSION LIMIT_COUNT 1)
project(QuestRewardReset VERSION ${RELEASE_VERSION} LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(D2RPLUGIN_SDK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/PluginSDK" CACHE PATH "Redistributed official PluginSDK 0.5.0 / ABI 5")

add_library(quest-reward-reset SHARED src/plugin.cpp src/installer.cpp src/misc_table.cpp src/plugin.rc)
set_property(SOURCE src/plugin.rc APPEND PROPERTY OBJECT_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/assets/install/misc_reset_token_rows.txt;${CMAKE_CURRENT_SOURCE_DIR}/src/assets/install/item-names_reset_token_strings.json;${CMAKE_CURRENT_SOURCE_DIR}/config/quest-reward-reset.toml")
target_include_directories(quest-reward-reset PRIVATE "${D2RPLUGIN_SDK_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(quest-reward-reset PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(quest-reward-reset PRIVATE
	"$<$<COMPILE_LANGUAGE:CXX>:/W4>"
	"$<$<COMPILE_LANGUAGE:CXX>:/permissive->"
	"$<$<COMPILE_LANGUAGE:CXX>:/EHsc>"
	"$<$<COMPILE_LANGUAGE:CXX>:/utf-8>"
)
target_link_options(quest-reward-reset PRIVATE /INCREMENTAL:NO /Brepro /MACHINE:X64)
target_link_libraries(quest-reward-reset PRIVATE user32)
set_target_properties(quest-reward-reset PROPERTIES PREFIX "" OUTPUT_NAME "d2rl-quest-reward-reset")

option(QUEST_REWARD_RESET_TESTS "Build installer regression tests" OFF)
if(QUEST_REWARD_RESET_TESTS)
    enable_testing()
    add_executable(installation_state_tests tests/installation_state_tests.cpp)
    add_test(NAME installation_state COMMAND installation_state_tests)
    add_executable(misc_table_tests tests/misc_table_tests.cpp src/misc_table.cpp)
    add_test(NAME misc_table COMMAND misc_table_tests "${CMAKE_CURRENT_SOURCE_DIR}/src/assets/install/misc_reset_token_rows.txt")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/verify_sdk.py" "${CMAKE_CURRENT_SOURCE_DIR}/third_party/PluginSDK" COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
string(REPLACE "." "," PLUGIN_VERSION_RESOURCE "${PROJECT_VERSION},0")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(cmake/release_version.h.in generated/release_version.h @ONLY)
target_include_directories(quest-reward-reset PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(release_docs README.md BUILD.md CHANGELOG.md LICENSE HOOK_INVENTORY.md SDK-0.5.0-LICENSE THIRD_PARTY_NOTICES.md COMPATIBILITY.md)
install(TARGETS quest-reward-reset RUNTIME DESTINATION d2rloader/plugins COMPONENT Runtime)
install(FILES ${release_docs} DESTINATION d2rloader/plugins/madmike-quest-reward-reset COMPONENT Runtime)
set(source_root "quest-reward-reset-${PROJECT_VERSION}-source")
install(FILES ${release_docs} VERSION CMakeLists.txt CMakePresets.json .gitattributes .gitignore DESTINATION "${source_root}" COMPONENT Source)
install(DIRECTORY src config tests cmake third_party DESTINATION "${source_root}" COMPONENT Source PATTERN "__pycache__" EXCLUDE)
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME quest-reward-reset)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VENDOR MadMike)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_ALL Runtime Source)
set(CPACK_ARCHIVE_RUNTIME_FILE_NAME "quest-reward-reset-${PROJECT_VERSION}-windows-x64")
set(CPACK_ARCHIVE_SOURCE_FILE_NAME "quest-reward-reset-${PROJECT_VERSION}-source")
include(CPack)
