// | -------------------------------
#include "DebugView.hpp"
// | -------------------------------
#if defined(AK_DEBUG_UI)
// | -------------------------------
#include <algorithm>
#include <bitset>
#include <cstdint>
#include <vector>
// | -------------------------------

namespace ENG::DebugView
{
  namespace
  {
    std::bitset<256>      s_hiddenLayers;   ///< Layers the debug UI hides.
    bool                  s_enabled = false;   ///< The debug UI is shown (layers are hidden only then).
    std::vector<MapNote>  s_maps;           ///< Maps drawn this frame.
    std::vector<ClipNote> s_clips;          ///< Clip rectangles applied this frame.
    std::vector<LightingNote> s_lightings;  ///< Lights rendered this frame.
    bool                  s_lightingOff = false;   ///< The debug UI has turned them off.
    std::vector<Camera2D*> s_cameras;       ///< Live cameras (AddCamera / RemoveCamera).
  }

  bool IsLayerHidden(uint8_t layer)
  {
    return s_enabled && s_hiddenLayers.test(layer);
  }

  void SetLayerHidden(uint8_t layer, bool hidden)
  {
    s_hiddenLayers.set(layer, hidden);
  }

  void ShowAllLayers(void)
  {
    s_hiddenLayers.reset();
  }

  void SetEnabled(bool enabled)
  {
    s_enabled = enabled;
  }

  void NoteMap(const SceneMap* map, const Camera2D* camera)
  {
    // A scene draws its map in several layer ranges: keep it once.
    const bool known = std::any_of(s_maps.begin(), s_maps.end(),
                                   [map](const MapNote& note) { return note.m_map == map; });
    if (!known)
      s_maps.push_back({map, camera});
  }

  void NoteClipRect(int x, int y, int w, int h)
  {
    // The same clip is applied again on every flush inside it: keep it once.
    const bool known = std::any_of(s_clips.begin(), s_clips.end(), [&](const ClipNote& c)
                                   { return c.m_x == x && c.m_y == y && c.m_w == w && c.m_h == h; });
    if (!known)
      s_clips.push_back({x, y, w, h});
  }

  void NoteLighting(const Lighting* lighting, const Camera2D* camera)
  {
    s_lightings.push_back({lighting, camera});
  }

  const std::vector<LightingNote>& GetLightings(void)
  {
    return s_lightings;
  }

  bool IsLightingOff(void)
  {
    return s_enabled && s_lightingOff;
  }

  void SetLightingOff(bool off)
  {
    s_lightingOff = off;
  }

  void BeginFrame(void)
  {
    s_maps.clear();
    s_clips.clear();
    s_lightings.clear();
  }

  const std::vector<MapNote>& GetMaps(void)
  {
    return s_maps;
  }

  const std::vector<ClipNote>& GetClipRects(void)
  {
    return s_clips;
  }

  void AddCamera(Camera2D* camera)
  {
    if (camera && std::find(s_cameras.begin(), s_cameras.end(), camera) == s_cameras.end())
      s_cameras.push_back(camera);
  }

  void RemoveCamera(const Camera2D* camera)
  {
    std::erase(s_cameras, camera);
  }

  const std::vector<Camera2D*>& GetCameras(void)
  {
    return s_cameras;
  }

  bool IsCameraAlive(const Camera2D* camera)
  {
    return camera && std::find(s_cameras.begin(), s_cameras.end(), camera) != s_cameras.end();
  }
}

#endif   // AK_DEBUG_UI
