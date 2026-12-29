# Unit tests (doctest). Build: cmake --build build --config Debug --target AKTests
# Run:   ctest --test-dir build -C Debug --output-on-failure   (or ./build/Debug/AKTests)
# Tests only use engine code that needs no window or GL context.
# doctest is a single header; its own CMakeLists is skipped (SOURCE_SUBDIR points to a
# folder without one: its cmake_minimum_required is too old for CMake 4).
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest
  GIT_TAG v2.4.12
  SOURCE_SUBDIR no_cmake
)
FetchContent_MakeAvailable(doctest)
add_library(ak_doctest INTERFACE)
target_include_directories(ak_doctest SYSTEM INTERFACE ${doctest_SOURCE_DIR})

# Explicit source list (no GLOB).
add_executable(AKTests
  Main.cpp
  TestActions.cpp
  TestBezier.cpp
  TestCamera.cpp
  TestCollision.cpp
  TestCollisionGrid.cpp
  TestCrashReport.cpp
  TestCSV.cpp
  TestEvents.cpp
  TestInterpolation.cpp
  TestLayers.cpp
  TestLight.cpp
  TestLineWrap.cpp
  TestLog.cpp
  TestMesh.cpp
  TestObjectPool.cpp
  TestPath.cpp
  TestPhysics.cpp
  TestSave.cpp
  TestSerializers.cpp
  TestTable.cpp
  TestTooltip.cpp
  TestTextReveal.cpp
  TestTiledLoader.cpp
  TestTileMap.cpp
  TestUtf8.cpp
)
target_link_libraries(AKTests PRIVATE AKImporters AKEngine ak_doctest)
ak_setup_target(AKTests)
# doctest includes <ciso646> under Clang, which libstdc++ 15+ flags with #warning.
target_compile_options(AKTests PRIVATE $<$<CXX_COMPILER_ID:Clang>:-Wno-\#warnings>)

if(WIN32)   # SDL3.dll next to the test executable
  add_custom_command(TARGET AKTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:AKTests> $<TARGET_FILE_DIR:AKTests>
    COMMAND_EXPAND_LISTS)
endif()

add_test(NAME AKTests COMMAND AKTests)
