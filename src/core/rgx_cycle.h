#ifndef RGX_CYCLE_H
#define RGX_CYCLE_H

#include <rgx_core.h>

typedef struct rgx_cycle_s {
  void **conf_ctx;
  rgx_arena_t *arena;
  rgx_array_t listening;
  rgx_connection_t *connections;
  rgx_uint_t connection_n;
  rgx_str_t conf_file;
} rgx_cycle_t;

#endif

