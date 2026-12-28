// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Light/LightRenderer.hpp"
#include "Engine/Utils/Config.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <glm/ext/matrix_float4x4.hpp>
// | -------------------------------
#include "SDL3/SDL_video.h"
// | -------------------------------
// | -------------------------------

namespace ENG
{
  /**
   * @brief Rendering and window manager of the engine.
   *
   * Render is a singleton that owns the SDL window, the OpenGL context and
   * the Batch used to draw. It also handles the screen size and the
   * fullscreen state.
   *
   * Two sizes coexist:
   * - Screen size (GetScreenSize()): the real window size in logical pixels,
   *   read every frame. The world camera and the viewport follow it.
   * - Canvas size (GetCanvasSize()): the fixed reference resolution of
   *   RenderSpace::Screen (from `"canvas"` in eng.json, 1920x1080 by default).
   *   UI is laid out in canvas units; the canvas is scaled uniformly to fit the
   *   window and centered, so menus keep their place and proportions at any
   *   window size. If the aspect ratio differs, the canvas leaves margins on two
   *   sides (no bars are drawn: the world still fills the whole window).
   *
   * Game view (tools: the editor mode of the debug UI, F2): with
   * SetGameView(true) the frame is drawn into an offscreen texture
   * (GetGameViewTexture()) instead of the window; SetGameViewRect() says where
   * a tool shows it inside the window. By default the texture keeps the
   * window's resolution and the tool shows it scaled, so the game sees the
   * same screen size, cameras and canvas as without the tool (nothing is cut
   * when the view is small). With SetGameViewMatchRect(true) the screen size
   * becomes the size of the view instead (the world shown grows or shrinks
   * with it). The mouse (GetMousePosition(), through WindowToScreen()) is
   * converted from the view to the game's screen in both cases, so scenes
   * work the same. EndDraw() binds the window again for the tool.
   *
   * Access the instance through Render::Get(). It lives until the process ends:
   * at shutdown the Engine only frees what it holds (DestroyBatch(),
   * DestroyWindowSDLContext()) and nobody calls Destroy().
   */
  class Render
  {
    public:
      /**
       * @brief Returns the global Render instance.
       * @return Reference to the singleton instance.
       */
      static Render& Get(void);
      /**
       * @brief Destroys the global Render instance.
       *
       * Optional: the engine never calls it (see the class notes). Any reference previously
       * obtained through Get() becomes invalid after this call.
       */
      static void Destroy(void);

      /// @name Initialization and shutdown
      /// @{
      /**
       * @brief Initializes SDL and creates the window and its OpenGL context.
       *
       * The window is created fullscreen only when the configuration asks for it.
       *
       * @param[in] config Engine configuration (title, window size, fullscreen).
       * @return true on success, false if SDL, the window or the GL context failed.
       */
      bool InitWindowSDLContext(const EngineConfig& config);
      /**
       * @brief Initializes the render context from the engine configuration.
       *
       * @param[in] eConfig Configuration of the engine (title, resolution,
       *                    fullscreen mode).
       */
      void InitRenderContext(EngineConfig& eConfig);
      /**
       * @brief Initializes the OpenGL context.
       *
       * @return true if the OpenGL context was initialized successfully,
       *         false otherwise.
       */
      bool InitGLContext(void) const;
      /**
       * @brief Destroys the SDL window and its associated resources.
       */
      void DestroyWindowSDLContext(void);
      /// @}

      /// @name Frame control
      /// @{
      /**
       * @brief Present to the Screen the frame to render.
       */
      void Present(void) const;
      /**
       * @brief Presents the rendered frame on the window.
       */
      void UpdateRender(void);
      /**
       * @brief Makes OpenGL draw on the game's image (the window, or the game view), whole.
       *
       * For code that draws on a framebuffer of its own in the middle of a frame:
       * call it to go back.
       */
      void BindTarget(void) const;
      /**
       * @brief Begins the drawing of a frame.
       *
       * @see EndDraw()
       */
      void StartDraw();
      /**
       * @brief Ends the drawing of a frame.
       *
       * @see StartDraw()
       */
      void EndDraw();
      /// @}

      /// @name Window and screen
      /// @{
      /**
       * @brief Returns the SDL window.
       *
       * @return Pointer to the SDL window. It is owned by Render and must
       *         not be destroyed by the caller.
       */
      SDL_Window* GetWindow(void);
      /**
       * @brief Returns the OpenGL context of the window.
       *
       * @return The context. It is owned by Render and must not be destroyed
       *         by the caller (used by the debug UI backend).
       */
      SDL_GLContext GetGLContext(void) const { return m_glContext; }
      /**
       * @brief Sets the screen size.
       *
       * @param[in] w New screen width, in pixels.
       * @param[in] h New screen height, in pixels.
       */
      void SetScreenSize(float w, float h);
      /**
       * @brief Returns the screen size.
       *
       * @return A Vector2 where x is the width and y is the height, in pixels.
       */
      Vector2 GetScreenSize(void) const;
      /**
       * @brief Returns the size of the window in windowed mode.
       *
       * It is the last size the window had while not in fullscreen (or the one
       * from the configuration if it never left fullscreen). This is what should
       * be saved, so leaving the game in fullscreen does not store the size of
       * the monitor as the window size.
       *
       * @return { width, height }, in logical pixels.
       */
      Vector2 GetWindowedSize(void) const;
      /**
       * @brief Returns the size of the drawable area in real pixels (glViewport).
       *
       * Differs from GetScreenSize() on HiDPI / scaled displays. Used to turn
       * clip rectangles into glScissor pixels (Batch::PushClipRect()).
       *
       * @return { width, height }, in pixels.
       */
      Vector2 GetPixelSize(void) const;
      /**
       * @brief Tells whether the window is in fullscreen mode.
       *
       * @return true if the window is in fullscreen mode, false otherwise.
       */
      bool GetFullscreen(void) const;
      /**
       * @brief Enables or disables fullscreen mode.
       *
       * @param[in] fullscreen true to enable fullscreen, false to return to windowed mode.
       */
      void SetFullscreen(bool fullscreen);
      /**
       * @brief Switches between fullscreen and windowed mode.
       */
      void ToggleFullscreen(void);
      /// @}

      /// @name UI canvas (RenderSpace::Screen)
      /// @{
      /**
       * @brief Returns the size of the UI canvas (reference resolution).
       *
       * Screen-space objects are positioned in these units, whatever the real
       * window size is. Lay out menus and HUD with this, not GetScreenSize().
       *
       * @return { width, height }, in canvas units.
       */
      Vector2 GetCanvasSize(void) const;
      /**
       * @brief Returns the scale from canvas units to window pixels.
       * @return min(windowW / canvasW, windowH / canvasH).
       */
      float GetCanvasScale(void) const;
      /**
       * @brief Returns the part of the canvas space that the window shows.
       *
       * The canvas rectangle is (0, 0, canvasW, canvasH); when the aspect ratio
       * of the window is different, the window also shows some space around it
       * (negative x / y or beyond canvasW / canvasH).
       *
       * @return Visible rectangle, in canvas units (x/y = top-left corner).
       */
      Rectangle GetCanvasView(void) const;
      /**
       * @brief Projection matrix of Screen space (canvas units -> clip space).
       * @return Orthographic projection of GetCanvasView(), Y down.
       */
      glm::mat4 GetCanvasProjection(void) const;
      /**
       * @brief Converts a window position (e.g. the mouse) to canvas units.
       *
       * @param[in] windowPos Position in window logical pixels.
       * @return The same point in canvas units.
       */
      Vector2 WindowToCanvas(const Vector2& windowPos) const;
      /// @}

      /// @name Batch
      /// @{
      /**
       * @brief Returns the Batch used to submit draw calls.
       *
       * @return Reference to the Batch owned by Render.
       */
      Batch& GetBatcher(void);
      /// @brief Draws the lights (used by ENG::Lighting::Render()).
      LightRenderer& GetLightRenderer(void) { return m_lightRenderer; }
      /**
       * @brief Destroys the Batch and the LightRenderer, and releases their resources.
       */
      void DestroyBatch(void);
      /// @}

      /**
       * @brief Sets the color used by the renderer.
       *
       * @param[in] c Color to use.
       */
      void Clear(const Color& c);

      /// @name Game view (offscreen)
      /// @{
      /**
       * @brief Draws the game into an offscreen texture instead of the window.
       *
       * Takes effect in the next UpdateRender(). Turning it off frees the texture.
       *
       * @param[in] enabled true to draw offscreen (see the class description).
       */
      void SetGameView(bool enabled);

      /// @brief Whether the game is drawn offscreen.
      bool IsGameViewActive(void) const { return m_gameView; }

      /**
       * @brief Where the game view is shown inside the window, in logical pixels.
       *
       * Its size becomes the screen size from the next UpdateRender() (the
       * texture is resized when it changes); its position converts the mouse.
       *
       * @param[in] windowRect Rectangle of the view in window coordinates.
       */
      void SetGameViewRect(const Rectangle& windowRect);

      /// @brief The rectangle given to SetGameViewRect().
      const Rectangle& GetGameViewRect(void) const { return m_gameViewRect; }

      /**
       * @brief Whether the game's screen takes the size of the view rectangle.
       *
       * false (default): the game keeps the window's resolution and the view
       * shows it scaled (a tool should give a rectangle with the window's aspect).
       * true: the screen size is the rectangle's size (a smaller view shows
       * less of the world). Takes effect in the next UpdateRender().
       *
       * @param[in] match true to resize the game to the view.
       */
      void SetGameViewMatchRect(bool match) { m_gameViewMatch = match; }

      /// @brief See SetGameViewMatchRect().
      bool IsGameViewMatchRect(void) const { return m_gameViewMatch; }

      /**
       * @brief Texture with the last frame of the game view (GL origin: bottom-left).
       * @return The GL texture id, or 0 if the game view is off.
       */
      unsigned int GetGameViewTexture(void) const { return m_viewTexture; }

      /**
       * @brief Converts a window position to the game's screen position.
       *
       * The identity when the game is drawn on the window; with the game view,
       * relative to the view's rectangle and scaled from its size to the
       * game's screen size.
       *
       * @param[in] windowPos Position in window logical pixels.
       * @return The position in screen space of the game (what cameras expect).
       */
      Vector2 WindowToScreen(const Vector2& windowPos) const;
      /// @}
    protected:
      /// @brief Window width and height, in logical pixels (see GetScreenSize()).
      float m_windowsWidth = 0.0f, m_windowsHeight = 0.0f;
    private:
      /// @brief Reads the real window size and recomputes the canvas transform.
      void UpdateWindowSize(void);
      /// @brief Recomputes m_canvasScale / m_canvasOffset from the window size.
      void UpdateCanvas(void);

      /// @brief Creates / resizes the game view texture and framebuffer (pixels).
      void UpdateGameViewTarget(int width, int height);

      /// @brief Frees the game view texture and framebuffer.
      void DestroyGameViewTarget(void);

      bool         m_gameView      = false;          ///< Draw offscreen (SetGameView()).
      Rectangle    m_gameViewRect{0.0f, 0.0f, 0.0f, 0.0f};  ///< Where the view is shown (window coords).
      bool         m_gameViewMatch = false;          ///< Screen size = view size (SetGameViewMatchRect()).
      unsigned int m_viewFramebuffer = 0;            ///< FBO of the game view.
      unsigned int m_viewTexture     = 0;            ///< Color texture of the FBO.
      int          m_viewWidth       = 0;            ///< Texture size, pixels.
      int          m_viewHeight      = 0;            ///< Texture size, pixels.

      /// @brief Last window size while not in fullscreen, in logical pixels.
      Vector2           m_windowedSize{0.0f, 0.0f};
      /// @brief Drawable size in real pixels (what glViewport gets).
      Vector2           m_pixelSize{0.0f, 0.0f};
      /// @brief Reference resolution of Screen space.
      Vector2           m_canvasSize{1920.0f, 1080.0f};
      /// @brief Canvas units -> window pixels.
      float             m_canvasScale = 1.0f;
      /// @brief Window position of the canvas origin, in logical pixels.
      Vector2           m_canvasOffset{0.0f, 0.0f};
      /// @brief Whether the window is currently in fullscreen mode.
      bool              m_fullscreen = false;
      /// @brief Batch used to submit and render draw calls.
      Batch           m_batch;
      /// @brief The lights, in OpenGL.
      LightRenderer   m_lightRenderer;
      /// @brief SDL window. nullptr until the window is created.
      SDL_Window*       m_window = nullptr;
      /// @brief OpenGL context of the window. nullptr until it is created.
      SDL_GLContext     m_glContext = nullptr;
      /// @brief Pointer to the display IDs reported by SDL.
      SDL_DisplayID*    m_displayId = 0;
      /// @brief Display mode of the display the window is shown on.
      const SDL_DisplayMode* m_display = nullptr;
    private:
      /// @brief Private constructor; the instance is created by the first Get().
      explicit Render() = default;
      /// @brief Pointer to the global Render instance. nullptr while no instance exists.
      static Render* m_render;
  };
}
