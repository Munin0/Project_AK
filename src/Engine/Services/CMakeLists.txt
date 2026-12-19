# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  AssetsManager.cpp
  CSVManager.cpp
  ClockManager.cpp
  FontManager.cpp
  MusicManager.cpp
  SFXManager.cpp
  ScenesManager.cpp
  Services.cpp
  ShaderManager.cpp
  TimerManager.cpp
  WorldSaver.cpp
)
