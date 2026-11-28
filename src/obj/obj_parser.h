#ifndef YUENYEUNG_OBJ_PARSER_H
#define YUENYEUNG_OBJ_PARSER_H

#include "base/base_log.h"
#include "base/base_math.h"
#include "base/base_types.h"

#include <charconv>
#include <string_view>
#include <system_error>
#include <vector>

namespace obj {

struct mesh {
  std::vector<u32>   indices;
  std::vector<v3f32> vertices;
};

template <typename T> inline T to_number(std::string_view token) {
  T    val{};
  auto begin = token.data();
  auto end   = token.data() + token.size();
  auto res   = std::from_chars(begin, end, val);
  if (res.ec != std::errc{} || res.ptr != end)
    log_fatal("expected number, got '{}'", token);

  return val;
}

inline std::string_view next_split(std::string_view &str,
                                   std::string_view  delims) {
  while (!str.empty()) {
    usize sep   = str.find_first_of(delims);
    auto  token = str.substr(0, sep);

    str.remove_prefix(sep == std::string_view::npos ? token.size()
                                                    : token.size() + 1);

    if (!token.empty())
      return token;
  }

  return {};
}

inline mesh parse(std::string_view str) {
  mesh res{};

  constexpr std::string_view ws = " \t";
  while (!str.empty()) {
    auto line = next_split(str, "\r\n");
    auto kind = next_split(line, ws);
    if (kind == "v") {
      f32   x = to_number<f32>(next_split(line, ws));
      f32   y = to_number<f32>(next_split(line, ws));
      f32   z = to_number<f32>(next_split(line, ws));
      v3f32 pos{x, y, z};

      res.vertices.push_back(pos);
    }

    else if (kind == "f") {
      for (i32 i{}; i < 3; i++) {
        auto corner = next_split(line, ws);
        auto vert   = next_split(corner, "/");
        u32  idx    = to_number<u32>(vert);

        if (idx == 0 || idx > res.vertices.size())
          log_fatal("vertex index {} out of range", idx);

        res.indices.push_back(idx - 1);
      }
    }
  }

  return res;
}
} // namespace obj

#endif
