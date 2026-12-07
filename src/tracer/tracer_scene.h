#ifndef YUENYEUNG_TRACER_SCENE_H
#define YUENYEUNG_TRACER_SCENE_H

#include "base/base_core.h"
#include "base/base_math.h"
#include "tracer/tracer_geom.h"
#include "tracer/tracer_material.h"

#include <cassert>
#include <limits>
#include <optional>
#include <vector>

namespace pt {

struct scene {
  std::vector<sphere>   spheres;
  std::vector<triangle> triangles;
  std::vector<material> materials;
};

inline u16 scene_add_material(scene &s, material mat) {
  assert(s.materials.size() <= std::numeric_limits<u16>::max());
  s.materials.push_back(mat);
  return static_cast<u16>(s.materials.size() - 1);
}

inline void scene_add_sphere(scene &s, v3f32 center, f32 radius, u16 mat_idx) {
  s.spheres.push_back({center, radius, mat_idx});
}

inline void scene_add_triangle(scene &s, v3f32 a, v3f32 b, v3f32 c,
                               u16 mat_idx) {
  s.triangles.push_back({{a, b, c}, mat_idx});
}

inline std::optional<hit> scene_raycast(const scene &s, ray r,
                                        interval t_range) {
  std::optional<hit> best    = std::nullopt;
  f32                closest = t_range.max;

  for (auto sph : s.spheres) {
    if (auto h = isect(sph, r, {t_range.min, closest})) {
      best    = h;
      closest = h->t;
    }
  }

  for (const auto &tr : s.triangles) {
    if (auto h = isect(tr, r, {t_range.min, closest})) {
      best    = h;
      closest = h->t;
    }
  }

  return best;
}
} // namespace pt

#endif
