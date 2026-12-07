#ifndef RGX_CONF_FILE_H
#define RGX_CONF_FILE_H

#include <rgx_core.h>

#define RGX_CONF_BUFFER 4096

#define RGX_CONF_OK NULL
#define RGX_CONF_ERROR (void *) -1

#define RGX_CONF_BLOCK_START 1
#define RGX_CONF_BLOCK_DONE 2
#define RGX_CONF_FILE_DONE 3

#define RGX_CORE_MODULE 0x45524F43
#define RGX_CONF_MODULE 0x464E4F43

struct rgx_command_s {
  rgx_str_t name;
  rgx_uint_t type;
  char *(*set)(rgx_conf_t *conf, rgx_command_t *cmd, void *conf_ctx);
  rgx_uint_t conf_offset;
  rgx_uint_t offset;
};

#define rgx_null_command { rgx_null_string, 0, NULL, 0, 0 }

typedef struct {
  rgx_file_t file;
  rgx_buf_t *buffer;
  rgx_uint_t line;
} rgx_conf_file_t;

struct rgx_conf_s {
  void *ctx;
  rgx_array_t *args;
  rgx_conf_file_t *conf_file;
  rgx_arena_t *arena;
};

char *rgx_conf_parse(
  rgx_conf_t *conf, rgx_str_t *filename
);

#endif


