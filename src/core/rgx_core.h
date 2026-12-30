#ifndef RGX_CORE_H
#define RGX_CORE_H

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <netinet/in.h>

typedef intptr_t rgx_flag_t;

typedef struct rgx_conf_state_s rgx_conf_state_t;
typedef struct rgx_cycle_s rgx_cycle_t;
typedef struct rgx_module_s rgx_module_t;
typedef struct rgx_command_s rgx_command_t;
typedef struct rgx_file_s rgx_file_t;
typedef struct rgx_event_s rgx_event_t;
typedef struct rgx_connection_s rgx_connection_t;

typedef void (*rgx_event_handler_pt)(rgx_event_t *ev);

extern rgx_module_t rgx_core_module;
extern rgx_module_t rgx_events_module;

#define RGX_NCPU 8 //MAGIC NUMBER - placeholder for now!

#define RGX_OK 0
#define RGX_ERROR -1
#define RGX_AGAIN -2
#define RGX_BUSY -3
#define RGX_DONE -4
#define RGX_DECLINED -5
#define RGX_ABORT -6

#define RGX_LINEFEED "\x0a"

#define rgx_stdout STDOUT_FILENO
#define rgx_stderr STDERR_FILENO

#define rgx_align_up(n, align) (((n) + (align) - 1) & ~((align) - 1))
#define rgx_align_down(n, align) ((n) & ~((align) - 1))

#define rgx_msleep(ms) (void) usleep(ms * 1000)

typedef unsigned char u_char;

typedef int rgx_int_t;
typedef unsigned int rgx_uint_t;

#include <rgx_errno.h>
#include <rgx_files.h>
#include <rgx_inet.h>
#include <rgx_log.h>
#include <rgx_alloc.h>
#include <rgx_arena.h>
#include <rgx_string.h>
#include <rgx_array.h>
#include <rgx_list.h>
#include <rgx_buf.h>
#include <rgx_file.h>
#include <rgx_connection.h>
#include <rgx_cycle.h>
#include <rgx_conf_file.h>
#include <rgx_module.h>

#include <rgx_event.h>

#define LF (u_char) '\n'
#define CR (u_char) '\r'
#define CRLF "\r\n"

#endif

