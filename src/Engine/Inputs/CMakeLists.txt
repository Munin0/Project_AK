# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  ActionPrefab.cpp
  InputActions.cpp
  Mouse.cpp
  PollEvent.cpp
)
