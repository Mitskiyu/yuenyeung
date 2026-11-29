#ifndef YUENYEUNG_OBJ_PARSER_H
#define YUENYEUNG_OBJ_PARSER_H

#include "base/base_math.h"
#include "base/base_types.h"

#include <string_view>
#include <vector>

namespace obj {

struct mesh {
  std::vector<u32>   indices;
  std::vector<v3f32> vertices;
};

mesh parse(std::string_view str);
} // namespace obj

#endif
