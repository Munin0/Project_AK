// | -------------------------------
#include "Render.hpp"
// | -------------------------------
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Utils/Config.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <glad/glad.h>
// | -------------------------------
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_error.h"
#include "SDL3/SDL_stdinc.h"
#include "SDL3/SDL_video.h"
// | -------------------------------
#include "glm/ext/matrix_float4x4.hpp"
#include <glm/ext/matrix_clip_space.hpp>
// | -------------------------------
#include <algorithm>
#include <string>
// | -------------------------------

namespace ENG
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  Render* Render::m_render = nullptr;

  Render& Render::Get(void)
  {
    if(!m_render)
      m_render = new Render();
    return *m_render;
  }
  void Render::Destroy(void)
  {
    delete m_render;
  }

  void Render::InitRenderContext(EngineConfig& eConfig)
  {
    LOG_INFO("Init Render context");
    int amountDisplays=0;
    this->m_displayId = SDL_GetDisplays(&amountDisplays);
    if (!this->m_displayId || amountDisplays <= 0)
      LOG_FATAL("No monitor was found: " + std::string(SDL_GetError()));
    LOG_INFO("Amount of Displays: " + std::to_string(amountDisplays));
    this->m_display = SDL_GetCurrentDisplayMode(this->m_displayId[0]);
    if (!this->m_display)
      LOG_FATAL("The mode of the monitor could not be read: " + std::string(SDL_GetError()));
    LOG_INFO("Display size; Width: " +std::to_string(this->m_display->w) + " Height: "+std::to_string(this->m_display->h));
    this->m_fullscreen = eConfig.m_eFullscreen;
    if (eConfig.m_canvasWidth > 0 && eConfig.m_canvasHeight > 0)
      m_canvasSize = {static_cast<float>(eConfig.m_canvasWidth),
                      static_cast<float>(eConfig.m_canvasHeight)};
    else
      LOG_ERROR("Invalid canvas size in eng.json, using 1920x1080");
    // Real window size (not the one requested in eng.json): the first scene is
    // laid out before the first frame, so it must already be correct here.
    UpdateWindowSize();
    LOG_INFO("Window size: " + std::to_string(static_cast<int>(m_windowsWidth)) + "x" +
             std::to_string(static_cast<int>(m_windowsHeight)) + ", canvas: " +
             std::to_string(static_cast<int>(m_canvasSize.x)) + "x" +
             std::to_string(static_cast<int>(m_canvasSize.y)));
    LOG_INFO("Creating BatchingContext");
    m_batch.Init(); 
  }
  
  bool Render::InitGLContext(void) const
  {
    if(!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
    {
      LOG_FATAL("The OpenGL functions could not be loaded. Update the graphics driver.");
      return false;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
  }

  bool Render::InitWindowSDLContext(const EngineConfig&  config)
  {
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
      LOG_FATAL("The video system could not be started: " + std::string(SDL_GetError()));
      return false;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

#if defined(__APPLE__)
    // macOS only hands out a Core context if it's also marked forward-compatible
    // (i.e. no legacy/deprecated GL functionality); other platforms ignore this flag.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL;
    if(config.m_eFullscreen)
      flags |= SDL_WINDOW_FULLSCREEN;
    this->m_window = SDL_CreateWindow(config.m_title.c_str(), config.m_viewWidth, config.m_viewHeight, flags);
    if(!this->m_window)
    {
      LOG_FATAL("The window could not be created: " + static_cast<std::string>(SDL_GetError()));
      return false;
    }
    
    // Windowed size to save on exit; replaced by the real one while windowed.
    m_windowedSize = {static_cast<float>(config.m_viewWidth),static_cast<float>(config.m_viewHeight)};
    // Window creation / fullscreen can be asynchronous (Wayland): wait for it,
    // so the size read afterwards is the real one.
    SDL_SyncWindow(this->m_window);

    this->m_glContext = SDL_GL_CreateContext(this->m_window);
    if(!this->m_glContext)
    {
      LOG_FATAL("OpenGL 4.6 could not be started. Update the graphics driver; the graphics card may not support it: " + std::string(SDL_GetError()));
      return false;
    }
    SDL_GL_SetSwapInterval(1);
    return true;
  }
  
  void Render::BindTarget(void) const
  {
    glBindFramebuffer(GL_FRAMEBUFFER, m_viewFramebuffer);   // 0 = the window
    glViewport(0, 0, static_cast<int>(m_pixelSize.x), static_cast<int>(m_pixelSize.y));
  }
  void Render::StartDraw(void)
  {
    m_batch.Begin();
  }

  void Render::EndDraw(void)
  {
    m_batch.End();
    if (m_viewFramebuffer != 0)
    {
      // The game went to the view texture: the tool draws on the window now.
      int pw = 0, ph = 0;
      SDL_GetWindowSizeInPixels(this->m_window, &pw, &ph);
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      glViewport(0, 0, pw, ph);
      glClearColor(0.08f, 0.08f, 0.09f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
    }
  }

  void Render::DestroyBatch()
  {
    m_lightRenderer.Shutdown();
    m_batch.Shutdown();
  }

  Batch& Render::GetBatcher(void)
  {
    return this->m_batch;
  }

  void Render::Present(void) const
  {
    SDL_GL_SwapWindow(this->m_window);
  }

  void Render::UpdateRender(void)
  {
    // Only touch the window when the requested mode differs from the real one:
    // calling SDL_SetWindowFullscreen every frame is wasteful and can flicker.
    const bool isFullscreen = (SDL_GetWindowFlags(this->m_window) & SDL_WINDOW_FULLSCREEN) != 0;
    if (isFullscreen != m_fullscreen)
      SDL_SetWindowFullscreen(this->m_window, m_fullscreen);

    // Logical size: used by the projections (canvas and camera).
    UpdateWindowSize();

    // Pixel size: what glViewport needs (differs from the logical size on HiDPI / scaled displays).
    int pw = 0, ph = 0;
    SDL_GetWindowSizeInPixels(this->m_window, &pw, &ph);

    if (m_gameView && m_gameViewRect.w >= 1.0f && m_gameViewRect.h >= 1.0f)
    {
      // Offscreen. By default at the window's resolution (the tool scales the image),
      // so the game sees the same screen as without the tool.
      int vw = pw, vh = ph;
      if (m_gameViewMatch)
      {
        // The game's screen is the view (same HiDPI ratio as the window).
        const float ratio = m_windowsWidth > 0.0f ? static_cast<float>(pw) / m_windowsWidth : 1.0f;
        vw = std::max(1, static_cast<int>(m_gameViewRect.w * ratio));
        vh = std::max(1, static_cast<int>(m_gameViewRect.h * ratio));
        this->m_windowsWidth  = m_gameViewRect.w;
        this->m_windowsHeight = m_gameViewRect.h;
        UpdateCanvas();
      }
      UpdateGameViewTarget(vw, vh);
      pw = vw;
      ph = vh;
    }
    else
    {
      if (!m_gameView)
        DestroyGameViewTarget();
    }
    m_pixelSize = {static_cast<float>(pw), static_cast<float>(ph)};
    BindTarget();

    // Keep the active camera's viewport in sync with the window, so changing
    // the window size or toggling fullscreen does not stretch or cut the view.
    if (Camera2D* cam = m_batch.GetCamera2D())
      cam->Resize(this->m_windowsWidth, this->m_windowsHeight);
  }

  void Render::UpdateWindowSize(void)
  {
    int w = 0, h = 0;
    SDL_GetWindowSize(this->m_window, &w, &h);
    if (w <= 0 || h <= 0)
      return;   // minimized: keep the last valid size
    this->m_windowsWidth  = static_cast<float>(w);
    this->m_windowsHeight = static_cast<float>(h);

    // Remember the windowed size (what OnSave stores), not the fullscreen one.
    if ((SDL_GetWindowFlags(this->m_window) & SDL_WINDOW_FULLSCREEN) == 0)
      m_windowedSize = {this->m_windowsWidth, this->m_windowsHeight};

    UpdateCanvas();
  }

  void Render::UpdateCanvas(void)
  {
    if (m_windowsWidth <= 0.0f || m_windowsHeight <= 0.0f)
      return;
    // Uniform scale so the whole canvas fits, centered in the window.
    m_canvasScale  = std::min(m_windowsWidth / m_canvasSize.x, m_windowsHeight / m_canvasSize.y);
    m_canvasOffset = {(m_windowsWidth - m_canvasSize.x * m_canvasScale) * 0.5f,
                      (m_windowsHeight - m_canvasSize.y * m_canvasScale) * 0.5f};
  }

  void Render::DestroyWindowSDLContext(void)
  {
    DestroyGameViewTarget();   // needs the GL context
    SDL_GL_DestroyContext(this->m_glContext);
    // m_display belongs to SDL (SDL_GetCurrentDisplayMode): don't free it.
    // m_displayId was allocated by SDL_GetDisplays and must be released.
    SDL_free(m_displayId);
    m_displayId = nullptr;
    SDL_DestroyWindow(this->m_window);
    SDL_Quit();
  }

  void Render::ToggleFullscreen(void)
  {
    this->m_fullscreen = !this->m_fullscreen;
  }

  // | ----------------------------------- Getters && Setters Context
  SDL_Window* Render::GetWindow(void)
  {
    return this->m_window;
  }

  void Render::SetScreenSize(float w, float h)
  {
    this->m_windowsWidth  = w;
    this->m_windowsHeight = h;
    UpdateCanvas();
  }

  Vector2 Render::GetScreenSize(void) const
  {
    return {this->m_windowsWidth,this->m_windowsHeight};
  }

  Vector2 Render::GetWindowedSize(void) const
  {
    return m_windowedSize;
  }

  Vector2 Render::GetPixelSize(void) const
  {
    return m_pixelSize;
  }

  // | ----------------------------------- UI canvas
  Vector2 Render::GetCanvasSize(void) const
  {
    return m_canvasSize;
  }

  float Render::GetCanvasScale(void) const
  {
    return m_canvasScale;
  }

  Rectangle Render::GetCanvasView(void) const
  {
    return Rectangle{.x = -m_canvasOffset.x / m_canvasScale,
                     .y = -m_canvasOffset.y / m_canvasScale,
                     .w = m_windowsWidth / m_canvasScale,
                     .h = m_windowsHeight / m_canvasScale};
  }

  glm::mat4 Render::GetCanvasProjection(void) const
  {
    const Rectangle v = GetCanvasView();
    return glm::ortho(v.x, v.x + v.w, v.y + v.h, v.y, -1.0f, 1.0f);
  }

  Vector2 Render::WindowToCanvas(const Vector2& windowPos) const
  {
    return {(windowPos.x - m_canvasOffset.x) / m_canvasScale,
            (windowPos.y - m_canvasOffset.y) / m_canvasScale};
  }

  bool Render::GetFullscreen(void) const
  {
    return m_fullscreen;
  }

  void Render::SetFullscreen(bool fullscreen)
  {
    this->m_fullscreen = fullscreen;
  }

  // | ----------------------------------- Game view
  void Render::SetGameView(bool enabled)
  {
    m_gameView = enabled;
  }

  void Render::SetGameViewRect(const Rectangle& windowRect)
  {
    m_gameViewRect = windowRect;
  }

  Vector2 Render::WindowToScreen(const Vector2& windowPos) const
  {
    if (m_viewFramebuffer == 0 || m_gameViewRect.w <= 0.0f || m_gameViewRect.h <= 0.0f)
      return windowPos;
    // From the view's rectangle to the game's screen (1:1 when the screen matches the view).
    const float sx = m_windowsWidth / m_gameViewRect.w;
    const float sy = m_windowsHeight / m_gameViewRect.h;
    return {(windowPos.x - m_gameViewRect.x) * sx, (windowPos.y - m_gameViewRect.y) * sy};
  }

  void Render::UpdateGameViewTarget(int width, int height)
  {
    if (m_viewFramebuffer != 0 && width == m_viewWidth && height == m_viewHeight)
      return;
    DestroyGameViewTarget();

    glCreateTextures(GL_TEXTURE_2D, 1, &m_viewTexture);
    glTextureStorage2D(m_viewTexture, 1, GL_RGBA8, width, height);
    glTextureParameteri(m_viewTexture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(m_viewTexture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_viewTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_viewTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glCreateFramebuffers(1, &m_viewFramebuffer);
    glNamedFramebufferTexture(m_viewFramebuffer, GL_COLOR_ATTACHMENT0, m_viewTexture, 0);
    if (glCheckNamedFramebufferStatus(m_viewFramebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
      LOG_ERROR("Game view framebuffer is not complete; drawing on the window");
      DestroyGameViewTarget();
      m_gameView = false;
      return;
    }
    m_viewWidth  = width;
    m_viewHeight = height;
  }

  void Render::DestroyGameViewTarget(void)
  {
    if (m_viewFramebuffer != 0)
      glDeleteFramebuffers(1, &m_viewFramebuffer);
    if (m_viewTexture != 0)
      glDeleteTextures(1, &m_viewTexture);
    m_viewFramebuffer = 0;
    m_viewTexture     = 0;
    m_viewWidth       = 0;
    m_viewHeight      = 0;
  }

  // | ----------------------------------- Color Context
  void Render::Clear(const Color& c)
  {
    glClearColor(c.m_r, c.m_g, c.m_b, c.m_a);
    glClear(GL_COLOR_BUFFER_BIT);
  }
  //
}
