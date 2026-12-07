#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_file.h"
#include "base/base_log.h"
#include "base/base_time.h"

#include <cassert>
#include <string_view>
#include <windows.h>

u64 os_time_now_us() {
  static u64 freq = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return static_cast<u64>(f.QuadPart);
  }();

  LARGE_INTEGER ticks{};
  QueryPerformanceCounter(&ticks);
  u64 now  = static_cast<u64>(ticks.QuadPart);
  u64 secs = now / freq;
  u64 rem  = now % freq;

  constexpr u64 us_per_sec = 1'000'000;
  return secs * us_per_sec + rem * us_per_sec / freq;
}

u32 os_page_size() {
  SYSTEM_INFO si{};
  GetSystemInfo(&si);
  return si.dwPageSize;
}

void *os_mem_reserve(u64 size) {
  return VirtualAlloc(0, size, MEM_RESERVE, PAGE_READWRITE);
}

void os_mem_release(void *mem, [[maybe_unused]] u64 size) {
  [[maybe_unused]] BOOL ok = VirtualFree(mem, 0, MEM_RELEASE);
  assert(ok);
}

bool os_mem_commit(void *mem, u64 size) {
  void *ret = VirtualAlloc(mem, size, MEM_COMMIT, PAGE_READWRITE);
  return ret != nullptr;
}

void os_mem_decommit(void *mem, u64 size) {
  [[maybe_unused]] BOOL ok = VirtualFree(mem, size, MEM_DECOMMIT);
  assert(ok);
}

static u16 *to_wide(mem_arena *arena, std::string_view str) {
  i32  len  = MultiByteToWideChar(CP_UTF8, 0, str.data(),
                                  static_cast<i32>(str.size()), nullptr, 0);
  u16 *wide = arena_push_array<u16>(arena, len + 1);
  MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<i32>(str.size()),
                      reinterpret_cast<wchar_t *>(wide), len);
  wide[len] = 0;

  return wide;
}

std::string_view os_file_read(mem_arena *arena, std::string_view path) {
  temp   scratch   = scratch_begin(arena);
  u16   *wide_path = to_wide(scratch.arena, path);
  HANDLE file      = CreateFileW(reinterpret_cast<wchar_t *>(wide_path),
                                 GENERIC_READ, FILE_SHARE_READ, nullptr,
                                 OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE)
    log_fatal("failed to open '{}'", path);
  scratch_end(scratch);

  LARGE_INTEGER size{};
  GetFileSizeEx(file, &size);
  u64 file_size = static_cast<u64>(size.QuadPart);
  if (file_size > MAXDWORD)
    log_fatal("failed to read '{}': too big", path);

  char *buf = arena_push_array<char>(arena, file_size, false);
  DWORD bytes_read{};
  ReadFile(file, buf, static_cast<DWORD>(file_size), &bytes_read, nullptr);
  CloseHandle(file);

  if (bytes_read != file_size)
    log_fatal("failed to read '{}': {} / {} bytes", path, bytes_read,
              file_size);

  return std::string_view(buf, file_size);
}
