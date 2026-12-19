# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  AtlasData.cpp
  Image.cpp
  ImagePixel.cpp
  SpriteTransform.cpp
)
