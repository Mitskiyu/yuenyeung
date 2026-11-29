#ifndef YUENYEUNG_BASE_FILE_H
#define YUENYEUNG_BASE_FILE_H

#include "base/base_arena.h"

#include <string_view>

std::string_view os_read_file(mem_arena *arena, std::string_view path);

#endif
