// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Layer/Scene.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Text/Font/Font.hpp"
// | ------------------------------------ |
#include <string>
#include <vector>
// | ------------------------------------ |

namespace APP
{
  /**
   * @brief Main menu: a title (Label), a name field (TextBox) and three buttons.
   *
   * - "Jugar": goes to the "GameScene".
   * - "Opciones": shows the options Panel (Checkbox, Sliders, "Cerrar").
   * - "Salir": closes the application.
   *
   * The version Label is anchored to the bottom-right corner of the window.
   * It is drawn in screen space (no camera).
   */
  class MainMenu : public ENG::Scene
  {
    public:
      MainMenu(const std::string& id);

      // | Scene interface
      void Init(void)               override;
      void Destroy(void)            override;
      void Inputs(float dt)         override;
      void Update(float dt)         override;
      void UpdateFixed(float dt)    override;
      void Render(ENG::Batch& b)  override;

    private:
      // | Own methods of the scene
      /// @brief Creates the options Panel (hidden, centered on the window) with its children.
      /// @return Its ObjectID.
      ENG::ObjectID CreateOptionsPanel(ENG::Font& font);

      /// @brief Shows or hides the options Panel.
      void ShowOptions(bool show);

      /// @brief Writes the current keys of each control in its button ("..." while rebinding).
      void RefreshControlButtons(void);

    private:
      /// @brief Options Panel (in m_pool).
      ENG::ObjectID m_optionsId = ENG::NULL_ID;
      /// @brief Rebindable actions shown in the controls section, in order.
      std::vector<std::string> m_controlActions;
      /// @brief Text shown in each control button (only changed when it differs).
      std::vector<std::string> m_controlTexts;
  };
}
