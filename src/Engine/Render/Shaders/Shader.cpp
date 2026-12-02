// | -------------------------------
#include "Shader.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <cstddef>
#include <string>
// | -------------------------------

namespace
{
  // The info log size is asked to GL, so long errors are never cut.
  std::string GetShaderLog(GLuint shader)
  {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length); // includes the '\0'
    if (length <= 1)
      return {};
    std::string log(static_cast<size_t>(length), '\0');
    glGetShaderInfoLog(shader, length, nullptr, log.data());
    log.resize(static_cast<size_t>(length - 1));
    return log;
  }

  std::string GetProgramLog(GLuint program)
  {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length); // includes the '\0'
    if (length <= 1)
      return {};
    std::string log(static_cast<size_t>(length), '\0');
    glGetProgramInfoLog(program, length, nullptr, log.data());
    log.resize(static_cast<size_t>(length - 1));
    return log;
  }

  // Creates and compiles one stage. Returns 0 (and logs the error) on failure.
  GLuint CompileStage(GLenum type, const std::string& source, const char* name)
  {
    const char* src = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
      LOG_ERROR(" |    >> Error with -" + std::string(name) + "- Shader: " + GetShaderLog(shader));
      glDeleteShader(shader);
      return 0;
    }
    LOG_INFO(" |    >> " + std::string(name) + " Shader compile successfully");
    return shader;
  }
}

namespace ENG
{
  int Shader::s_countShaders = 0;

  Shader::Shader(const std::string& frag, const std::string& vert)
    : m_vert{vert}, m_frag{frag}
  {
    bool result = this->CompileShader();
    if(result)
      LOG_INFO(" |    >> Shader program created successfully");
    else
      LOG_ERROR(" |    >> Shader program NOT created");
  }

  bool Shader::CompileShader(void)
  {
    LOG_INFO(" | -- SHADER COMPILATION [" + std::to_string(s_countShaders) + "]");
    m_vertex   = 0;
    m_fragment = 0;
    m_program  = glCreateProgram();

    // Deletes the stage objects (deleting 0 is a no-op). Once the program is
    // linked they are no longer needed, and on failure they must not leak.
    auto deleteStages = [this]()
    {
      glDeleteShader(m_vertex);
      glDeleteShader(m_fragment);
      m_vertex   = 0;
      m_fragment = 0;
    };
    auto fail = [this, &deleteStages]()
    {
      deleteStages();
      glDeleteProgram(m_program);
      m_program = 0;
      return false;
    };

    if (!m_vert.empty())
    {
      m_vertex = CompileStage(GL_VERTEX_SHADER, m_vert, "Vertex");
      if (m_vertex == 0)
        return fail();
      glAttachShader(m_program, m_vertex);
    }
    else
      LOG_INFO(" |    >> Vertex is Empty");

    if (!m_frag.empty())
    {
      m_fragment = CompileStage(GL_FRAGMENT_SHADER, m_frag, "Fragment");
      if (m_fragment == 0)
        return fail();
      glAttachShader(m_program, m_fragment);
    }
    else
      LOG_INFO(" |    >> Fragment is Empty");

    glLinkProgram(m_program);
    GLint success = GL_FALSE;
    glGetProgramiv(m_program, GL_LINK_STATUS, &success);
    if (!success)
    {
      LOG_ERROR(" |    >> Error with -Program- link: " + GetProgramLog(m_program));
      return fail();
    }
    LOG_INFO(" |    >> Program linked successfully");

    deleteStages();
    ++s_countShaders;
    return true;
  }

  bool Shader::Reload(const std::string& frag, const std::string& vert)
  {
    // CompileShader() overwrites m_program: keep the old one until the new one links.
    const GLuint      oldProgram = m_program;
    const std::string oldVert    = m_vert;
    const std::string oldFrag    = m_frag;
    m_vert = vert;
    m_frag = frag;
    if (CompileShader())
    {
      glDeleteProgram(oldProgram);
      return true;
    }
    m_program = oldProgram;
    m_vert    = oldVert;
    m_frag    = oldFrag;
    return false;
  }

  void Shader::ToString(void) const
  {
    LOG_INFO("Program: " + std::to_string(this->m_program) + " Vertex: " + this->m_vert + " Fragment: " + this->m_frag);
    LOG_INFO("VertexID: " + std::to_string(this->m_vertex) + " FragmentID: " + std::to_string(m_fragment));
  }
}
