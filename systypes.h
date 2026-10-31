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
typedef long     off_t;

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

// ancillary data

#define SOL_SOCKET 1
#define SCM_RIGHTS 1

typedef struct {
  size_t cmsg_len;
  int    cmsg_level;
  int    cmsg_type;
} cmsghdr;

#define CMSG_ALIGN(len) (((len) + sizeof(size_t) - 1) & ~(sizeof(size_t) - 1))
#define CMSG_DATA(cmsg) ((unsigned char*)(cmsg) + CMSG_ALIGN(sizeof(cmsghdr)))
#define CMSG_LEN(len)   (CMSG_ALIGN(sizeof(cmsghdr)) + (len))
#define CMSG_SPACE(len) (CMSG_ALIGN(sizeof(cmsghdr)) + CMSG_ALIGN(len))

// mmap
#define PROT_READ        0x1
#define PROT_WRITE       0x2
#define MAP_SHARED       0x01

