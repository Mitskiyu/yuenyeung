#ifndef YUENYEUNG_TRACER_SCENE_H
#define YUENYEUNG_TRACER_SCENE_H

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_math.h"
#include "tracer/tracer_geom.h"
#include "tracer/tracer_material.h"

#include <cassert>
#include <limits>
#include <optional>

namespace pt {

struct scene {
  sphere   *spheres;
  triangle *triangles;
  material *materials;

  u32 sphere_count{}, sphere_cap{};
  u32 triangle_count{}, triangle_cap{};
  u32 material_count{}, material_cap{};
};

inline u16 scene_add_material(scene &s, material mat) {
  assert(s.material_count <= std::numeric_limits<u16>::max());
  assert(s.material_count < s.material_cap);
  s.materials[s.material_count++] = mat;
  return static_cast<u16>(s.material_count - 1);
}

inline void scene_add_sphere(scene &s, v3f32 center, f32 radius, u16 mat_idx) {
  assert(s.sphere_count < s.sphere_cap);
  s.spheres[s.sphere_count++] = {center, radius, mat_idx};
}

inline void scene_add_triangle(scene &s, v3f32 a, v3f32 b, v3f32 c,
                               u16 mat_idx) {
  assert(s.triangle_count < s.triangle_cap);
  s.triangles[s.triangle_count++] = {{a, b, c}, mat_idx};
}

inline scene scene_make(mem_arena *arena, u32 sphere_cap, u32 triangle_cap,
                        u32 material_cap) {
  return scene{
      .spheres      = arena_push_array<sphere>(arena, sphere_cap),
      .triangles    = arena_push_array<triangle>(arena, triangle_cap),
      .materials    = arena_push_array<material>(arena, material_cap),
      .sphere_cap   = sphere_cap,
      .triangle_cap = triangle_cap,
      .material_cap = material_cap,
  };
}

inline std::optional<hit> scene_raycast(const scene &s, ray r,
                                        interval t_range) {
  std::optional<hit> best    = std::nullopt;
  f32                closest = t_range.max;

  for (u32 i{}; i < s.sphere_count; i++) {
    if (auto h = isect(s.spheres[i], r, {t_range.min, closest})) {
      best    = h;
      closest = h->t;
    }
  }

  for (u32 i{}; i < s.triangle_count; i++) {
    if (auto h = isect(s.triangles[i], r, {t_range.min, closest})) {
      best    = h;
      closest = h->t;
    }
  }

  return best;
}
} // namespace pt

#endif
