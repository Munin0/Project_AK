# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  Render.cpp
  RenderLayers.cpp
)

add_subdirectory(Batching)
add_subdirectory(Camera)
add_subdirectory(Color)
add_subdirectory(Geometry)
add_subdirectory(Image)
add_subdirectory(Light)
add_subdirectory(Shaders)
