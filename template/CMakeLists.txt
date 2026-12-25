cmake_minimum_required(VERSION 3.25)
project(MyGame LANGUAGES C CXX)

### Folder of the engine (the one with src/Engine). In the engine's repository it is the
### parent folder; in a copy of this template: cmake -DAK_ENGINE_DIR=<path to Project_AK> ...
set(AK_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." CACHE PATH "Folder of the engine (Project_AK)")
if(NOT TARGET AKEngine)   # already there when the engine itself builds the template
  add_subdirectory(${AK_ENGINE_DIR} engine)
endif()

add_executable(MyGame
  src/main.cpp
  src/MainScene.cpp
  src/MyGame.cpp
)
target_include_directories(MyGame PRIVATE src)

### Links the engine and copies assets/, shaders/ and config/ (if they exist) next to the executable.
ak_setup_game(MyGame)
### Maps made with Tiled: target_link_libraries(MyGame PRIVATE AKImporters)
