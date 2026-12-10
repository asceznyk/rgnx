#include <rgx_core.h>

static char *rgx_set_worker_processes(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
);
static void *rgx_core_create_conf(rgx_cycle_t *cycle);
static char *rgx_core_init_conf(rgx_cycle_t *cycle, void *conf);

static rgx_command_t rgx_core_commands[] = {
  {
    rgx_string("daemon"),
    RGX_CONF_MAIN|RGX_CONF_DIRECT|RGX_CONF_FLAG,
    rgx_conf_set_flag_slot,
    0,
    offsetof(rgx_core_conf_t, daemon)
  },
  {
    rgx_string("worker_processes"),
    RGX_CONF_MAIN|RGX_CONF_DIRECT|RGX_CONF_TAKE1,
    rgx_set_worker_processes,
    0,
    0
  },
  rgx_null_command
};

static rgx_core_module_ctx_t rgx_core_module_ctx = {
  rgx_string("core"),
  rgx_core_create_conf,
  rgx_core_init_conf
};

rgx_module_t rgx_core_module = {
  RGX_MODULE_V1,
  &rgx_core_module_ctx,
  rgx_core_commands,
  RGX_CORE_MODULE
};

rgx_module_t *rgx_modules[] = {
  &rgx_core_module,
  &rgx_events_module,
  NULL
};

char *rgx_module_names[] = {
  "rgx_core_module",
  "rgx_events_module",
  NULL
};

static char *
rgx_set_worker_processes(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
)
{
  rgx_core_conf_t *core_conf;
  rgx_str_t *values;
  core_conf = conf_ctx;
  values = conf->args->elts;
  if (core_conf->worker_processes != RGX_CONF_UNSET)
    return "is duplicate";
  if (rgx_strcmp(values[1].data, "auto") == 0) {
    core_conf->worker_processes = RGX_NCPU;
    return RGX_CONF_OK;
  }
  core_conf->worker_processes = rgx_atoi(values[1].data, values[1].len);
  if (core_conf->worker_processes == RGX_ERROR)
    return "invalid number";
  return RGX_CONF_OK;
}

static void *
rgx_core_create_conf(rgx_cycle_t *cycle)
{
  rgx_core_conf_t *core_conf;
  core_conf = rgx_arena_calloc(cycle->arena, sizeof(rgx_core_conf_t));
  if (core_conf == NULL)
    return NULL;
  core_conf->daemon = RGX_CONF_UNSET;
  core_conf->worker_processes = RGX_CONF_UNSET;
  return core_conf;
};

static char *
rgx_core_init_conf(rgx_cycle_t *cycle, void *conf)
{
  rgx_core_conf_t *core_conf = conf;
  rgx_conf_init_value(core_conf->daemon, 1);
  rgx_conf_init_value(core_conf->worker_processes, 1);
  return RGX_CONF_OK;
}


