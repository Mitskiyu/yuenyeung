#ifndef YUENYEUNG_TRACER_RENDER_H
#define YUENYEUNG_TRACER_RENDER_H

#include "base/base_core.h"
#include "base/base_math.h"
#include "tracer/tracer_scene.h"

#include <vector>

namespace pt {

struct render_desc {
  f32 aspect_ratio;
  i32 img_width;
  i32 max_depth;
  i32 samples_per_px;
};

struct camera_desc {
  v3f32 center;
  v3f32 target;
  v3f32 up = {0, 1, 0};

  f32 vfov;

  f32 focus_dist;
  f32 defocus_ang = 0;
};

struct camera {
  i32 img_width;
  i32 img_height;

  v3f32 center;
  v3f32 px_origin;
  v3f32 px_dt_x, px_dt_y;

  f32   defocus_ang;
  v3f32 defocus_disk_x, defocus_disk_y;
};

camera make_camera(const camera_desc &desc, i32 img_width, f32 aspect_ratio);
std::vector<v3f32> render(const scene &world, const camera &cam,
                          render_desc desc);
} // namespace pt

#endif
