// | -------------------------------
#include "Camera2D.hpp"
// | -------------------------------
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace ENG
{
  // Every live camera is listed for the debug UI (empty calls without AK_DEBUG_UI).
  Camera2D::Camera2D(float viewportWidth, float viewportHeight)
    : m_position(0.0f, 0.0f), m_viewportSize(viewportWidth, viewportHeight), m_zoom(1.0f), m_rotation(0.0f)
  {
    DebugView::AddCamera(this);
  }

  Camera2D::Camera2D(const Vector2& viewportSize)
    : m_position(0.0f, 0.0f), m_viewportSize(viewportSize), m_zoom(1.0f), m_rotation(0.0f)
  {
    DebugView::AddCamera(this);
  }

  Camera2D::Camera2D(const Camera2D& other)
    : m_position(other.m_position), m_viewportSize(other.m_viewportSize), m_zoom(other.m_zoom),
      m_rotation(other.m_rotation), m_clamp(other.m_clamp), m_deadZone(other.m_deadZone),
      m_name(other.m_name)
  {
    DebugView::AddCamera(this);
  }

  Camera2D::~Camera2D()
  {
    DebugView::RemoveCamera(this);
  }
}
