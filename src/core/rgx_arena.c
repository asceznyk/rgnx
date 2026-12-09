#include <rgx_core.h>

static rgx_int_t rgx_arena_add_chunk(rgx_arena_t *arena);
static rgx_int_t rgx_arena_add_direct(rgx_arena_t *arena, size_t size);

rgx_arena_t *
rgx_arena_create(size_t block_size)
{
  rgx_arena_t *arena = rgx_malloc(sizeof(*arena));
  if (!arena) {
    rgx_log_error("rgx_arena_create: rgx_memalign(arena) FAILED");
    return NULL;
  }
  rgx_chunk_t *chunk = rgx_malloc(sizeof(*chunk));
  if (!chunk) {
    rgx_log_error("rgx_arena_create: rgx_malloc(sizeof(*chunk)) FAILED");
    rgx_free(arena);
    return NULL;
  }
  chunk->size = block_size;
  chunk->used = 0;
  chunk->start = rgx_malloc(block_size);
  if (!chunk->start) {
    rgx_log_error("rgx_arena_create: rgx_malloc(block_size) FAILED");
    rgx_free(chunk);
    rgx_free(arena);
    return NULL;
  }
  chunk->next = NULL;
  arena->active = chunk;
  arena->mdirect = NULL;
  return arena;
}

static rgx_int_t
rgx_arena_add_chunk(rgx_arena_t *arena)
{
  rgx_chunk_t *active = arena->active;
  rgx_chunk_t *new = rgx_malloc(sizeof(*new));
  if (!new) {
    rgx_log_error("rgx_arena_add_chunk: rgx_malloc FAILED");
    return RGX_ERROR;
  }
  new->size = active->size;
  new->used = 0;
  new->start = rgx_malloc(active->size);
  if (!new->start) {
    rgx_log_error("rgx_arena_add_chunk: rgx_malloc FAILED");
    rgx_free(new);
    return RGX_ERROR;
  }
  new->next = active;
  arena->active = new;
  return RGX_OK;
}

static rgx_int_t
rgx_arena_add_direct(rgx_arena_t *arena, size_t size)
{
  rgx_direct_t *new = rgx_malloc(sizeof(*new));
  if (!new) {
    rgx_log_error("rgx_arena_add_direct: rgx_malloc FAILED");
    return RGX_ERROR;
  }
  new->addr = rgx_malloc(size);
  if (!new->addr) {
    rgx_log_error("rgx_arena_add_direct: rgx_malloc FAILED");
    rgx_free(new);
    return RGX_ERROR;
  }
  new->next = arena->mdirect;
  arena->mdirect = new;
  return RGX_OK;
}

void *
rgx_arena_alloc(rgx_arena_t *arena, size_t size)
{
  assert(size >= 0);
  rgx_chunk_t *active = arena->active;
  if (size == 0)
    return active->start;
  rgx_log_debug("rgx_arena_alloc: active->used = %zu", active->used);
  if (active->size < size) {
    rgx_log_debug("rgx_arena_alloc: passing to rgx_direct_t..");
    if (rgx_arena_add_direct(arena, size) < 0) {
      rgx_log_error("rgx_arena_alloc: rgx_arena_add_direct FAILED");
      return NULL;
    }
    u_char *p = arena->mdirect->addr;
    return p;
  }
  size_t offset = rgx_align_up(active->used, RGX_ARENA_ALIGNMENT);
  if (offset > active->size || size > active->size - offset) {
    rgx_log_debug("rgx_arena_alloc: remaining size < size");
    if (rgx_arena_add_chunk(arena) < 0) {
      rgx_log_error("rgx_arena_alloc: rgx_arena_add_chunk FAILED");
      return NULL;
    }
    active = arena->active;
    offset = 0;
  }
  void *p = active->start + offset;
  active->used = offset + size;
  return p;
}

void *
rgx_arena_calloc(rgx_arena_t *arena, size_t size)
{
  void *p;
  p = rgx_arena_alloc(arena, size);
  if (p == NULL)
    return NULL;
  rgx_memzero(p, size);
  return p;
}

void
rgx_arena_destroy(rgx_arena_t *arena)
{
  rgx_chunk_t *active = arena->active;
  while (active) {
    rgx_chunk_t *p = active;
    active = active->next;
    rgx_free(p->start);
    rgx_free(p);
  }
  rgx_direct_t *mdirect = arena->mdirect;
  while (mdirect) {
    rgx_direct_t *p = mdirect;
    mdirect = mdirect->next;
    rgx_free(p->addr);
    rgx_free(p);
  }
  rgx_free(arena);
}


