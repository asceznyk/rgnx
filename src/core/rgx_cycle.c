#include <rgx_core.h>

rgx_cycle_t *
rgx_init_cycle(rgx_cycle_t *old_cycle)
{
  void *rv;
  rgx_uint_t n, i;
  rgx_cycle_t *cycle;
  rgx_arena_t *arena;
  rgx_conf_state_t conf;
  rgx_core_module_ctx_t *module_ctx;
  arena = rgx_arena_create(RGX_CYCLE_ARENA_SIZE);
  if (arena == NULL)
    return NULL;
  cycle = rgx_arena_calloc(arena, sizeof(rgx_cycle_t));
  if (cycle == NULL) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  cycle->arena = arena;
  cycle->old_cycle = old_cycle;
  cycle->conf_file.len = old_cycle->conf_file.len;
  cycle->conf_file.data = rgx_arena_alloc(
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
  if (rgx_cycle_modules(cycle) != RGX_OK) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  cycle->conf_ctx = rgx_arena_calloc(arena, rgx_module_max * sizeof(void *));
  if (cycle->conf_ctx == NULL) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  for (i = 0; cycle->modules[i]; i++) {
    if (cycle->modules[i]->type != RGX_CORE_MODULE)
      continue;
    module_ctx = cycle->modules[i]->ctx;
    if (module_ctx->create_conf == NULL)
      continue;
    rv = module_ctx->create_conf(cycle);
    if (rv == NULL) {
      rgx_arena_destroy(arena);
      return NULL;
    }
    cycle->conf_ctx[cycle->modules[i]->index] = rv;
  }
  conf.cycle = cycle;
  conf.ctx = cycle->conf_ctx;
  conf.arena = arena;
  conf.module_type = RGX_CORE_MODULE;
  conf.cmd_type = RGX_CONF_MAIN;
  conf.args = rgx_array_create(arena, 10, sizeof(rgx_str_t));
  if (conf.args == NULL) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  if (rgx_conf_parse(&conf, &cycle->conf_file) != RGX_CONF_OK) {
    rgx_arena_destroy(arena);
    return NULL;
  }
  for (i = 0; cycle->modules[i]; i++) {
    if (cycle->modules[i]->type != RGX_CORE_MODULE)
      continue;
    module_ctx = cycle->modules[i]->ctx;
    if (module_ctx->init_conf == NULL)
      continue;
    if (
      module_ctx->init_conf(cycle, cycle->conf_ctx[cycle->modules[i]->index])
      != RGX_CONF_OK
      ) {
      rgx_arena_destroy(arena);
      return NULL;
    }
  }
  rgx_core_conf_t *core_conf = rgx_get_conf(cycle->conf_ctx, rgx_core_module);
  rgx_log_debug(
    "daemon = %d", core_conf->daemon
  );
  rgx_log_debug(
    "worker_processes = %d", core_conf->worker_processes
  );
  rgx_event_conf_t *event_conf = rgx_get_conf(
    cycle->conf_ctx, rgx_events_module
  );
  rgx_log_debug("events.worker_connections = %d", event_conf->connections);
  rgx_log_debug("events.multi_accept = %d", event_conf->multi_accept);
  rgx_log_debug("events.accept_mutex = %d", event_conf->accept_mutex);
}

