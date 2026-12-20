# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  Engine.cpp
)

add_subdirectory(Component)
add_subdirectory(Debug)
add_subdirectory(Events)
add_subdirectory(Extern)
add_subdirectory(GUI)
add_subdirectory(Inputs)
add_subdirectory(Layer)
add_subdirectory(Map)
add_subdirectory(Modules)
add_subdirectory(Object)
add_subdirectory(Physics)
add_subdirectory(Render)
add_subdirectory(Services)
add_subdirectory(Text)
add_subdirectory(Utils)
