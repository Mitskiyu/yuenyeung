#ifndef YUENYEUNG_BASE_ARENA_H
#define YUENYEUNG_BASE_ARENA_H

#include "base/base_core.h"
#include "base/base_log.h"

#include <algorithm>
#include <cassert>
#include <cstring>

u32   os_page_size();
void *os_mem_reserve(u64 size);
void  os_mem_release(void *mem, u64 size);
bool  os_mem_commit(void *mem, u64 size);
void  os_mem_decommit(void *mem, u64 size);

struct mem_arena {
  u64 reserve_size;
  u64 commit_size;
  u64 commit_pos;
  u64 pos;
};

inline constexpr u64 arena_header_size = sizeof(mem_arena);

inline mem_arena *arena_alloc(u64 reserve_size, u64 commit_size) {
  u32 page_size = os_page_size();

  reserve_size = align_up(reserve_size, page_size);
  commit_size  = align_up(commit_size, page_size);

  mem_arena *arena = static_cast<mem_arena *>(os_mem_reserve(reserve_size));
  if (arena == nullptr)
    log_fatal("failed to reserve {} MiB", reserve_size >> 20);

  if (!os_mem_commit(arena, commit_size))
    log_fatal("failed to commit {} KiB", commit_size >> 10);

  arena->reserve_size = reserve_size;
  arena->commit_size  = commit_size;
  arena->commit_pos   = commit_size;
  arena->pos          = arena_header_size;

  return arena;
}

inline void arena_release(mem_arena *arena) {
  os_mem_release(arena, arena->reserve_size);
}

inline u64 arena_pos(mem_arena *arena) {
  return arena->pos;
}

inline void *arena_push(mem_arena *arena, u64 size, u64 alignment,
                        bool zero = true) {
  u64 aligned_pos = align_up(arena->pos, alignment);
  u64 new_pos     = aligned_pos + size;
  if (new_pos > arena->reserve_size)
    log_fatal("failed to push to arena: out of space");

  if (new_pos > arena->commit_pos) {
    u64 new_commit_pos = align_up(new_pos, arena->commit_size);
    new_commit_pos     = std::min(new_commit_pos, arena->reserve_size);

    u8 *commit_ptr  = reinterpret_cast<u8 *>(arena) + arena->commit_pos;
    u64 commit_size = new_commit_pos - arena->commit_pos;

    if (!os_mem_commit(commit_ptr, commit_size))
      log_fatal("failed to commit {} KiB", commit_size >> 10);

    arena->commit_pos = new_commit_pos;
  }

  arena->pos = new_pos;
  u8 *res    = reinterpret_cast<u8 *>(arena) + aligned_pos;

  if (zero)
    std::memset(res, 0, size);

  return res;
}

inline void arena_pop(mem_arena *arena, u64 size) {
  size = std::min(size, arena->pos - arena_header_size);
  arena->pos -= size;
}

inline void arena_pop_to(mem_arena *arena, u64 pos) {
  u64 cur_pos = arena_pos(arena);
  pos         = std::min(pos, cur_pos);

  arena_pop(arena, cur_pos - pos);
}

inline void arena_clear(mem_arena *arena) {
  arena_pop_to(arena, arena_header_size);
}

template <typename T>
inline T *arena_push_array(mem_arena *arena, u64 count, bool zero = true) {
  void *res = arena_push(arena, sizeof(T) * count, alignof(T), zero);
  return static_cast<T *>(res);
}

template <typename T>
inline T *arena_push_struct(mem_arena *arena, bool zero = true) {
  return arena_push_array<T>(arena, 1, zero);
}

struct temp {
  mem_arena *arena;
  u64        pos;
};

inline temp temp_begin(mem_arena *arena) {
  return {arena, arena_pos(arena)};
}

inline void temp_end(temp t) {
  arena_pop_to(t.arena, t.pos);
}

inline mem_arena *scratch_arenas[2];

inline void scratch_init(u64 reserve_size, u64 commit_size) {
  scratch_arenas[0] = arena_alloc(reserve_size, commit_size);
  scratch_arenas[1] = arena_alloc(reserve_size, commit_size);
}

inline mem_arena *scratch_pick(mem_arena *conflict) {
  assert(scratch_arenas[0]);
  if (conflict != scratch_arenas[0])
    return scratch_arenas[0];

  return scratch_arenas[1];
}

inline temp scratch_begin(mem_arena *conflict = nullptr) {
  return temp_begin(scratch_pick(conflict));
}

inline void scratch_end(temp t) {
  temp_end(t);
}

#endif
