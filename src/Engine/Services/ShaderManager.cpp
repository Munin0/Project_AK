// | -------------------------------
#include "ShaderManager.hpp"
// | -------------------------------
#include "Engine/Render/Render.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include <memory>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  void ShaderManager::Clear()
  {
    m_shaders.clear();
  }

  bool ShaderManager::Load(const std::string& frag, const std::string& vert, const std::string& idKey)
  {
    if(m_shaders.contains(idKey))
      return true;

    auto& path = Path::Get();
    const auto fSource = path.ReadFileString(path.ShadersPath / frag);
    const auto vSource = path.ReadFileString(path.ShadersPath / vert);
    if(!fSource || !vSource)
    {
      LOG_ERROR(" | << Shader '" + idKey + "' not loaded: missing source file");
      return false;
    }

    auto shader = std::make_unique<Shader>(*fSource, *vSource);
    if(shader->GetProgram() == 0)
    {
      // Shader already logged the GL info log of the failed compile/link.
      LOG_ERROR(" | << Shader '" + idKey + "' not loaded: compile/link failed");
      return false;
    }
    m_shaders[idKey] = std::move(shader);
    return true;
  }

  Shader* ShaderManager::Get(const std::string& idKey)
  {
    auto it = m_shaders.find(idKey);
    return (it != m_shaders.end()) ? it->second.get() : nullptr;
  }

  void ShaderManager::Draw(const std::string& idKey)
  {
    auto& b = Render::Get().GetBatcher();
    auto it = m_shaders.find(idKey);

    if(it == m_shaders.end())
    {
      LOG_ERROR(" | << Shader not found. [" + idKey + "]");
      b.SetMaterial(nullptr);
      return;
    }
    b.SetMaterial(it->second.get());
  }
}

