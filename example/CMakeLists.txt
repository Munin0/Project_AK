### Sample game: Project_AK. Not needed to use the engine (AK_BUILD_EXAMPLE=OFF).
### Sources are listed explicitly in each folder's CMakeLists.txt (no GLOB).
add_executable(Project_AK)
target_include_directories(Project_AK PRIVATE src)
add_subdirectory(src/Game)
add_subdirectory(src/Main)

target_link_libraries(Project_AK PRIVATE AKImporters)
ak_setup_game(Project_AK)

### build/<Config>/Project_AK, not build/example/<Config>/.
set_target_properties(Project_AK PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
