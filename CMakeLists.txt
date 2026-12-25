cmake_minimum_required(VERSION 3.25)
  project(Project_AK LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

### Engine as a shared library (.so / .dll) instead of a static one. OFF: the engine is
### linked into the game. ON needs every module to share one copy of the global state
### (done: Services, singletons and registries are defined in .cpp files) and one C++
### runtime (below). Windows also needs the AK_API export macro on the public classes,
### which does not exist yet (Diagnostico, roadmap point 14).
option(AK_ENGINE_SHARED "Build AKEngine as a shared library (Linux only for now)" OFF)
if(AK_ENGINE_SHARED AND WIN32)
  message(FATAL_ERROR "AK_ENGINE_SHARED needs the AK_API export macro on Windows (roadmap point 14).")
endif()
if(AK_ENGINE_SHARED)
  ### Static libraries linked into the shared engine (imgui) must be position independent.
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

### MSVC runtime. Must be set before FetchContent_MakeAvailable so SDL3/SDL3_mixer
### are built with the same runtime (mixing /MT and /MD breaks linking).
###  - Static engine: static runtime (/MT), so the final .exe does not depend on the
###    VC++ Redistributable being installed on the user's machine.
###  - Shared engine: shared runtime (/MD), so the game and AKEngine.dll use one heap:
###    an object the game creates (make_unique) is deleted by the engine's pool.
if(MSVC)
  if(AK_ENGINE_SHARED)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
  else()
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  endif()
endif()
### For ak_setup_target() in a game that adds the engine from its own project.
set(AK_MSVC_RUNTIME "${CMAKE_MSVC_RUNTIME_LIBRARY}" CACHE INTERNAL "MSVC runtime of the engine")

include(FetchContent)
### | ------------------------------------------------- |
### SDL3 Include && Dowload
message("-- Dowloading SDL3 Library")
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL
  GIT_TAG release-3.4.4
  SYSTEM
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
    SYSTEM
)
set(SDLMIXER_VENDORED ON CACHE BOOL "" FORCE)
### | ------------------------------------------------- |
### GLM (header-only)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    SYSTEM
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
  SYSTEM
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
  target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
  target_link_libraries(imgui PUBLIC SDL3::SDL3)
endif()
### | ------------------------------------------------- |
### Targets
###   AKEngine    static library (shared with AK_ENGINE_SHARED): src/Engine + glad (no game code).
###   AKImporters static library: src/Importers (Tiled -> MapData), uses AKEngine.
###   Project_AK  the sample game: example/, only with AK_BUILD_EXAMPLE.
###   AKTests     unit tests (tests/), only with AK_BUILD_TESTS.
###   MyGame      the starting point for a new game: template/, only with AK_BUILD_TEMPLATE.
### Sources are listed explicitly in each folder's CMakeLists.txt (no GLOB).
### A game that adds this folder with add_subdirectory() only gets the engine by default.
option(ENABLE_SANITIZERS "Compile with ASan/UBSan in Debug (disable for Valgrind builds)" ${PROJECT_IS_TOP_LEVEL})
option(AK_WARNINGS_AS_ERRORS "Treat compiler warnings as errors (the CI turns it on)" OFF)
option(AK_BUILD_EXAMPLE "Build the sample game (example/)" ${PROJECT_IS_TOP_LEVEL})
option(AK_BUILD_TESTS "Build the unit tests (AKTests, run with ctest)" ${PROJECT_IS_TOP_LEVEL})
option(AK_BUILD_TEMPLATE "Build the game template (template/), to check that it works" OFF)

### ak_setup_target() and ak_setup_game().
include(cmake/AKTargets.cmake)

if(MSVC AND ENABLE_SANITIZERS)
  string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
endif()

if(AK_ENGINE_SHARED)
  add_library(AKEngine SHARED)
else()
  add_library(AKEngine STATIC)
endif()
### Third-party code built into the engine: no warnings.
target_sources(AKEngine PRIVATE external/glad/src/glad.c external/stb/StbImpl.cpp)
set_source_files_properties(external/stb/StbImpl.cpp PROPERTIES
  COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/w,-w>")
add_library(AKImporters STATIC)

add_subdirectory(src)

target_include_directories(AKEngine PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_include_directories(AKEngine SYSTEM PUBLIC
  ${PROJECT_SOURCE_DIR}/external              # "stb/stb_image.h", "rapidcsv/rapidcsv.h"
  ${PROJECT_SOURCE_DIR}/external/glad/include)
target_compile_features(AKEngine PUBLIC cxx_std_20)
target_link_libraries(AKEngine PUBLIC SDL3::SDL3 SDL3_mixer::SDL3_mixer glm::glm nlohmann_json::nlohmann_json)
### Log: AK_ENABLE_LOG is not defined in Release, where the LOG_* macros do nothing (Log.hpp).
target_compile_definitions(AKEngine PUBLIC $<$<CONFIG:Debug,RelWithDebInfo>:AK_ENABLE_LOG=1>)
### Debug UI: AK_DEBUG_UI is only defined in Debug / RelWithDebInfo, so in Release
### ENG::DebugUI compiles to empty functions and nothing of ImGui is used.
if(ENABLE_DEBUG_UI)
  target_link_libraries(AKEngine PUBLIC imgui)
  target_compile_definitions(AKEngine PUBLIC $<$<CONFIG:Debug,RelWithDebInfo>:AK_DEBUG_UI=1>)
endif()
target_link_libraries(AKImporters PUBLIC AKEngine)

foreach(t AKEngine AKImporters)
  ak_setup_target(${t})
endforeach()

message("-- Libraries linked: SDL3, SDL3_mixer, GLM, nlohmann_json")

### | ------------------------------------------------- |
### Games
if(AK_BUILD_EXAMPLE)
  add_subdirectory(example)
endif()
if(AK_BUILD_TEMPLATE)
  add_subdirectory(template)
endif()

### | ------------------------------------------------- |
### Unit tests
if(AK_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

### | ------------------------------------------------- |
### Source check: every .cpp under src/, example/ and tests/ must be listed by a target.
set(_ak_listed "")
foreach(t AKEngine AKImporters Project_AK AKTests)
  if(TARGET ${t})
    get_target_property(_srcs ${t} SOURCES)
    get_target_property(_dir ${t} SOURCE_DIR)
    foreach(f IN LISTS _srcs)
      cmake_path(ABSOLUTE_PATH f BASE_DIRECTORY ${_dir} NORMALIZE OUTPUT_VARIABLE f)
      list(APPEND _ak_listed ${f})
    endforeach()
  endif()
endforeach()
file(GLOB_RECURSE _ak_all CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
foreach(t EXAMPLE TESTS)
  if(AK_BUILD_${t})
    string(TOLOWER ${t} _dir)
    file(GLOB_RECURSE _more CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/${_dir}/*.cpp)
    list(APPEND _ak_all ${_more})
  endif()
endforeach()
foreach(f IN LISTS _ak_all)
  if(NOT f IN_LIST _ak_listed)
    message(WARNING "${f} is not in any target: add it to the CMakeLists.txt of its folder.")
  endif()
endforeach()
