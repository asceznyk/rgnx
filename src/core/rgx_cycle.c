#include <rgx_core.h>

rgx_cycle_t *
rgx_init_cycle(rgx_cycle_t *old_cycle)
{
  rgx_uint_t n;
  rgx_cycle_t *cycle;
  rgx_arena_t *arena;
  rgx_conf_t conf;
  arena = rgx_arena_create(RGX_CYCLE_ARENA_SIZE);
  if (arena == NULL)
    return NULL;
  cycle = (void *)rgx_arena_alloc(arena, sizeof(rgx_cycle_t));
  if (cycle == NULL) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  cycle->arena = arena;
  cycle->old_cycle = old_cycle;
  cycle->conf_file.len = old_cycle->conf_file.len;
  cycle->conf_file.data = (void *)rgx_arena_alloc(
    arena,
    old_cycle->conf_file.len + 1
  );
  if (cycle->conf_file.data == NULL) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  rgx_cpystrn(
    cycle->conf_file.data,
    old_cycle->conf_file.data,
    old_cycle->conf_file.len + 1
  );
  n = old_cycle->listening.nelts ? old_cycle->listening.nelts : 10;
  if (
    rgx_array_init(&cycle->listening, arena, n, sizeof(rgx_listening_t))
    != RGX_OK
    ) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  rgx_memzero(cycle->listening.elts, n * sizeof(rgx_listening_t));
}

