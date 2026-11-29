#ifndef YUENYEUNG_DEMO_SETUP_H
#define YUENYEUNG_DEMO_SETUP_H

#include "tracer/tracer_render.h"
#include "tracer/tracer_scene.h"

namespace demo {

struct setup {
  pt::scene       world;
  pt::camera_desc desc;
};
} // namespace demo

#endif
