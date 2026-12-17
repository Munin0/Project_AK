// | -------------------------------
#include "ShaderManager.hpp"
// | -------------------------------
#include "Engine/Render/Render.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  void ShaderManager::Clear()
  {
    m_shaders.clear();
    m_files.clear();
  }

  bool ShaderManager::Load(const std::string& frag, const std::string& vert, const std::string& idKey)
  {
    if(auto it = m_files.find(idKey); it != m_files.end())
    {
      if(it->second.first == frag && it->second.second == vert)
        return true;
      LOG_ERROR(" | << Shader '" + idKey + "' not loaded: key already used by " + it->second.first +
                " / " + it->second.second);
      return false;
    }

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
    m_files[idKey]   = {frag, vert};
    return true;
  }

  bool ShaderManager::Reload(const std::string& idKey)
  {
    auto shader = m_shaders.find(idKey);
    auto files  = m_files.find(idKey);
    if (shader == m_shaders.end() || files == m_files.end())
    {
      LOG_ERROR(" | << Shader '" + idKey + "' cannot be reloaded: not loaded");
      return false;
    }

    auto& path = Path::Get();
    const auto fSource = path.ReadFileString(path.ShadersPath / files->second.first);
    const auto vSource = path.ReadFileString(path.ShadersPath / files->second.second);
    if (!fSource || !vSource)
      return false;   // ReadFileString logged it; the old program stays

    if (!shader->second->Reload(*fSource, *vSource))
    {
      LOG_ERROR(" | << Shader '" + idKey + "' not reloaded: compile/link failed, keeping the old one");
      return false;
    }
    LOG_INFO(" | << Shader '" + idKey + "' reloaded");
    return true;
  }

  int ShaderManager::ReloadAll(void)
  {
    int count = 0;
    for (const std::string& key : GetKeys())
      count += Reload(key) ? 1 : 0;
    return count;
  }

  std::vector<std::string> ShaderManager::GetKeys(void) const
  {
    std::vector<std::string> keys;
    keys.reserve(m_shaders.size());
    for (const auto& [key, shader] : m_shaders)
      keys.push_back(key);
    std::sort(keys.begin(), keys.end());
    return keys;
  }

  std::pair<std::string, std::string> ShaderManager::GetFiles(const std::string& idKey) const
  {
    auto it = m_files.find(idKey);
    return it != m_files.end() ? it->second : std::pair<std::string, std::string>{};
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

