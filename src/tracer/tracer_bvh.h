#ifndef YUENYEUNG_TRACER_BVH_H
#define YUENYEUNG_TRACER_BVH_H

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_math.h"
#include "tracer/tracer_geom.h"

#include <optional>
#include <utility>

namespace pt {

struct bvh_node {
  aabb box;
  u32  left, right;
  u32  first_prim;
  u32  prim_count;
};

struct bvh {
  bvh_node *nodes{};
  u32       nodes_used{};
};

inline void bvh_node_update_bounds(bvh_node &node, const triangle *tris) {
  node.box = aabb::empty;
  for (u32 i = 0; i < node.prim_count; i++)
    for (const v3f32 &v : tris[node.first_prim + i].v)
      aabb_grow(node.box, v);
}

inline void bvh_subdivide(bvh &tree, triangle *tris, u32 node_idx) {
  bvh_node &node = tree.nodes[node_idx];
  if (node.prim_count <= 2)
    return;

  aabb cbox = aabb::empty;
  for (u32 k = 0; k < node.prim_count; k++)
    aabb_grow(cbox, centroid(tris[node.first_prim + k]));

  v3f32 extent = cbox.max - cbox.min;
  u32   axis   = max_axis(extent);
  f32   split  = cbox.min[axis] + extent[axis] / 2;

  i64 i = node.first_prim, j = i + node.prim_count - 1;
  while (i <= j) {
    if (centroid(tris[i])[axis] < split)
      i++;
    else
      std::swap(tris[i], tris[j--]);
  }

  u32 left_count = static_cast<u32>(i - node.first_prim);
  if (left_count == 0 || left_count == node.prim_count)
    return;

  u32 left_idx  = tree.nodes_used++;
  u32 right_idx = tree.nodes_used++;

  bvh_node &left  = tree.nodes[left_idx];
  left.first_prim = node.first_prim;
  left.prim_count = left_count;

  bvh_node &right  = tree.nodes[right_idx];
  right.first_prim = static_cast<u32>(i);
  right.prim_count = node.prim_count - left_count;

  node.left       = left_idx;
  node.right      = right_idx;
  node.prim_count = 0;

  bvh_node_update_bounds(tree.nodes[left_idx], tris);
  bvh_node_update_bounds(tree.nodes[right_idx], tris);

  bvh_subdivide(tree, tris, left_idx);
  bvh_subdivide(tree, tris, right_idx);
}

inline bvh bvh_build(mem_arena *arena, triangle *tris, u32 tr_count) {
  if (tr_count == 0)
    return {};

  bvh_node *nodes = arena_push_array<bvh_node>(arena, 2 * tr_count - 1);
  bvh       tree{nodes, 1};

  bvh_node &root = tree.nodes[0];
  root.left = root.right = 0;
  root.first_prim        = 0;
  root.prim_count        = tr_count;

  bvh_node_update_bounds(root, tris);
  bvh_subdivide(tree, tris, 0);

  return tree;
}

inline void bvh_raycast(const bvh &tree, const triangle *tris, u32 node_idx,
                        ray r, f32 t_min, std::optional<hit> &best,
                        f32 &closest) {
  const bvh_node &node = tree.nodes[node_idx];
  if (!aabb_hit(node.box, r, {t_min, closest}))
    return;

  if (node.prim_count > 0) {
    for (u32 i = 0; i < node.prim_count; i++) {
      if (auto h = isect(tris[node.first_prim + i], r, {t_min, closest})) {
        best    = h;
        closest = h->t;
      }
    }
    return;
  }

  bvh_raycast(tree, tris, node.left, r, t_min, best, closest);
  bvh_raycast(tree, tris, node.right, r, t_min, best, closest);
}
} // namespace pt

#endif
