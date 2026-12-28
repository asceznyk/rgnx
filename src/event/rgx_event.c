#include <rgx_core.h>
#include <rgx_event.h>

#define DEFAULT_CONNECTIONS 512

static void *rgx_events_create_conf(rgx_cycle_t *cycle);
static char *rgx_events_init_conf(rgx_cycle_t *cycle, void *conf);
static char *rgx_events_set_block(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
);
static char *rgx_events_set_connections(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
);

static rgx_command_t rgx_events_commands[] = {
  {
    rgx_string("events"),
    RGX_CONF_MAIN|RGX_CONF_BLOCK|RGX_CONF_NOARGS,
    rgx_events_set_block,
    0,
    0
  },
  {
    rgx_string("worker_connections"),
    RGX_CONF_EVENT|RGX_CONF_DIRECT|RGX_CONF_TAKE1,
    rgx_events_set_connections,
    0,
    0
  },
  {
    rgx_string("multi_accept"),
    RGX_CONF_EVENT|RGX_CONF_DIRECT|RGX_CONF_FLAG,
    rgx_conf_set_flag_slot,
    0,
    offsetof(rgx_event_conf_t, multi_accept)
  },
  {
    rgx_string("accept_mutex"),
    RGX_CONF_EVENT|RGX_CONF_DIRECT|RGX_CONF_FLAG,
    rgx_conf_set_flag_slot,
    0,
    offsetof(rgx_event_conf_t, accept_mutex)
  },
  rgx_null_command
};

static rgx_event_module_ctx_t rgx_events_module_ctx = {
  rgx_string("events"),
  rgx_events_create_conf,
  rgx_events_init_conf
};

rgx_module_t rgx_events_module = {
  RGX_MODULE_V1,
  &rgx_events_module_ctx,
  rgx_events_commands,
  RGX_CORE_MODULE
};

static void *
rgx_events_create_conf(rgx_cycle_t *cycle)
{
  rgx_event_conf_t *event_conf;
  event_conf = rgx_arena_calloc(cycle->arena, sizeof(rgx_event_conf_t));
  event_conf->multi_accept = RGX_CONF_UNSET;
  event_conf->accept_mutex = RGX_CONF_UNSET;
  event_conf->connections = RGX_CONF_UNSET;
  return event_conf;
};

static char *
rgx_events_init_conf(rgx_cycle_t *cycle, void *conf)
{
  rgx_event_conf_t *event_conf = conf;
  if (rgx_get_conf(cycle->conf_ctx, rgx_events_module) == NULL)
    return RGX_CONF_ERROR;
  rgx_conf_init_value(event_conf->multi_accept, 0);
  rgx_conf_init_value(event_conf->accept_mutex, 0);
  rgx_conf_init_value(event_conf->connections, DEFAULT_CONNECTIONS);
  cycle->connection_n = event_conf->connections;
  return RGX_CONF_OK;
}

static char *
rgx_events_set_block(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
)
{
  char *rv;
  conf->cmd_type = RGX_CONF_EVENT;
  rv = rgx_conf_parse(conf, NULL);
  if (rv != RGX_CONF_OK)
    return rv;
  return RGX_CONF_OK;
}

static char *
rgx_events_set_connections(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
)
{
  rgx_event_conf_t *event_conf;
  rgx_str_t *values;
  event_conf = conf_ctx;
  values = conf->args->elts;
  if (event_conf->connections != RGX_CONF_UNSET)
    return "is duplicate";
  event_conf->connections = rgx_atoi(values[1].data, values[1].len);
  if (event_conf->connections == RGX_ERROR)
    return RGX_CONF_ERROR;
  conf->cycle->connection_n = event_conf->connections;
  return RGX_CONF_OK;
}

void
rgx_event_init(rgx_cycle_t *cycle)
{
  int ep = rgx_epoll_init(cycle);
  rgx_log_info("rgx_event_init: on cycle = %p", cycle, ep);
}

void
rgx_process_events(rgx_cycle_t *cycle)
{
  rgx_log_info("rgx_process_events: on cycle = %p", cycle);
}

