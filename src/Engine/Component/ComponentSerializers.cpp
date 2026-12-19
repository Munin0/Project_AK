// | -------------------------------
#include "ComponentSerializers.hpp"
// | -------------------------------

namespace ENG
{
  // | The registries live here, once: a function-local static in the header would be
  // | duplicated per module (engine library / game) when the engine is a shared library.
  std::vector<ComponentSerializer>& ComponentSerializers::List()
  {
    static std::vector<ComponentSerializer> list;
    return list;
  }

  std::unordered_set<std::type_index>& ComponentSerializers::Ignored()
  {
    static std::unordered_set<std::type_index> ignored;
    return ignored;
  }
}
