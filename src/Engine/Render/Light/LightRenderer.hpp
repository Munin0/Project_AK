// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Batching/Batch.hpp"
// | -------------------------------
#include <glm/ext/vector_float4.hpp>
// | -------------------------------
#include <vector>
// | -------------------------------

namespace ENG
{
  class Lighting;

  /**
   * @brief The OpenGL side of the lights. Render owns the only one; games use ENG::Lighting.
   *
   * The lights are added up in a texture of their own (the light map), half as big as the
   * screen, that starts with the ambient color. Then the screen is multiplied by it. The
   * glow goes to a second texture, that is added on top.
   *
   * Everything is created with the first light that is drawn, so a game without lights
   * does not pay for it.
   */
  class LightRenderer
  {
    public:
      /// @brief Keys of its shaders in the ShaderManager.
      static constexpr const char* LIGHT_KEY = "ENG_Light";
      static constexpr const char* MAP_KEY   = "ENG_LightMap";

      LightRenderer() = default;
      LightRenderer(const LightRenderer&) = delete;
      LightRenderer& operator=(const LightRenderer&) = delete;

      /// @brief Draws what the batch has pending and lights it. If the shaders are missing, it logs it once and draws no light.
      void Draw(Batch& b, const Lighting& lighting);

      /// @brief Frees the textures and buffers. It needs the GL context.
      void Shutdown(void);

    private:
      /// @brief A light as shaders/gl/light.vs reads it (std430).
      struct LightGPU
      {
        glm::vec4 m_place;   ///< x, y, radius, falloff.
        glm::vec4 m_color;   ///< Color with its intensity, glow.
        glm::vec4 m_cone;    ///< Direction (x, y), half of the opening and faded part, in radians.
      };

      /// @brief Loads the shaders and creates the buffers, the first time.
      bool Prepare(void);

      /// @brief Creates the textures again when the size of the screen changes.
      bool UpdateTarget(int width, int height);
      void DestroyTarget(void);

      std::vector<LightGPU> m_visible;            ///< Of the last Draw(), kept to reuse its memory.
      unsigned int          m_vao         = 0;    ///< Without attributes: the shaders make their own corners.
      unsigned int          m_buffer      = 0;    ///< The lights.
      unsigned int          m_framebuffer = 0;
      unsigned int          m_light       = 0;    ///< Texture: ambient and lights.
      unsigned int          m_glow        = 0;    ///< Texture: what is seen in the air.
      int                   m_width = 0, m_height = 0;
      bool                  m_failed      = false;
  };
}
