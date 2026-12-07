#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_math.h"
#include "base/base_time.h"
#include "demo/demo_bunny.h"
#include "demo/demo_setup.h"
#include "tracer/tracer_color.h"
#include "tracer/tracer_render.h"

#include "obj/obj_parser.cpp"
#include "tracer/tracer_render.cpp"
#if defined(_WIN32)
#include "os/win32/win32_base.cpp"
#elif defined(__APPLE__)
#include "os/macos/macos_base.cpp"
#endif

#include <cstdio>
#include <print>
#include <vector>

int main() {
  scratch_init(GiB(1), KiB(64));
  mem_arena *perm_arena = arena_alloc(GiB(1), KiB(64));

  demo::setup     demo_setup = demo::bunny(perm_arena);
  pt::render_desc r_desc{
      .aspect_ratio   = 16.0f / 9.0f,
      .img_width      = 1200,
      .max_depth      = 50,
      .samples_per_px = 100,
  };

  pt::camera cam =
      pt::camera_make(demo_setup.desc, r_desc.img_width, r_desc.aspect_ratio);

  u64 before = os_time_now_us();

  std::vector<v3f32> pixels = pt::render(demo_setup.world, cam, r_desc);

  f64 total = static_cast<f64>(os_time_now_us() - before) / 1e6;
  std::println(stderr, "{:.3f}s", total);

  pt::ppm_write(pixels, cam.img_width, cam.img_height);
}
