// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
// | -------------------------------
#include <memory>
#include <string>
#include <vector>
// | -------------------------------

using namespace ENG;

namespace
{
  /// @brief Object that writes its lifecycle calls to a shared log.
  class Probe : public Object
  {
    public:
      Probe(std::string name, std::vector<std::string>& log) : Object(name), m_log(log) {}
      void OnStart(void) override   { m_log.push_back("start " + GetName()); }
      void OnDestroy(void) override { m_log.push_back("destroy " + GetName()); }
    private:
      std::vector<std::string>& m_log;
  };

  ObjectID AddAt(ObjectPool& p, float y, uint8_t layer, float boxH)
  {
    const ObjectID id = p.Add(std::make_unique<Object>("o"));
    Object* o = p.Get(id);
    o->SetLayer(layer);
    o->AddComponent<IBoundingBox>(Vector2{10, boxH});
    o->SetPosition({0, y});
    o->UpdateRenderPosition();
    return id;
  }
}

TEST_CASE("ObjectPool: adds and removes wait for PushObjects")
{
  std::vector<std::string> log;
  ObjectPool p;
  const ObjectID a = p.Add(std::make_unique<Probe>("a", log));
  CHECK(p.Get(a) != nullptr);   // found right after Add, for setup
  CHECK(log.empty());           // but not started yet
  p.PushObjects();
  CHECK(log == std::vector<std::string>{"start a"});

  p.Remove(a);
  CHECK(p.Get(a) == nullptr);
  CHECK(log.size() == 1);       // OnDestroy waits for the push
  p.PushObjects();
  CHECK(log.back() == "destroy a");
}

TEST_CASE("ObjectPool: Clear keeps the ID counter")
{
  std::vector<std::string> log;
  ObjectPool p;
  const ObjectID a = p.Add(std::make_unique<Probe>("a", log));
  p.PushObjects();
  p.Clear();
  CHECK(log.back() == "destroy a");
  const ObjectID b = p.Add(std::make_unique<Probe>("b", log));
  CHECK(b != a);                // an old ID never points to a new object
}

TEST_CASE("ObjectPool: LayerSort::Y orders a layer by the feet")
{
  ObjectPool p;
  p.SetLayerSort(10, LayerSort::Y);
  const ObjectID a = AddAt(p, 100, 10, 10);   // feet 110
  const ObjectID b = AddAt(p, 50, 10, 10);    // feet 60
  const ObjectID c = AddAt(p, 80, 10, 40);    // feet 120 (tall)
  const ObjectID d = AddAt(p, 0, 5, 10);      // lower layer
  const ObjectID e = AddAt(p, 500, 20, 10);   // layer 20: by ID, not by Y
  const ObjectID f = AddAt(p, 10, 20, 10);
  p.PushObjects();

  auto q = p.Sort();
  REQUIRE(q.size() == 6);
  CHECK(q[0].m_id == d);
  CHECK(q[1].m_id == b);
  CHECK(q[2].m_id == a);
  CHECK(q[3].m_id == c);
  CHECK(q[4].m_id == e);
  CHECK(q[5].m_id == f);

  SUBCASE("moving re-sorts without a rebuild")
  {
    p.Get(b)->SetPosition({0, 300});
    p.Get(b)->UpdateRenderPosition();
    q = p.Sort();
    CHECK(q[1].m_id == a);
    CHECK(q[2].m_id == c);
    CHECK(q[3].m_id == b);
  }
  SUBCASE("a sort pivot overrides the box")
  {
    p.Get(a)->SetSortPivot(500);
    q = p.Sort();
    CHECK(q[3].m_id == a);
    p.Get(a)->ResetSortPivot();
    q = p.Sort();
    CHECK(q[2].m_id == a);
  }
}
