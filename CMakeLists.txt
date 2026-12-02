cmake_minimum_required(VERSION 3.25)
  project(Project_AK LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

### Static MSVC runtime: makes the final .exe not depend on the
### VC++ Redistributable being installed on the user's machine.
### Must be set before FetchContent_MakeAvailable so SDL3/SDL3_mixer
### are built with the same runtime (mixing /MT and /MD breaks linking).
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
### | ------------------------------------------------- |
### SDL3 Include && Dowload
message("-- Dowloading SDL3 Library")
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL
  GIT_TAG release-3.4.4
)
### Confi for SDL3
set(SDL3IMAGE_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SDL3IMAGE_VENDORED ON CACHE BOOL "" FORCE)
set(SDL3IMAGE_PNG ON CACHE BOOL "" FORCE)
set(SDL3IMAGE_JPG ON CACHE BOOL "" FORCE)
### SDL3_Mixer 
FetchContent_Declare(
    SDL3_mixer
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
    GIT_TAG release-3.2.4
)
set(SDLMIXER_VENDORED ON CACHE BOOL "" FORCE)
### | ------------------------------------------------- |
### GLM (header-only)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
)
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
### | ------------------------------------------------- |
### nlohmann_json Include
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json
  GIT_TAG v3.12.0
)
### | ------------------------------------------------- |
### Dear ImGui (docking branch): debug UI only, see ENABLE_DEBUG_UI below.
### It has no CMakeLists, so it is built here as a static library.
option(ENABLE_DEBUG_UI "Debug UI (Dear ImGui, F1) in Debug and RelWithDebInfo builds" ON)
if(ENABLE_DEBUG_UI)
  FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui
    GIT_TAG v1.93.1-docking
  )
endif()
## | ------------------------------------------------- |
### Making libraries available for the project
message("-- Making libraries available:")
message("--   - « SDL3 »")
message("--   - « SDL3_Mixer »")
message("--   - « GLM »")
message("--   - « nlohmann_json »")
FetchContent_MakeAvailable(SDL3)
FetchContent_MakeAvailable(SDL3_Mixer)
FetchContent_MakeAvailable(glm)
FetchContent_MakeAvailable(json)
if(ENABLE_DEBUG_UI)
  message("--   - « Dear ImGui (docking) »")
  FetchContent_MakeAvailable(imgui)
  add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  )
  target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
  target_link_libraries(imgui PUBLIC SDL3::SDL3)
endif()
### | ------------------------------------------------- |
add_executable(Project_AK)

add_subdirectory(src)

option(ENABLE_SANITIZERS "Compile with ASan/UBSan (disable for Valgrind builds)" ON)
if(MSVC)
  if(ENABLE_SANITIZERS)
    target_compile_options(Project_AK PRIVATE
      $<$<CONFIG:Debug>:/fsanitize=address>
    )
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
  endif()
else()
  if(ENABLE_SANITIZERS)
    target_compile_options(Project_AK PRIVATE
      $<$<CONFIG:Debug>:-fsanitize=address,undefined>
      $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
      $<$<CONFIG:Debug>:-fno-sanitize-recover=all>
    )
    target_link_options(Project_AK PRIVATE
      $<$<CONFIG:Debug>:-fsanitize=address,undefined>
    )
  endif()
endif()
message("-- Libraries linked: ")
message("--   - « SDL3 »")
message("--   - « SDL3 Image »")
message("--   - « GLM »")
message("--   - « nlohmann_json »")
message("-- ")

target_link_libraries(Project_AK PRIVATE SDL3::SDL3 SDL3_mixer::SDL3_mixer glm::glm nlohmann_json::nlohmann_json)

### Debug UI: AK_DEBUG_UI is only defined in Debug / RelWithDebInfo, so in Release
### ENG::DebugUI compiles to empty functions and nothing of ImGui is used.
if(ENABLE_DEBUG_UI)
  target_link_libraries(Project_AK PRIVATE imgui)
  target_compile_definitions(Project_AK PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:AK_DEBUG_UI=1>)
endif()

### | ------------------------------------------------- |
## Copy foldets to Debug
add_custom_command(TARGET Project_AK POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:Project_AK>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:Project_AK>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/config
        $<TARGET_FILE_DIR:Project_AK>/config
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data
        $<TARGET_FILE_DIR:Project_AK>/data
)

### | ------------------------------------------------- |
