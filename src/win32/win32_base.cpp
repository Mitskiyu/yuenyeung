#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_time.h"

#include <cassert>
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
  VirtualFree(mem, size, MEM_DECOMMIT);
}
