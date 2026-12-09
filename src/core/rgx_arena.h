#ifndef RGX_ARENA_H
#define RGX_ARENA_H

#include <rgx_core.h>

#define RGX_ARENA_ALIGNMENT 16
#define RGX_ARENA_BLOCK_SIZE 1024
#define RGX_DEFAULT_ARENA_SIZE (16 * 1024)
#define RGX_CYCLE_ARENA_SIZE RGX_DEFAULT_ARENA_SIZE

typedef struct rgx_chunk_s {
  size_t size;
  size_t used;
  u_char *start;
  struct rgx_chunk_s *next;
} rgx_chunk_t;

typedef struct rgx_direct_s {
  u_char *addr;
  struct rgx_direct_s *next;
} rgx_direct_t;

typedef struct rgx_arena {
  rgx_chunk_t *active;
  rgx_direct_t *mdirect;
} rgx_arena_t;

rgx_arena_t *rgx_arena_create(size_t block_size);
void *rgx_arena_alloc(rgx_arena_t *arena, size_t size);
void *rgx_arena_calloc(rgx_arena_t *arena, size_t size);
void rgx_arena_destroy(rgx_arena_t *arena);

#endif




