#ifndef RGX_CONF_FILE_H
#define RGX_CONF_FILE_H

#include <rgx_core.h>

#define RGX_CONF_BUFFER 4096

#define RGX_CONF_MAX_ARGS 5

#define RGX_CONF_NOARGS 0x00000001
#define RGX_CONF_TAKE1 0x00000002

#define RGX_CONF_BLOCK 0x00000100
#define RGX_CONF_FLAG 0x00000200
#define RGX_CONF_ANY 0x00000400
#define RGX_CONF_1MORE 0x00000800
#define RGX_CONF_2MORE 0x00001000

#define RGX_CONF_DIRECT 0x00010000
#define RGX_CONF_MAIN 0x01000000

#define RGX_CONF_OK NULL
#define RGX_CONF_ERROR (void *) -1

#define RGX_CONF_BLOCK_START 1
#define RGX_CONF_BLOCK_DONE 2
#define RGX_CONF_FILE_DONE 3

#define RGX_CONF_UNSET -1

#define RGX_CORE_MODULE 0x45524F43
#define RGX_CONF_MODULE 0x464E4F43

struct rgx_command_s {
  rgx_str_t name;
  rgx_uint_t type;
  char *(*set)(rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx);
  rgx_uint_t conf_offset;
  rgx_uint_t offset;
};

#define rgx_null_command { rgx_null_string, 0, NULL, 0, 0 }

typedef struct {
  rgx_file_t file;
  rgx_buf_t *buffer;
  rgx_uint_t line;
} rgx_conf_file_t;

struct rgx_conf_state_s {
  rgx_array_t *args;
  rgx_conf_file_t *conf_file;
  rgx_arena_t *arena;
  rgx_cycle_t *cycle;
  void *ctx; /* pointer to hierarchy location */
  rgx_uint_t module_type;
  rgx_uint_t cmd_type;
};

char *rgx_conf_parse(rgx_conf_state_t *conf, rgx_str_t *filename);

char *rgx_conf_set_flag_slot(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
);

#define rgx_conf_log_error(...) \
  rgx_log_error(__VA_ARGS__)

#define rgx_get_conf(conf_ctx, module) conf_ctx[module.index]

#define rgx_conf_init_value(conf, val) \
  if (conf == RGX_CONF_UNSET) \
    conf = val;

#endif



