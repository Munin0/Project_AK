# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(Project_AK PRIVATE
  Game.cpp
)

add_subdirectory(Dialog)
add_subdirectory(Map)
add_subdirectory(Objects)
add_subdirectory(Scenes)
add_subdirectory(Systems)
add_subdirectory(Transitions)
