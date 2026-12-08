#ifndef RGX_CYCLE_H
#define RGX_CYCLE_H

#include <rgx_core.h>

struct rgx_cycle_s {
  void **conf_ctx;
  rgx_arena_t *arena;
  rgx_module_t **modules;
  rgx_uint_t modules_n;
  rgx_array_t listening;
  rgx_connection_t *connections;
  rgx_uint_t connection_n;
  rgx_str_t conf_file;
  rgx_cycle_t *old_cycle;
};

typedef struct {
  rgx_flag_t daemon;
  rgx_int_t worker_processes;
} rgx_core_conf_t;

rgx_cycle_t *rgx_init_cycle(rgx_cycle_t *old_cycle);

#endif

