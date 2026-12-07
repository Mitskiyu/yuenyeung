#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_file.h"
#include "base/base_log.h"
#include "base/base_time.h"

#include <cassert>
#include <climits>
#include <cstring>
#include <fcntl.h>
#include <string_view>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

u64 os_time_now_us() {
  constexpr u64 ns_per_us = 1000;
  return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / ns_per_us;
}

u32 os_page_size() {
  return static_cast<u32>(getpagesize());
}

void *os_mem_reserve(u64 size) {
  void *res = mmap(nullptr, size, PROT_NONE, MAP_ANON | MAP_PRIVATE, -1, 0);
  if (res == MAP_FAILED)
    return nullptr;

  return res;
}

void os_mem_release(void *mem, u64 size) {
  [[maybe_unused]] i32 res = munmap(mem, size);
  assert(res == 0);
}

bool os_mem_commit(void *mem, u64 size) {
  return mprotect(mem, size, PROT_READ | PROT_WRITE) == 0;
}

void os_mem_decommit(void *mem, u64 size) {
  [[maybe_unused]] i32 prot = mprotect(mem, size, PROT_NONE);
  assert(prot == 0);
  [[maybe_unused]] i32 adv = madvise(mem, size, MADV_FREE);
  assert(adv == 0);
}

std::string_view os_file_read(mem_arena *arena, std::string_view path) {
  usize len     = path.size();
  temp  scratch = scratch_begin(arena);
  char *str     = arena_push_array<char>(scratch.arena, len + 1, true);
  std::memcpy(str, path.data(), len);

  i32 fd = open(str, O_RDONLY);
  if (fd == -1)
    log_fatal("failed to open '{}'", path);
  scratch_end(scratch);

  struct stat st{};
  if (fstat(fd, &st) == -1)
    log_fatal("failed to get size for '{}'", path);

  u64 file_size = static_cast<u64>(st.st_size);
  if (file_size > INT_MAX)
    log_fatal("failed to read '{}': too big", path);

  char *buf        = arena_push_array<char>(arena, file_size, false);
  i64   bytes_read = static_cast<i64>(read(fd, buf, file_size));
  close(fd);

  if (bytes_read < 0)
    log_fatal("failed to read '{}'", path);

  if (static_cast<u64>(bytes_read) != file_size)
    log_fatal("failed to read '{}': {} / {} bytes", path, bytes_read,
              file_size);

  return std::string_view(buf, file_size);
}
