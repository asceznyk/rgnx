#ifndef RGX_MODULE_H
#define RGX_MODULE_H

#include <rgx_core.h>
#include <rgnx.h>

#define RGX_MODULE_UNSET_INDEX (rgx_int_t) -1
#define RGX_MAX_DYNAMIC_MODULES 128;

#define RGX_MODULE_V1 \
  RGX_MODULE_UNSET_INDEX, RGX_MODULE_UNSET_INDEX, NULL

struct rgx_module_s {
  rgx_uint_t ctx_index;
  rgx_uint_t index;
  char *name;
  void *ctx;
  rgx_command_t *commands;
  rgx_uint_t type;
};

typedef struct {
  rgx_str_t name;
  void *(*create_conf)(rgx_cycle_t *cycle);
  char *(*init_conf)(rgx_cycle_t *cycle, void *conf);
} rgx_core_module_ctx_t;

extern rgx_module_t *rgx_modules[];
extern rgx_uint_t rgx_module_max;
extern char *rgx_module_names[];

rgx_int_t rgx_preinit_modules(void);
rgx_int_t rgx_cycle_modules(rgx_cycle_t *cycle);

#endif

