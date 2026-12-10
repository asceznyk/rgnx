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

static int ep = -1;
static struct epoll_event *event_list;
static rgx_uint_t nevents;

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
    0
  },
  {
    rgx_string("accept_mutex"),
    RGX_CONF_EVENT|RGX_CONF_DIRECT|RGX_CONF_FLAG,
    rgx_conf_set_flag_slot,
    0,
    0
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

rgx_int_t
rgx_epoll_init(rgx_cycle_t *cycle)
{
  if (ep == -1) {
    ep = epoll_create(cycle->connection_n/2);
    if (ep == -1) {
      rgx_log_error("rgx_epoll_init error from epoll_create!");
      return RGX_ERROR;
    }
  }
  rgx_log_info("rgx_epoll_init: epoll_create OK.");
  return RGX_OK;
}

void
rgx_epoll_done(rgx_cycle_t *cycle)
{
  if (close(ep) == -1) {
    rgx_log_error("rgx_epoll_done: close(%fd) FAILED!", ep);
  }
  ep = -1;
  rgx_free(event_list);
  event_list = NULL;
  nevents = 0;
}

rgx_int_t
rgx_epoll_add_connection(rgx_connection_t *conn)
{
  struct epoll_event ee;
  ee.events = EPOLLIN|EPOLLOUT|EPOLLRDHUP|EPOLLET;
  ee.data.ptr = (void *) ((uintptr_t) conn | conn->read->instance);
  rgx_log_info(
    "rgx_epoll_add_connection: attempting to add fd = %d events = %08XD",
    conn->fd, ee.events
  );
  if (epoll_ctl(ep, EPOLL_CTL_ADD, conn->fd, &ee) == -1) {
    rgx_log_error(
      "rgx_epoll_add_connection: epoll_ctl FAILED fd = %d!",
      conn->fd
    );
    return RGX_ERROR;
  }
  conn->read->active = 1;
  conn->write->active = 1;
  return RGX_OK;
}

rgx_int_t
rgx_epoll_del_connection(rgx_connection_t *conn, rgx_uint_t flags)
{
  struct epoll_event ee;
  if (flags & RGX_CLOSE_EVENT) {
    conn->read->active = 0;
    conn->write->active = 0;
    return RGX_OK;
  }
  ee.events = 0;
  ee.data.ptr = NULL;
  if (epoll_ctl(ep, EPOLL_CTL_DEL, conn->fd, &ee) == -1) {
    rgx_log_error(
      "rgx_epoll_del_connection: epoll_ctl FAILED fd = %d!",
      conn->fd
    );
    return RGX_ERROR;
  }
  conn->read->active = 0;
  conn->write->active = 0;
  return RGX_OK;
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

