/// Definition of types needed for the system interfaces.
///

#pragma once

#include "types.h"

// sockets

// address families
#define AF_UNSPEC 0
#define AF_LOCAL  1
#define AF_INET   2

#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define SOCK_RAW 3

typedef struct {
  unsigned short sun_family;
  char sun_path[108];
} sockaddr_un;

// message passing

typedef uint32_t socklen_t;
typedef long     ssize_t;

typedef struct {
  void*  iov_base;
  size_t iov_len;
} iovec;

typedef struct {
  void*       msg_name;
  socklen_t   msg_namelen;
  iovec*      msg_iov;
  size_t      msg_iovlen;
  void*       msg_control;
  size_t      msg_controllen;
  int         msg_flags;
} msghdr;
