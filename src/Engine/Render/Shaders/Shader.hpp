// | -------------------------------
#pragma once
// | -------------------------------
#include <glad/glad.h>
// | -------------------------------
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <cstddef>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief OpenGL shader program built from a vertex and a fragment shader.
   *
   * Shader compiles the given GLSL sources, links them into an OpenGL
   * program and exposes the program handle so it can be used for rendering.
   * It also keeps the location of the view-projection uniform.
   *
   * @note An OpenGL context must be current when a Shader is created,
   *       because compilation and linking are done in the constructor.
   */
  class Shader
  {
    public:
      /**
       * @brief Compiles and links a shader program.
       *
       * Both parameters are GLSL source code, not file paths. An empty
       * string means that the corresponding stage is skipped.
       *
       * @param[in] frag GLSL source code of the fragment shader.
       * @param[in] vert GLSL source code of the vertex shader.
       */
      Shader(const std::string& frag, const std::string& vert);
      /**
       * @brief Deletes the OpenGL program (glDeleteProgram).
       *
       * Deleting program 0 (a shader that failed to compile) is a no-op.
       */
      ~Shader()
      {
        glDeleteProgram(this->m_program);
      }

      /*
       * @brief 
       */
      Shader(const Shader&) = delete;
      void operator=(const Shader&) = delete;

      /**
       * @brief Outputs a textual description of the shader.
       */
      void ToString(void) const;
      /**
       * @brief Returns the OpenGL program handle.
       *
       * @return The handle of the linked program, to be used with
       *         glUseProgram().
       */
      GLuint GetProgram() const { return m_program; }

      /**
       * @brief Compiles new sources into this same Shader (hot reload).
       *
       * The object stays the same, so every pointer to it (IMaterial, Batch,
       * render queue) keeps working. If the new sources fail to compile or
       * link, the previous program and sources are kept (the error is logged).
       *
       * @param[in] frag GLSL source of the fragment shader.
       * @param[in] vert GLSL source of the vertex shader.
       * @return true if the new program replaced the old one.
       */
      bool Reload(const std::string& frag, const std::string& vert);
      /**
       * @brief Returns the location of the view-projection uniform.
       *
       * @return The uniform location. In OpenGL, -1 means that the uniform
       *         was not found in the program.
       */
      GLint GetViewProjectionLoc() const {return m_locViewProjection;}
    private:
      /**
       * @brief Compiles the vertex and fragment shaders and links the program.
       *
       * Private: called by the constructor and by Reload().
       *
       * For each non-empty source it creates, compiles and attaches the
       * shader to the program, then links the program. Every step is
       * reported through the log, and errors include the full GL info log.
       * The intermediate shader objects are always deleted. On failure the
       * program is deleted too and m_program is left at 0. The internal
       * shader counter is incremented on success.
       *
       * @return true if the program was compiled and linked successfully,
       *         false otherwise.
       */
      bool CompileShader(void);
      /// @brief Number of shader programs compiled and linked successfully so far. Shared by all instances.
      static int s_countShaders;
      /// @brief OpenGL program handle.
      GLuint          m_program = 0;
      /// @brief Location of the view-projection uniform in the program.
      GLint           m_locViewProjection = -1;
      /// @brief GLSL source code of the vertex shader.
      std::string     m_vert;
      /// @brief GLSL source code of the fragment shader.
      std::string     m_frag;
      /// @brief Temporary OpenGL handles of the vertex and fragment shaders (vertex, fragment); only used while compiling.
      GLuint          m_vertex = 0, m_fragment = 0;
  };
}
