// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Light/Light.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <vector>
// | -------------------------------

namespace ENG
{
  /**
   * @brief The lights of a scene and its ambient light.
   *
   * A member of the scene that wants lights (like SceneMap or PhysicsWorld). Render()
   * darkens what is already drawn down to the ambient color and lights it where the
   * lights are, so it goes after the world and before the UI:
   * @code
   * void MyScene::Render(ENG::Batch& b)
   * {
   *   ENG::RenderObjects(m_pool, b, LAYER_GROUND, LAYER_UI_BG);   // the world
   *   m_lighting.Clear();
   *   m_lighting.Add(m_lamps);                 // the scene's own lights
   *   ENG::CollectLights(m_pool, m_lighting);  // the ILight of the objects
   *   m_lighting.Render(b);
   *   ENG::RenderObjects(m_pool, b, LAYER_UI_BG, LAYER_MAX);      // not darkened
   * }
   * @endcode
   * What it holds stays until Clear(): lights that never move can be added once, in Init().
   *
   * With the ambient at white and no lights Render() does nothing, so a scene by day
   * costs the same as one without lights. There are no shadows: a light goes through walls.
   */
  class Lighting
  {
    public:
      /// @brief Light of the places that no light reaches. White = by day; black = only what is lit is seen.
      ///        Over 1, up to 2, it makes the scene brighter. The alpha is not used.
      void SetAmbient(const Color& ambient) { m_ambient = ambient; }
      const Color& GetAmbient(void) const { return m_ambient; }

      void Add(const Light& light) { m_lights.push_back(light); }
      void Add(const std::vector<Light>& lights) { m_lights.insert(m_lights.end(), lights.begin(), lights.end()); }

      /// @brief Takes the lights away. The ambient stays.
      void Clear(void) { m_lights.clear(); }

      const std::vector<Light>& GetLights(void) const { return m_lights; }

      /// @brief Light that gets to a point: the ambient and every light. For the game: is the player in the dark?
      Color GetLightAt(const Vector2& point) const;

      /// @brief Whether Render() would change anything.
      bool IsNeeded(void) const;

      /// @brief Lights what has been drawn so far, seen with the camera of the batch (none: canvas units).
      void Render(Batch& b) const;

    private:
      Color              m_ambient{};
      std::vector<Light> m_lights;
  };
}
