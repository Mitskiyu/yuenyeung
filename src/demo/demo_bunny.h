#ifndef YUENYEUNG_DEMO_BUNNY_H
#define YUENYEUNG_DEMO_BUNNY_H

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_file.h"
#include "base/base_math.h"
#include "demo/demo_setup.h"
#include "obj/obj_parser.h"
#include "tracer/tracer_material.h"
#include "tracer/tracer_scene.h"

#include <string_view>

namespace demo {

inline setup bunny() {
  setup s;

  mem_arena       *file_arena = arena_alloc(GiB(1), KiB(64));
  std::string_view text = os_file_read(file_arena, "assets/stanford-bunny.obj");
  obj::mesh        mesh = obj::parse(text);
  arena_release(file_arena);

  u16 matte_pink = pt::scene_add_material(
      s.world, pt::material_make_matte({0.95f, 0.55f, 0.65f}));
  u16 matte_gray = pt::scene_add_material(
      s.world, pt::material_make_matte({0.5f, 0.5f, 0.5f}));

  v3f32 a{-10, 0.02f, -10};
  v3f32 b{-10, 0.02f, 10};
  v3f32 c{10, 0.02f, 10};
  v3f32 d{10, 0.02f, -10};
  pt::scene_add_triangle(s.world, a, b, c, matte_gray);
  pt::scene_add_triangle(s.world, a, c, d, matte_gray);

  for (usize i = 0; i < mesh.indices.size(); i += 3) {
    pt::scene_add_triangle(s.world, mesh.vertices[mesh.indices[i]],
                           mesh.vertices[mesh.indices[i + 1]],
                           mesh.vertices[mesh.indices[i + 2]], matte_pink);
  }

  s.desc = {
      .center      = {0, 1, 4},
      .target      = {-0.15f, 0.83f, 0.07f},
      .up          = {0, 1, 0},
      .vfov        = 30,
      .focus_dist  = 4,
      .defocus_ang = 0,
  };

  return s;
}
} // namespace demo

#endif
