#include <rgx_core.h>

rgx_uint_t rgx_module_max;
static rgx_uint_t rgx_module_n;

rgx_int_t
rgx_preinit_modules(void)
{
  rgx_uint_t i;
  for (i = 0; rgx_modules[i]; i++) {
    rgx_modules[i]->index = i;
    rgx_modules[i]->name = rgx_module_names[i];
  }
  rgx_module_n = i;
  rgx_module_max = rgx_module_n + RGX_MAX_DYNAMIC_MODULES;
  return RGX_OK;
}

rgx_int_t
rgx_cycle_modules(rgx_cycle_t *cycle)
{
  cycle->modules = rgx_arena_alloc(
    cycle->arena,
    (rgx_module_max + 1) * sizeof(rgx_module_t *)
  );
  if (cycle->modules == NULL)
    return RGX_ERROR;
  rgx_memcpy(
    cycle->modules,
    rgx_modules,
    rgx_module_n * sizeof(rgx_module_t *)
  );
  cycle->modules_n = rgx_module_n;
  cycle->modules[rgx_module_n] = NULL;
  return RGX_OK;
}


