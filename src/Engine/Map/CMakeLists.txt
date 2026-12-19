# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  CollisionGrid.cpp
  CollisionGridDebug.cpp
  MapLayerRules.cpp
  SceneMap.cpp
)

add_subdirectory(TileMap)
