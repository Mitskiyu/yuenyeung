#ifndef YUENYEUNG_TRACER_GEOM_H
#define YUENYEUNG_TRACER_GEOM_H

#include "base/base_core.h"
#include "base/base_math.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace pt {

struct ray {
  v3f32 origin;
  v3f32 dir;
};

struct hit {
  v3f32 normal;
  v3f32 p;
  f32   t;
  u16   mat_idx;
  bool  outside;
};

inline v3f32 at(ray r, f32 t) {
  return r.origin + t * r.dir;
}

struct aabb {
  v3f32 min, max;

  static const aabb empty;
};

inline constexpr aabb aabb::empty = aabb{{inf, inf, inf}, {-inf, -inf, -inf}};

inline bool aabb_hit(aabb box, ray r, interval t_range) {
  f32 t_enter = t_range.min;
  f32 t_exit  = t_range.max;

  for (u32 a{}; a < 3; a++) {
    f32 t_at_min = (box.min[a] - r.origin[a]) / r.dir[a];
    f32 t_at_max = (box.max[a] - r.origin[a]) / r.dir[a];
    t_enter      = std::max(t_enter, std::min(t_at_min, t_at_max));
    t_exit       = std::min(t_exit, std::max(t_at_min, t_at_max));
  }

  return t_enter <= t_exit;
}

inline void aabb_grow(aabb &box, v3f32 p) {
  box.min = min(box.min, p);
  box.max = max(box.max, p);
}

struct sphere {
  v3f32 center;
  f32   radius;
  u16   mat_idx;
};

inline std::optional<hit> isect(sphere s, ray r, interval t_range) {
  v3f32 oc = s.center - r.origin;
  f32   a  = lensq(r.dir);
  f32   h  = dot(r.dir, oc);
  f32   c  = lensq(oc) - s.radius * s.radius;
  f32   d  = h * h - a * c;

  if (d < 0)
    return std::nullopt;

  f32 sqrtd = std::sqrt(d);
  f32 root  = (h - sqrtd) / a;
  if (!surrounds(t_range, root)) {
    root = (h + sqrtd) / a;

    if (!surrounds(t_range, root))
      return std::nullopt;
  }

  v3f32 p       = at(r, root);
  v3f32 outward = (p - s.center) / s.radius;
  bool  outside = dot(r.dir, outward) < 0;

  return hit{.normal  = outside ? outward : -outward,
             .p       = p,
             .t       = root,
             .mat_idx = s.mat_idx,
             .outside = outside};
}

struct triangle {
  v3f32 v[3];
  u16   mat_idx;
};

inline v3f32 centroid(const triangle &tr) {
  return (tr.v[0] + tr.v[1] + tr.v[2]) * (1.0f / 3.0f);
}

inline std::optional<hit> isect(const triangle &tr, ray r, interval t_range) {
  v3f32 edge_u = tr.v[1] - tr.v[0];
  v3f32 edge_v = tr.v[2] - tr.v[0];

  v3f32 dir_cross_v = cross(r.dir, edge_v);
  f32   det         = dot(edge_u, dir_cross_v);

  constexpr f32 threshold = std::numeric_limits<f32>::epsilon();
  if (std::abs(det) < threshold)
    return std::nullopt;

  f32   inv_det    = 1 / det;
  v3f32 rel_origin = r.origin - tr.v[0];

  f32 u = inv_det * dot(rel_origin, dir_cross_v);
  if (u < -threshold || u > 1 + threshold)
    return std::nullopt;

  v3f32 rel_cross_u = cross(rel_origin, edge_u);
  f32   v           = inv_det * dot(r.dir, rel_cross_u);
  if (v < -threshold || u + v - 1 > threshold)
    return std::nullopt;

  f32 t = inv_det * dot(edge_v, rel_cross_u);
  if (!surrounds(t_range, t))
    return std::nullopt;

  v3f32 outward = unit(cross(edge_u, edge_v));
  bool  outside = dot(r.dir, outward) < 0;

  return hit{.normal  = outside ? outward : -outward,
             .p       = at(r, t),
             .t       = t,
             .mat_idx = tr.mat_idx,
             .outside = outside};
}
} // namespace pt

#endif
