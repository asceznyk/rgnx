#ifndef RGX_MODULE_H
#define RGX_MODULE_H

#include <rgx_core.h>
#include <rgnx.h>

struct rgx_module_s {
  rgx_uint_t ctx_index;
  rgx_uint_t index;
  char *name;
  void *m_ctx;
  rgx_command_t *commands;
  rgx_uint_t type;
};

#endif

