// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Render/Batching/LayerAllocator.hpp"
// | -------------------------------

TEST_CASE("LayerAllocator: hands out the lowest free layer and reuses freed ones")
{
  ENG::LayerAllocator layers;
  layers.Reset(4);
  CHECK(layers.GetMaxLayers() == 4);
  CHECK(layers.GetUsedCount() == 0);
  CHECK(layers.GetLayerEnd() == 0);

  CHECK(layers.Allocate() == 0);
  CHECK(layers.Allocate() == 1);
  CHECK(layers.Allocate() == 2);
  CHECK(layers.GetUsedCount() == 3);
  CHECK(layers.GetLayerEnd() == 3);

  // A hole in the middle is filled before a new layer is opened.
  CHECK(layers.Free(1));
  CHECK_FALSE(layers.IsUsed(1));
  CHECK(layers.GetUsedCount() == 2);
  CHECK(layers.GetLayerEnd() == 3);
  CHECK(layers.Allocate() == 1);
  CHECK(layers.Allocate() == 3);

  // Full: nothing is taken.
  CHECK(layers.Allocate() == -1);
  CHECK(layers.GetUsedCount() == 4);

  // The last one freed lowers the end; the holes below stay free.
  CHECK(layers.Free(3));
  CHECK(layers.Free(2));
  CHECK(layers.GetLayerEnd() == 2);
}

TEST_CASE("LayerAllocator: bad frees change nothing; Reset frees everything")
{
  ENG::LayerAllocator layers;
  CHECK(layers.Allocate() == -1);   // no layers before Reset

  layers.Reset(16);
  for (int i = 0; i < 16; ++i)
    CHECK(layers.Allocate() == i);
  CHECK(layers.Allocate() == -1);

  CHECK(layers.Free(5));
  CHECK_FALSE(layers.Free(5));      // already free
  CHECK_FALSE(layers.Free(-1));
  CHECK_FALSE(layers.Free(16));
  CHECK_FALSE(layers.IsUsed(99));
  CHECK(layers.GetUsedCount() == 15);

  // Loading and unloading levels many times never runs out (the old counter did).
  for (int round = 0; round < 100; ++round)
  {
    const int layer = layers.Allocate();
    CHECK(layer == 5);
    CHECK(layers.Free(layer));
  }

  layers.Reset(2);
  CHECK(layers.GetUsedCount() == 0);
  CHECK(layers.GetLayerEnd() == 0);
  CHECK(layers.Allocate() == 0);
}
