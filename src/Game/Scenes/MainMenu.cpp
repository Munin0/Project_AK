// | ------------------------------------ |
#include "MainMenu.hpp"
// | ------------------------------------ |
#include "Engine/GUI/Button.hpp"
#include "Engine/GUI/Checkbox.hpp"
#include "Engine/GUI/Label.hpp"
#include "Engine/GUI/Panel.hpp"
#include "Engine/GUI/Slider.hpp"
#include "Engine/GUI/TextBox.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/Mouse.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Layer/Scene.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Physics/Collision.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Object/PoolSystems.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Services/FontManager.hpp"
#include "Engine/Services/MusicManager.hpp"
#include "Engine/Services/SFXManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include "Game/Systems/Functions.hpp"
// | ------------------------------------ |
#include "SDL3/SDL_mouse.h"
// | ------------------------------------ |
#include <any>
#include <functional>
#include <memory>
#include <string>
#include <utility>
// | ------------------------------------ |

namespace
{
  const ENG::Vector2     BUTTON_SIZE{220.0f, 60.0f};
  constexpr float        BUTTON_GAP = 20.0f;

  const ENG::Vector2     OPTIONS_SIZE{600.0f, 460.0f};
  constexpr float        OPTIONS_PADDING = 30.0f;

  /// @brief Style of the menu buttons (also used by the options Panel).
  ENG::WidgetStyle ButtonStyle(void)
  {
    ENG::WidgetStyle style;
    style.m_drawBackground   = true;
    style.m_background       = ENG::Color::White;
    style.m_backgroundHover  = ENG::Color::Yellow;
    style.m_outline          = ENG::Color::Red;
    style.m_outlineFocused   = ENG::Color::Green;
    style.m_outlineThickness = 3.f;
    return style;
  }

  /// @brief Style of a Label that is only text (no background, the pointer goes through).
  void MakeTextOnly(ENG::Label& label)
  {
    ENG::WidgetStyle style   = label.GetStyle();
    style.m_drawBackground   = false;
    style.m_outlineThickness = 0.0f;
    label.SetStyle(style);
    label.SetBlocksPointer(false);
  }
}

namespace APP
{
  MainMenu::MainMenu(const std::string& id) : ENG::Scene{}
  {
    m_sceneId = id;
  }

  void MainMenu::Init(void)
  {
    if (m_isInit)
      return;


    // UI is laid out in canvas units (fixed reference size), not window pixels.
    const ENG::Vector2 screen = ENG::Render::Get().GetCanvasSize();
    const float        cx     = screen.x * 0.5f;
    ENG::Font*         font   = ENG::Services::Fonts().GetFont("CabinItalic");
    if (!font)
    {
      LOG_ERROR(" | << MainMenu: font 'CabinItalic' not loaded");
      return;
    }

    // ###############################
    // Title (Label)
    // ###############################
    const ENG::Vector2 titleSize{600.0f, 120.0f};
    auto* title = static_cast<ENG::Label*>(
      m_pool.Get(m_pool.Add(std::make_unique<ENG::Label>("Title", titleSize))));
    title->SetFont(*font);
    title->SetText("Project AK");
    title->SetFontSize(72);
    title->SetColorText(ENG::Color::Black);
    title->SetBackgroundColor(ENG::Color::White);
    title->SetPosition({cx - titleSize.x * 0.5f, screen.y * 0.15f});
    title->SetTextAlign(ENG::AlignText::TEXT_ALIGN_CENTER);   // after SetPosition: it uses it
    title->SetLayer(LAYER_UI);

    // ###############################
    // Name field (TextBox)
    // ###############################
    const ENG::Vector2 boxSize{400.0f, 60.0f};
    auto* nameBox = static_cast<ENG::TextBox*>(m_pool.Get(m_pool.Add(std::make_unique<ENG::TextBox>("NameBox", "Ingresa nombre", boxSize))));
    nameBox->SetFont(*font);
    nameBox->SetFontSize(28);
    nameBox->SetTextColor(ENG::Color::Black);   // the placeholder is gray by default
    nameBox->SetMaxLength(48);
    nameBox->SetOnSubmit([](const std::string& name)
    {
      LOG_INFO(" | << MainMenu: player name '" + name + "'");
    });
    nameBox->SetPosition({cx - boxSize.x * 0.5f, screen.y * 0.40f});
    nameBox->SetLayer(LAYER_UI);

    // ###############################
    // Buttons
    // ###############################
    const float buttonsY = screen.y * 0.40f + boxSize.y + 2.0f * BUTTON_GAP;
    auto addButton = [&](const std::string& name, const std::string& text, float y, ENG::Button::ButtonCallback callback, std::any data)
    {
      auto* button = static_cast<ENG::Button*>(
        m_pool.Get(m_pool.Add(std::make_unique<ENG::Button>(name, BUTTON_SIZE))));
      button->SetPosition({cx - BUTTON_SIZE.x * 0.5f, y});
      button->SetFont(*font);
      button->SetText(text);
      button->SetTextSize(28);
      button->SetTextColor(ENG::Color::Black);
      button->SetFunction(std::move(callback));
      button->SetData(std::move(data));
      button->SetLayer(LAYER_UI);
      button->SetStyle(ButtonStyle());
    };

    const float buttonStep = BUTTON_SIZE.y + BUTTON_GAP;
    addButton("PlayButton", "Jugar", buttonsY, ChangeSceneButton, std::string("GameScene"));
    addButton("OptionsButton", "Opciones", buttonsY + buttonStep, [this](std::any) { ShowOptions(true); }, {});
    addButton("QuitButton", "Salir", buttonsY + 2.0f * buttonStep, QuitGameButton, {});

    // ###############################
    // Version (anchored to the real window corner, not to the 16:9 canvas)
    // ###############################
    auto* version = static_cast<ENG::Label*>(
      m_pool.Get(m_pool.Add(std::make_unique<ENG::Label>("Version", ENG::Vector2{240.0f, 40.0f}))));
    version->SetFont(*font);
    version->SetText("Alpha 0.07c");
    version->SetFontSize(24);
    version->SetColorText(ENG::Color::Black);
    version->SetTextAlign(ENG::AlignText::TEXT_ALIGN_DOWNR);
    version->SetAnchor(ENG::Anchor::BottomRight, {-20.0f, -20.0f});
    MakeTextOnly(*version);

    // ###############################
    // Options (Panel, hidden until "Opciones")
    // ###############################
    m_optionsId = CreateOptionsPanel(*font);

    m_isInit = true;
  }

  void MainMenu::Destroy(void)
  {
    m_pool.Clear();
    m_optionsId = ENG::NULL_ID;
    m_isInit    = false;
  }

  void MainMenu::Inputs(float dt)
  {
    (void)dt;
    // buttons and text box take their clicks
    ENG::DispatchPointer(m_pool);
  }

  void MainMenu::Update(float dt)
  {
    ENG::UpdateObjects(m_pool, dt);
  }

  void MainMenu::UpdateFixed(float dt)
  {
    (void)dt;
  }

  void MainMenu::Render(ENG::Batch& b)
  {
    ENG::RenderObjects(m_pool, b);

    ENG::Drawer::DrawCircle({100.f,100.f}, 80.f, ENG::Color::Blue, 64);
  }

  /// Own methods of the scene
  
  ENG::ObjectID MainMenu::CreateOptionsPanel(ENG::Font& font)
  {
    const ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Panel>("Options", OPTIONS_SIZE));
    auto* panel = static_cast<ENG::Panel*>(m_pool.Get(id));
    panel->SetAnchor(ENG::Anchor::Center);   // centered on the window, whatever its size
    panel->SetPadding(OPTIONS_PADDING);
    panel->SetBackgroundColor(ENG::Color(0.92f, 0.92f, 0.95f, 1.0f));
    panel->SetOutlineColor(ENG::Color::Black);
    panel->SetLayer(LAYER_UI + 1);           // above the menu: it covers the buttons below
    panel->SetVisible(false);

    const float contentW = OPTIONS_SIZE.x - 2.0f * OPTIONS_PADDING;

    // Title
    auto* title = panel->AddChild(std::make_unique<ENG::Label>("OptionsTitle", ENG::Vector2{contentW, 50.0f}));
    title->SetFont(font);
    title->SetText("Opciones");
    title->SetFontSize(40);
    title->SetTextAlign(ENG::AlignText::TEXT_ALIGN_CENTER);
    title->SetAnchor(ENG::Anchor::Top);
    MakeTextOnly(*title);

    // Fullscreen (Checkbox)
    auto* fullscreen = panel->AddChild(std::make_unique<ENG::Checkbox>("Fullscreen", ENG::Vector2{contentW, 40.0f}));
    fullscreen->SetFont(font);
    fullscreen->SetText("Pantalla completa");
    fullscreen->SetTextSize(28);
    fullscreen->SetStyle(ButtonStyle());
    fullscreen->SetChecked(ENG::Render::Get().GetFullscreen());
    fullscreen->SetOnChange([](bool on) { ENG::Render::Get().SetFullscreen(on); });
    fullscreen->SetAnchor(ENG::Anchor::TopLeft, {0.0f, 80.0f});

    // Volumes (Label + Slider): each one starts from the manager's master volume
    // and changes it while dragging (the Engine keeps it in eng.json). The callbacks
    // keep the Label: both are children of the same panel, so it lives as long as the Slider.
    using SetVolume = std::function<void(float)>;
    auto addVolume = [&](const std::string& name, const std::string& text, float y, float volume,
                         SetVolume setVolume)
    {
      auto* label = panel->AddChild(std::make_unique<ENG::Label>(name + "Label", ENG::Vector2{contentW, 36.0f}));
      label->SetFont(font);
      label->SetFontSize(28);
      label->SetText(text + ": " + std::to_string(static_cast<int>(volume)));
      label->SetTextAlign(ENG::AlignText::TEXT_ALIGN_UPL);
      label->SetAnchor(ENG::Anchor::TopLeft, {0.0f, y});
      MakeTextOnly(*label);

      auto* slider = panel->AddChild(std::make_unique<ENG::Slider>(name, ENG::Vector2{contentW, 28.0f}, 0.0f, 100.0f));
      slider->SetStep(5.0f);
      slider->SetValue(volume);
      ENG::WidgetStyle trackStyle   = ButtonStyle();   // hover / outline colors of the menu
      trackStyle.m_background       = ENG::Color(0.7f, 0.7f, 0.7f, 1.0f);
      trackStyle.m_backgroundHover  = trackStyle.m_background;
      trackStyle.m_outline          = ENG::Color::Black;
      trackStyle.m_outlineThickness = 1.0f;
      slider->SetStyle(trackStyle);
      slider->SetAnchor(ENG::Anchor::TopLeft, {0.0f, y + 44.0f});
      slider->SetOnChange([label, text, setVolume = std::move(setVolume)](float value)
      {
        label->SetText(text + ": " + std::to_string(static_cast<int>(value)));
        setVolume(value);
      });
    };
    auto& music = ENG::Services::Music();
    auto& sfx   = ENG::Services::SFX();
    addVolume("Music", "Música", 150.0f, music.GetMasterVolume(),
              [&music](float v) { music.SetMasterVolume(v); });
    addVolume("Effects", "Efectos", 240.0f, sfx.GetMasterVolume(),
              [&sfx](float v) { sfx.SetMasterVolume(v); });

    // Close
    auto* close = panel->AddChild(std::make_unique<ENG::Button>("OptionsClose", BUTTON_SIZE));
    close->SetFont(font);
    close->SetText("Cerrar");
    close->SetTextSize(28);
    close->SetTextColor(ENG::Color::Black);
    close->SetStyle(ButtonStyle());
    close->SetFunction([this](std::any) { ShowOptions(false); });
    close->SetAnchor(ENG::Anchor::Bottom);

    return id;
  }

  void MainMenu::ShowOptions(bool show)
  {
    if (ENG::Object* panel = m_pool.Get(m_optionsId))
      panel->SetVisible(show);
  }
}
