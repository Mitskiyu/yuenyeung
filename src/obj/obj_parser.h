#ifndef YUENYEUNG_OBJ_PARSER_H
#define YUENYEUNG_OBJ_PARSER_H

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_math.h"

#include <string_view>

namespace obj {

struct mesh {
  v3f32 *vertices;
  u32   *indices;
  u32    vertex_count;
  u32    index_count;
};

mesh parse(mem_arena *arena, std::string_view str);
} // namespace obj

#endif
