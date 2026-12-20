// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Batching/TextureArray.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Image/Image.hpp"
// | -------------------------------
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Loads and stores the textures and atlases used by the game.
   *
   * AssetsManager keeps every loaded texture (RImage) and atlas (AtlasData)
   * under a string key, so they can be requested later by name. It also owns
   * the TextureArray whose OpenGL ID is used by the renderer (see
   * Vertex::ArrayLayer).
   *
   * Lifetime: every asset has owners. Loaded with no owner (nullptr) it is
   * permanent and lives until Clear() (fonts, UI, what every scene uses).
   * Loaded with an owner (a scene passes `this`) it lives until every owner
   * released it with ReleaseOwner(); ScenesManager::ApplyPendingScene() does
   * that for the scene that is left, after the new one's Init(), so an atlas
   * both scenes load is kept and not read again. Loading a key that is
   * already loaded only adds the owner. UnloadAtlas() / UnloadTexture() remove
   * one at once, whoever owns it. An unloaded atlas gives its TextureArray
   * layer back, so the limit is the atlases loaded at the same time.
   *
   * Unloading does not reach what already copied the data: ISprite, IAnimator
   * and TileMap keep the layer index and the UVs, Widget keeps the AtlasData
   * pointer. Unload an asset only when nothing uses it (a scene's assets once
   * its pool was cleared in Destroy()).
   *
   * Usage:
   * @code
   * assets.Init();
   * assets.Load("player.png", "player");                     // permanent
   * assets.LoadAtlas("Atlas/Cave/cave.json", "Cave", this);  // owned by the scene
   * std::shared_ptr<ENG::RImage> tex = assets.GetTexture("player");
   * assets.ReleaseOwner(this);                               // "Cave" is unloaded
   * @endcode
   */
  class AssetsManager
  {
    public:
      /// @brief Default constructor.
      AssetsManager() = default;
      /// @brief Default destructor.
      ~AssetsManager() = default;
      /**
       * @brief Initializes the manager.
       *
       * Must be called before loading any asset.
       */
      void Init();
      /**
       * @brief Loads a texture and stores it under a key.
       *
       * If the key is already loaded from the same path, the image is not read
       * again: @p owner is only added to its owners.
       *
       * @param[in] path    Path of the image file to load, relative to the assets folder.
       * @param[in] keyName Key used to retrieve the texture later with GetTexture().
       * @param[in] owner   Who keeps it loaded (see the class notes); nullptr = permanent.
       * @return false if the key is used by another path or the image cannot be
       *         loaded (logged; nothing is stored, so GetTexture() returns nullptr).
       */
      bool Load(const std::string& path, const std::string& keyName, const void* owner = nullptr);
      /**
       * @brief Loads an atlas, uploads its image to a free TextureArray layer
       *        and stores it under a key.
       *
       * If the key is already loaded from the same path, nothing is read again:
       * @p owner is only added to its owners.
       *
       * @param[in] path  Path of the atlas JSON, relative to the assets folder.
       * @param[in] key   Key used to retrieve the atlas later with GetAtlas().
       * @param[in] owner Who keeps it loaded (see the class notes); nullptr = permanent.
       * @return false if the key is used by another path, the atlas is invalid
       *         or no layer is free (logged; nothing is stored).
       */
      bool LoadAtlas(const std::string& path, const std::string& key, const void* owner = nullptr);
      /**
       * @brief Removes a texture now, whoever owns it.
       *
       * The RImage is destroyed when the last std::shared_ptr to it goes away
       * (a Font keeps its own).
       *
       * @param[in] keyName Key the texture was loaded with.
       * @return false if no texture has that key (logged).
       */
      bool UnloadTexture(const std::string& keyName);
      /**
       * @brief Removes an atlas now, whoever owns it, and frees its layer.
       *
       * Pointers returned by GetAtlas() for it become invalid.
       *
       * @param[in] key Key the atlas was loaded with.
       * @return false if no atlas has that key (logged).
       */
      bool UnloadAtlas(const std::string& key);
      /**
       * @brief Takes @p owner out of every asset and unloads those left with no owner.
       *
       * Permanent assets are never unloaded here. ReleaseOwner(nullptr) does nothing.
       *
       * @param[in] owner The owner passed to Load() / LoadAtlas().
       * @return How many assets (textures + atlases) were unloaded.
       */
      int ReleaseOwner(const void* owner);
      /**
       * @brief Returns a previously loaded texture.
       *
       * @param[in] keyName Key the texture was loaded with.
       * @return Shared pointer to the texture. It is empty (nullptr) if no
       *         texture exists with that key.
       */
      std::shared_ptr<RImage> GetTexture(const std::string& keyName);
      /**
       * @brief Returns a previously loaded atlas.
       *
       * @param[in] key Key the atlas was loaded with.
       * @return Pointer to the atlas, or nullptr if no atlas exists with that
       *         key. The pointer is owned by the manager and becomes invalid
       *         after Clear().
       */
      const AtlasData* GetAtlas(const std::string& key) const;
      /**
       * @brief Finds a loaded atlas by the file name of its texture.
       *
       * Looks for a loaded atlas whose texture file name matches the given
       * path (basename only). This lets map importers, whose tilesets reference an
       * image, link them to an atlas that is already loaded.
       *
       * @param[in] texturePath Path of the texture image. Only the file name
       *                        is compared.
       * @return Pointer to the matching atlas, or nullptr if none matches.
       *         The pointer is owned by the manager and becomes invalid
       *         after Clear().
       */
      const AtlasData* GetAtlasByTexture(const std::string& texturePath) const;
      /**
       * @brief Returns the OpenGL ID of the texture array.
       *
       * @return The OpenGL texture ID of the TextureArray owned by the manager.
       */
      GLuint GetTextureArrayID() const { return m_textureArray.GetID(); }

      /// @brief The texture array (tools: debug UI resources panel).
      const TextureArray& GetTextureArray(void) const { return m_textureArray; }

      /// @brief Loaded atlases by key (tools: debug UI resources panel).
      const std::unordered_map<std::string, AtlasData>& GetAtlases(void) const { return m_atlases; }

      /// @brief Loaded standalone textures by key (tools: debug UI resources panel).
      const std::map<std::string, std::shared_ptr<RImage>, std::less<>>& GetTextures(void) const { return m_mapImages; }

      /// @brief Where a loaded asset came from and who keeps it loaded.
      struct AssetUse
      {
        std::string              m_path;              ///< Path it was loaded from (as passed).
        std::vector<const void*> m_owners;            ///< Owners that have not released it.
        bool                     m_permanent = false; ///< Loaded once with no owner: never released.
      };

      /**
       * @brief Owners of a loaded atlas (tools: debug UI resources panel).
       * @param[in] key Key of the atlas.
       * @return nullptr if no atlas has that key.
       */
      const AssetUse* GetAtlasUse(const std::string& key) const;

      /**
       * @brief Owners of a loaded texture (tools: debug UI resources panel).
       * @param[in] keyName Key of the texture.
       * @return nullptr if no texture has that key.
       */
      const AssetUse* GetTextureUse(const std::string& keyName) const;
      /**
       * @brief Releases every loaded asset.
       *
       * Any pointer previously returned by GetAtlas() or GetAtlasByTexture()
       * becomes invalid after this call.
       */
      void Clear(void);
    private:
      /// @brief Texture array reserved for array-based sampling.
      TextureArray m_textureArray;
      /// @brief Loaded atlases, indexed by key.
      std::unordered_map<std::string, AtlasData> m_atlases;
      /// @brief Loaded textures, indexed by key.
      std::map<std::string, std::shared_ptr<RImage>, std::less<>> m_mapImages;
      /// @brief Path and owners of each atlas (same keys as m_atlases).
      std::unordered_map<std::string, AssetUse> m_atlasUse;
      /// @brief Path and owners of each texture (same keys as m_mapImages).
      std::unordered_map<std::string, AssetUse> m_textureUse;
  };
}
