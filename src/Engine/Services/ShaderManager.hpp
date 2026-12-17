// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Services/KeyHash.hpp"
// | -------------------------------
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Stores the shaders used by the engine.
   *
   * ShaderManager creates and owns every Shader and lets the rest of the
   * engine retrieve or use them by a string key, so each shader program is
   * compiled once and shared.
   *
   * Usage:
   * @code
   * shaders.Load("basic.frag", "basic.vert", "basic");
   * shaders.Draw("basic");
   * @endcode
   *
   * @note An OpenGL context must be current when a shader is loaded,
   *       because it is compiled at that moment.
   */
  class ShaderManager
  {
    public:
      /**
       * @brief Key of the engine's default shader (gl/texture), loaded by Batch::Init().
       *
       * It is a normal entry (Get(), Reload(), IMaterial work with it); the prefix keeps games
       * from colliding with it by accident.
       */
      static constexpr const char* DEFAULT_KEY = "ENG_Default";

      /**
       * @brief Destroys every stored shader.
       *
       * Any pointer previously returned by Get() becomes invalid after this
       * call, including the default shader the Batch holds: only for the engine's
       * shutdown (Engine::OnDestroy), never while the Batch can still draw.
       */
      void Clear();
      /**
       * @brief Loads a shader and stores it under a key.
       *
       * Note that the fragment shader comes first and the vertex shader
       * second, the opposite order of the Shader constructor.
       *
       * @param[in] frag  Fragment shader file to load.
       * @param[in] vert  Vertex shader file to load.
       * @param[in] idKey Key used to refer to this shader in the other
       *                  functions of the manager.
       * @return true if the shader is available under @p idKey (loaded now, or
       *         before with the same files); false if a file is missing, it does
       *         not compile/link (logged; nothing is stored, so Get() returns
       *         nullptr) or @p idKey is already taken by other files (logged; the
       *         stored shader is kept).
       */
      bool Load(const std::string& frag, const std::string& vert, const std::string& idKey);
      /**
       * @brief Returns a stored shader by key.
       *
       * @param[in] idKey Key the shader was loaded with.
       * @return Pointer to the shader, or nullptr if no shader was loaded
       *         with that key. The shader is owned by the manager and the
       *         pointer becomes invalid after Clear().
       */
      Shader* Get(const std::string& idKey);

      /**
       * @brief Reads the shader's files again and recompiles it in place (Shader::Reload()).
       *
       * Pointers to the shader stay valid; on any error the old program is kept.
       *
       * @param[in] idKey Key the shader was loaded with.
       * @return true if the shader was recompiled with the new sources.
       */
      bool Reload(const std::string& idKey);

      /**
       * @brief Reloads every shader (see Reload()).
       * @return How many were recompiled.
       */
      int ReloadAll(void);

      /// @brief Keys of the loaded shaders, sorted (tools: debug UI).
      std::vector<std::string> GetKeys(void) const;

      /**
       * @brief Files a shader was loaded from.
       *
       * @param[in] idKey Key the shader was loaded with.
       * @return { fragment, vertex } paths relative to shaders/, or empty strings if not loaded.
       */
      std::pair<std::string, std::string> GetFiles(const std::string& idKey) const;
      /**
       * @brief Selects a shader to draw with.
       *
       * @param[in] idKey Key the shader was loaded with.
       */
      void Draw(const std::string& idKey);
    private:
      /// @brief Stored shaders, indexed by key.
      std::unordered_map<std::string, std::unique_ptr<Shader>, StringHash, std::equal_to<>> m_shaders;
      /// @brief Files of each shader, { fragment, vertex }, for Reload().
      std::unordered_map<std::string, std::pair<std::string, std::string>, StringHash, std::equal_to<>> m_files;
  };
}
