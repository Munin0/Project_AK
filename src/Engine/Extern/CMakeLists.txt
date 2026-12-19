# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  StbImpl.cpp
)

# Third-party implementation: no warnings.
set_source_files_properties(StbImpl.cpp TARGET_DIRECTORY AKEngine PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:MSVC>:/w>$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-w>")
