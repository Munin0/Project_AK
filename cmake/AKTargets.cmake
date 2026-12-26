### Functions for the targets of the engine and of the games that use it.

### Warnings, sanitizers and runtime for a target of this project (not for third-party code).
function(ak_setup_target target)
  if(MSVC)
    ### Same runtime as the engine, also for a game outside this folder (see the root CMakeLists.txt).
    set_target_properties(${target} PROPERTIES MSVC_RUNTIME_LIBRARY "${AK_MSVC_RUNTIME}")
    target_compile_options(${target} PRIVATE /W4 /permissive-)
    if(AK_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
    if(ENABLE_SANITIZERS)
      target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
    endif()
  else()
    target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra>)
    if(AK_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Werror>)
    endif()
    if(ENABLE_SANITIZERS)
      target_compile_options(${target} PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
        $<$<CONFIG:Debug>:-fno-sanitize-recover=all>
      )
      target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    endif()
  endif()
endfunction()

### Makes an executable a game of the engine: links it, and leaves next to the executable
### what it needs to run. The game's own folders assets/, shaders/ and config/ (next to the
### CMakeLists.txt that calls this) are copied if they exist; none of them is mandatory.
###   add_executable(MyGame src/main.cpp)
###   ak_setup_game(MyGame)
### If those folders are somewhere else, their parent folder goes as a second argument:
###   ak_setup_game(MyGame ${PROJECT_SOURCE_DIR})
function(ak_setup_game target)
  set(resources ${CMAKE_CURRENT_SOURCE_DIR})
  if(ARGC GREATER 1)
    get_filename_component(resources ${ARGV1} ABSOLUTE)
  endif()

  target_link_libraries(${target} PRIVATE AKEngine)
  ak_setup_target(${target})

  ### Windows: the Release game is a GUI program, so no console window opens with it. The entry
  ### point stays main() (MSVC would look for WinMain). No effect on other systems.
  set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
  if(MSVC)
    target_link_options(${target} PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
  endif()

  ### Windows: copy SDL3.dll / SDL3_mixer.dll next to the executable so it runs from there.
  if(WIN32)
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${target}> $<TARGET_FILE_DIR:${target}>
      COMMAND_EXPAND_LISTS)
  endif()

  ### The engine's shaders first: the game's folder is copied over them.
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../shaders $<TARGET_FILE_DIR:${target}>/shaders)
  foreach(dir assets shaders config)
    if(IS_DIRECTORY ${resources}/${dir})
      add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${resources}/${dir} $<TARGET_FILE_DIR:${target}>/${dir})
    endif()
  endforeach()
endfunction()
