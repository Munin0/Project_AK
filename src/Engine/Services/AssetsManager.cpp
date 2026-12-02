// | -------------------------------
#include "AssetsManager.hpp"
// | -------------------------------
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Image/ImagePixel.hpp"
#include "Engine/Render/Image/Image.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include <exception>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
// | -------------------------------

namespace ENG
{
  void AssetsManager::Init()
  {
    m_textureArray.Init(2048, 2048, 16);
  }

  bool AssetsManager::Load(const std::string& path, const std::string& keyName)
  {
    auto p = Path::Get().AssetsPath / path;
    if (m_mapImages.contains(keyName)) 
    {
      LOG_ERROR(" | << mapImages contains: " + keyName);
      return false;
    }

    auto img = std::make_shared<RImage>(p.string(),keyName);
    if (!img->LoadImage())
      return false;   // RImage logged why

    m_mapImages[keyName] = img;
    return true;
  }

  bool AssetsManager::LoadAtlas(const std::string& path, const std::string& idkey)
  {
    if (m_atlases.contains(idkey))
      return true;

    const auto jsonPath = Path::Get().AssetsPath / path;

    AtlasData data;
    try
    {
      data = ParseAtlasJSON(jsonPath.string());
    }
    catch (const std::exception& e)
    {
      LOG_ERROR(std::format("Atlas '{}': invalid JSON: {}", idkey, e.what()));
      return false;
    }

    const auto texturePath = jsonPath.parent_path() / data.m_texturePath;
    ImagePixels img = LoadImagePixels(texturePath.string());
    if (!img.m_data)
    {
      LOG_ERROR(std::format("Atlas '{}': could not load the image {}", idkey, texturePath.string()));
      return false;
    }

    if (data.m_tileWidth > 0 && data.m_tileHeight > 0 &&
        (img.m_width % data.m_tileWidth != 0 || img.m_height % data.m_tileHeight != 0))
    {
      LOG_ERROR(std::format("Atlas '{}': image {}x{} is not a multiple of the cell {}x{}",
            idkey, img.m_width, img.m_height, data.m_tileWidth, data.m_tileHeight));
    }

    // A region is valid if it is not empty and fits inside the image
    const auto fits = [&](int x, int y, int w, int h)
    {
      return w > 0 && h > 0 &&
        x >= 0 && y >= 0 &&
        x + w <= img.m_width &&
        y + h <= img.m_height;
    };

    for (const auto& [animName, a] : data.m_animations)
    {
      // Frames go horizontally: the total width is frameCount * w
      if (a.m_frameCount <= 0 || !fits(a.m_x, a.m_y, a.m_frameCount * a.m_w, a.m_h))
      {
        LOG_ERROR(std::format("Atlas '{}': animation '{}' our range (x={}, y={}, frame={}x{}, frames={}, img={}x{})",
              idkey, animName, a.m_x, a.m_y, a.m_w, a.m_h, a.m_frameCount, img.m_width, img.m_height));
        return false;
      }
    }

    for (const auto& [tileName, t] : data.m_tiles)
    {
      if (!fits(t.m_x, t.m_y, t.m_w, t.m_h))
      {
        LOG_ERROR(std::format("Atlas '{}': tile '{}' outside the atlas (x={}, y={}, {}x{}, image={}x{})",
              idkey, tileName, t.m_x, t.m_y, t.m_w, t.m_h, img.m_width, img.m_height));
        return false;
      }
    }

    const int layer = m_textureArray.UploadLayer(img.m_data, img.m_width, img.m_height);
    if (layer < 0)
    {
      LOG_ERROR(std::format("Atlas '{}': UploadLayer failed (TextureArray full or image bigger than the container)", idkey));
      return false;
    }

    data.m_atlasLayer      = layer;
    data.m_atlasWidth      = img.m_width;
    data.m_atlasHeight     = img.m_height;
    data.m_containerWidth  = m_textureArray.GetWidth();
    data.m_containerHeight = m_textureArray.GetHeight();

    m_atlases.emplace(idkey, std::move(data));
    return true;
  }

  std::shared_ptr<RImage> AssetsManager::GetTexture(const std::string& keyName)
  {
    auto it = m_mapImages.find(std::string_view{keyName});
    if(it == m_mapImages.end())
      return nullptr;
    return it->second;
  }

  const AtlasData* AssetsManager::GetAtlas(const std::string& key) const
  {
    auto it = m_atlases.find(key);
    if(it == m_atlases.end())
      return nullptr;
    return &it->second;
  }

  const AtlasData* AssetsManager::GetAtlasByTexture(const std::string& texturePath) const
  {
    if(texturePath.empty())
      return nullptr;
    const std::string texName = std::filesystem::path(texturePath).filename().string();
    for (const auto& [key, data] : m_atlases)
    {
      if(std::filesystem::path(data.m_texturePath).filename().string() == texName)
        return &data;
    }
    return nullptr;
  }

  void AssetsManager::Clear()
  {
    m_mapImages.clear();
    m_atlases.clear();
    m_textureArray.Destroy();
  }
}
