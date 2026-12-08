#include "tracer/tracer_render.h"

#include "base/base_core.h"
#include "base/base_math.h"
#include "base/base_random.h"
#include "tracer/tracer_geom.h"
#include "tracer/tracer_material.h"
#include "tracer/tracer_scene.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <print>
#include <vector>

namespace pt {

static v3f32 sample_sq() {
  return v3f32{rand_f32() - 0.5f, rand_f32() - 0.5f, 0};
}

static v3f32 sample_defocus_disk(const camera &cam) {
  v3f32 p = rand_v3f32_in_disk_unit();
  return cam.center + (p.x * cam.defocus_disk_x) + (p.y * cam.defocus_disk_y);
}

static ray camera_ray(const camera &cam, i32 x, i32 y) {
  v3f32 offset    = sample_sq();
  v3f32 px_sample = cam.px_origin + (x + offset.x) * cam.px_dt_x +
                    (y + offset.y) * cam.px_dt_y;

  v3f32 ray_origin =
      (cam.defocus_ang <= 0) ? cam.center : sample_defocus_disk(cam);
  v3f32 ray_dir = px_sample - ray_origin;
  return ray{ray_origin, ray_dir};
}

static v3f32 ray_color(const scene &world, ray r, i32 depth) {
  if (depth <= 0)
    return {0, 0, 0};

  constexpr f32 t_min = 0.001f;
  if (auto h = scene_raycast(world, r, {t_min, inf})) {
    material mat = world.materials[h->mat_idx];
    if (auto b = scatter(mat, r.dir, h->normal, h->outside))
      return b->atten * ray_color(world, ray{h->p, b->dir}, depth - 1);

    return {0, 0, 0};
  }

  v3f32 unit_dir = unit(r.dir);
  f32   t        = 0.5f * (unit_dir.y + 1);

  return (1 - t) * v3f32{1, 1, 1} + t * v3f32{0.5f, 0.7f, 1};
}

camera camera_make(const camera_desc &desc, i32 img_width, f32 aspect_ratio) {
  i32 img_height = static_cast<i32>(img_width / aspect_ratio);
  img_height     = (img_height < 1) ? 1 : img_height;

  f32 theta     = deg_to_rad(desc.vfov);
  f32 h         = std::tan(theta / 2);
  f32 vp_height = 2 * h * desc.focus_dist;
  f32 vp_width  = vp_height * img_width / img_height;

  v3f32 w = unit(desc.center - desc.target);
  v3f32 u = unit(cross(desc.up, w));
  v3f32 v = cross(w, u);

  v3f32 vp_x = vp_width * u;
  v3f32 vp_y = vp_height * -v;

  v3f32 px_dt_x = vp_x / static_cast<f32>(img_width);
  v3f32 px_dt_y = vp_y / static_cast<f32>(img_height);

  v3f32 vp_ul     = desc.center - (desc.focus_dist * w) - vp_x / 2 - vp_y / 2;
  v3f32 px_origin = vp_ul + 0.5f * (px_dt_x + px_dt_y);

  f32 defocus_rad =
      desc.focus_dist * std::tan(deg_to_rad(desc.defocus_ang / 2));

  return camera{
      .img_width      = img_width,
      .img_height     = img_height,
      .center         = desc.center,
      .px_origin      = px_origin,
      .px_dt_x        = px_dt_x,
      .px_dt_y        = px_dt_y,
      .defocus_ang    = desc.defocus_ang,
      .defocus_disk_x = u * defocus_rad,
      .defocus_disk_y = v * defocus_rad,
  };
}

std::vector<v3f32> render(const scene &world, const camera &cam,
                          render_desc desc) {
  assert(world.triangle_count == 0 || world.tree.nodes_used > 0);
  std::vector<v3f32> pixels(cam.img_width * cam.img_height);

  f32 px_samples_scale = 1.0f / desc.samples_per_px;
  for (i32 y{}; y < cam.img_height; y++) {
    std::print(stderr, "\rScanlines remaining: {} ", cam.img_height - y);

    for (i32 x{}; x < cam.img_width; x++) {
      v3f32 px_color{0, 0, 0};
      for (i32 sample{}; sample < desc.samples_per_px; sample++) {
        ray r = camera_ray(cam, x, y);
        px_color += ray_color(world, r, desc.max_depth);
      }

      pixels[y * cam.img_width + x] = px_samples_scale * px_color;
    }
  }

  std::println(stderr, "\rDone                       ");
  return pixels;
}
} // namespace pt
