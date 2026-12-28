# Explicit source list (no GLOB): a new .cpp must be added here; the configure step
# warns about any .cpp under src/ that no target lists.
target_sources(AKEngine PRIVATE
  Button.cpp
  Checkbox.cpp
  Label.cpp
  Panel.cpp
  Slider.cpp
  Table.cpp
  TextBox.cpp
  TextReveal.cpp
  Tooltip.cpp
  Widget.cpp
)
