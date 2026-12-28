// | -------------------------------
#pragma once
// | -------------------------------
#include <cstdint>
#include <vector>
// | -------------------------------

namespace ENG
{
  class Camera2D;
  class Lighting;
  class SceneMap;

  /**
   * @brief What the debug UI sees of the frame being drawn, and the layers it hides.
   *
   * The render code notes here what it drew this frame (the SceneMaps and
   * the camera they used, the clip rectangles applied as glScissor), so the
   * DebugUI overlays can draw on top of them without the scenes knowing; and
   * it asks IsLayerHidden() before drawing a layer, so the debug UI can hide
   * tile and object layers.
   *
   * Notes only live for one frame: DebugUI::BeginFrame() clears them, and
   * DebugUI::Render() reads them at the end of the same frame (scenes change
   * in the update, so the pointers are still alive then).
   *
   * Only built with AK_DEBUG_UI; otherwise every function is an empty inline
   * (IsLayerHidden() a constexpr false), so the render code calls them in
   * every build at no cost.
   */
  namespace DebugView
  {
    /// @brief A SceneMap drawn this frame and the camera active when it was drawn.
    struct MapNote
    {
      const SceneMap* m_map    = nullptr;   ///< Map drawn (SceneMap::Render()).
      const Camera2D* m_camera = nullptr;   ///< Its camera (nullptr: canvas units).
    };

    /// @brief A Lighting rendered this frame and its camera.
    struct LightingNote
    {
      const Lighting* m_lighting = nullptr;   ///< The lights (Lighting::Render()).
      const Camera2D* m_camera   = nullptr;   ///< Its camera (nullptr: canvas units).
    };

    /// @brief A glScissor applied this frame, in framebuffer pixels (GL: origin bottom-left).
    struct ClipNote
    {
      int m_x = 0;   ///< Left.
      int m_y = 0;   ///< Bottom.
      int m_w = 0;   ///< Width.
      int m_h = 0;   ///< Height.
    };

#if defined(AK_DEBUG_UI)
    /**
     * @brief Whether a layer is hidden by the debug UI.
     *
     * Asked by ENG::RenderObjects() and SceneMap::Render() before drawing.
     *
     * @param[in] layer Draw layer (LAYER_* in Layers.hpp).
     * @return true if it must not be drawn.
     */
    bool IsLayerHidden(uint8_t layer);

    /**
     * @brief Hides or shows a layer (Debug draw panel).
     *
     * @param[in] layer  Draw layer.
     * @param[in] hidden true to stop drawing it.
     */
    void SetLayerHidden(uint8_t layer, bool hidden);

    /// @brief Shows every layer again.
    void ShowAllLayers(void);

    /**
     * @brief Turns the hidden layers on or off as a whole (DebugUI shown / hidden with F1).
     *
     * While off, IsLayerHidden() is false for every layer, but the choice is kept.
     *
     * @param[in] enabled true while the debug UI is shown.
     */
    void SetEnabled(bool enabled);

    /**
     * @brief Notes a SceneMap drawn this frame (called by SceneMap::Render()).
     *
     * @param[in] map    The map.
     * @param[in] camera Camera active while it was drawn (nullptr: canvas units).
     */
    void NoteMap(const SceneMap* map, const Camera2D* camera);

    /**
     * @brief Notes a clip rectangle applied this frame (called by Batch when it sets glScissor).
     *
     * @param[in] x Left, in framebuffer pixels.
     * @param[in] y Bottom, in framebuffer pixels.
     * @param[in] w Width.
     * @param[in] h Height.
     */
    void NoteClipRect(int x, int y, int w, int h);

    /// @brief Notes a Lighting rendered this frame (called by Lighting::Render()).
    void NoteLighting(const Lighting* lighting, const Camera2D* camera);

    /// @brief Lightings rendered this frame.
    const std::vector<LightingNote>& GetLightings(void);

    /// @brief Whether the debug UI has turned the lights off, to see the scene as it is drawn (only while it is shown).
    bool IsLightingOff(void);
    void SetLightingOff(bool off);

    /// @brief Clears the notes of the previous frame (DebugUI::BeginFrame()).
    void BeginFrame(void);

    /// @brief SceneMaps drawn this frame, once each.
    const std::vector<MapNote>& GetMaps(void);

    /// @brief Clip rectangles applied this frame, once each.
    const std::vector<ClipNote>& GetClipRects(void);

    /**
     * @brief Registers a live camera (called by the Camera2D constructors).
     *
     * Unlike the notes, the list is not cleared every frame: a camera stays
     * listed from its construction to its destruction, active or not, so the
     * debug UI can show where every camera is.
     *
     * @param[in] camera The camera.
     */
    void AddCamera(Camera2D* camera);

    /// @brief Unregisters a camera (called by the Camera2D destructor).
    void RemoveCamera(const Camera2D* camera);

    /// @brief Every live camera, in creation order.
    const std::vector<Camera2D*>& GetCameras(void);

    /// @brief Whether @p camera is still alive (it is in GetCameras()).
    bool IsCameraAlive(const Camera2D* camera);
#else
    inline constexpr bool IsLayerHidden(uint8_t) { return false; }
    inline void SetLayerHidden(uint8_t, bool) {}
    inline void ShowAllLayers(void) {}
    inline void SetEnabled(bool) {}
    inline void NoteMap(const SceneMap*, const Camera2D*) {}
    inline void NoteClipRect(int, int, int, int) {}
    inline void NoteLighting(const Lighting*, const Camera2D*) {}
    inline constexpr bool IsLightingOff(void) { return false; }
    inline void SetLightingOff(bool) {}
    inline void BeginFrame(void) {}
    inline void AddCamera(Camera2D*) {}
    inline void RemoveCamera(const Camera2D*) {}
#endif
  }
}
