// | ------------------------------------ |
#include "Bezier.hpp"
// | ------------------------------------ |

namespace ENG
{

  void Bezier::AddPath(const CubicBezier& cb)
  {
    m_countElements++;
    m_pathing.emplace_back(cb, m_countElements);
  }

  void Bezier::PopLast(void)
  {
    if (this->m_pathing.empty())
      return;
    this->m_pathing.pop_back();
  }
  
  void Bezier::Draw(void) const
  {
    
  }
}
