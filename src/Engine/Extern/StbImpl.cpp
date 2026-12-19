// | -------------------------------
// Implementation of the stb single-header libraries (once for the whole engine).
// Compiled without warnings (-w, see src/Engine/Extern/CMakeLists.txt): third-party code.
// | -------------------------------
#define STB_IMAGE_IMPLEMENTATION
#include "Engine/Extern/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "Engine/Extern/stb_image_write.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "Engine/Extern/stb_truetype.h"
