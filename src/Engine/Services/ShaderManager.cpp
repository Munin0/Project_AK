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

  void ShaderManager::Load(const std::string& frag, const std::string& vert, const std::string& idKey)
  {
    if(m_shaders.contains(idKey))
    {
      return;
    }
    auto& path = Path::Get();
    auto p = Path::Get().ShadersPath;

    auto fPath = path.ReadFileString(p / frag);
    auto vPath = path.ReadFileString(p / vert);

    m_shaders[idKey] = std::move(std::make_unique<Shader>(fPath, vPath));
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
      LOG_ERROR(" | << Shader not find. [" + idKey + "]");
      b.SetMaterial(nullptr);
      return;
    }
    b.SetMaterial(it->second.get());
  }
}

