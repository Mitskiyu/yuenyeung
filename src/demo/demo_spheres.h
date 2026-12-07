#ifndef YUENYEUNG_DEMO_SPHERES_H
#define YUENYEUNG_DEMO_SPHERES_H

#include "base/base_core.h"
#include "base/base_math.h"
#include "base/base_random.h"
#include "demo/demo_setup.h"
#include "tracer/tracer_material.h"
#include "tracer/tracer_scene.h"

namespace demo {

inline setup spheres() {
  setup s;

  u16 matte_gray = pt::scene_add_material(
      s.world, pt::material_make_matte({0.5f, 0.5f, 0.5f}));
  u16 dielectric_glass =
      pt::scene_add_material(s.world, pt::material_make_dielectric(1.5f));

  pt::scene_add_sphere(s.world, {0, -1000, 0}, 1000, matte_gray);

  for (i32 a = -11; a < 11; a++) {
    for (i32 b = -11; b < 11; b++) {
      f32   choose_mat = rand_f32();
      v3f32 center     = {a + 0.9f * rand_f32(), 0.2f, b + 0.9f * rand_f32()};

      if (len(center - v3f32{4, 0.2f, 0}) <= 0.9f)
        continue;

      if (choose_mat < 0.8f) {
        v3f32 albedo = rand_v3f32(0, 1) * rand_v3f32(0, 1);
        u16   idx =
            pt::scene_add_material(s.world, pt::material_make_matte(albedo));
        pt::scene_add_sphere(s.world, center, 0.2f, idx);
      } else if (choose_mat < 0.95f) {
        v3f32 albedo = rand_v3f32(0.5f, 1);
        f32   fuzz   = rand_f32(0, 0.5f);
        u16   idx    = pt::scene_add_material(s.world,
                                              pt::material_make_metal(albedo, fuzz));
        pt::scene_add_sphere(s.world, center, 0.2f, idx);
      } else {
        pt::scene_add_sphere(s.world, center, 0.2f, dielectric_glass);
      }
    }
  }

  u16 matte_brown = pt::scene_add_material(
      s.world, pt::material_make_matte({0.4f, 0.2f, 0.1f}));
  u16 metal_bronze = pt::scene_add_material(
      s.world, pt::material_make_metal({0.7f, 0.6f, 0.5f}, 0));

  pt::scene_add_sphere(s.world, {0, 1, 0}, 1, dielectric_glass);
  pt::scene_add_sphere(s.world, {-4, 1, 0}, 1, matte_brown);
  pt::scene_add_sphere(s.world, {4, 1, 0}, 1, metal_bronze);

  s.desc = {
      .center      = {13, 2, 3},
      .target      = {0, 0, 0},
      .up          = {0, 1, 0},
      .vfov        = 20,
      .focus_dist  = 10,
      .defocus_ang = 0.6f,
  };

  return s;
}
} // namespace demo

#endif
