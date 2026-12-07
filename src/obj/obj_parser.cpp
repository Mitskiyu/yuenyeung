#include "obj/obj_parser.h"

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_log.h"
#include "base/base_math.h"

#include <charconv>
#include <string_view>
#include <system_error>

namespace obj {

template <typename T> static T to_number(std::string_view token) {
  T    val{};
  auto begin = token.data();
  auto end   = token.data() + token.size();
  auto res   = std::from_chars(begin, end, val);
  if (res.ec != std::errc{} || res.ptr != end)
    log_fatal("expected number, got '{}'", token);

  return val;
}

static std::string_view next_split(std::string_view &str,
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

mesh parse(mem_arena *arena, std::string_view str) {
  mesh res{};

  constexpr std::string_view nl = "\r\n";
  constexpr std::string_view ws = " \t";

  std::string_view rest = str;

  u32 v_lines{}, f_lines{};
  while (!rest.empty()) {
    auto line = next_split(rest, nl);
    auto kind = next_split(line, ws);
    if (kind == "v")
      v_lines++;
    if (kind == "f")
      f_lines++;
  }

  res.vertices = arena_push_array<v3f32>(arena, v_lines);
  res.indices  = arena_push_array<u32>(arena, f_lines * 3);
  while (!str.empty()) {
    auto line = next_split(str, nl);
    auto kind = next_split(line, ws);
    if (kind == "v") {
      f32   x = to_number<f32>(next_split(line, ws));
      f32   y = to_number<f32>(next_split(line, ws));
      f32   z = to_number<f32>(next_split(line, ws));
      v3f32 pos{x, y, z};

      res.vertices[res.vertex_count++] = pos;
    }

    if (kind == "f") {
      for (i32 i{}; i < 3; i++) {
        auto corner = next_split(line, ws);
        auto vert   = next_split(corner, "/");
        u32  idx    = to_number<u32>(vert);

        if (idx == 0 || idx > res.vertex_count)
          log_fatal("vertex index {} out of range", idx);

        res.indices[res.index_count++] = idx - 1;
      }
    }
  }

  return res;
}
} // namespace obj
