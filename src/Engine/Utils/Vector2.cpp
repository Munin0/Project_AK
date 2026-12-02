// | -------------------------------
#include "Vector2.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
// | -------------------------------

namespace ENG
{
  void to_json(nlohmann::json& j, const Vector2& v)
  {
    j = nlohmann::json{{"x", v.x}, {"y", v.y}};
  }

  void from_json(const nlohmann::json& j, Vector2& v)
  {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
  }
}
