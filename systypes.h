/// Definition of types needed for the system interfaces.
///

#pragma once

#include "types.h"

// files

#define O_RDONLY 00
#define O_WRONLY 01
#define O_RDWR   02

#define AT_FDCWD -100


// sockets

// address families
#define AF_UNSPEC 0
#define AF_LOCAL  1
#define AF_INET   2

#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define SOCK_RAW 3

#define IPPROTO_TCP 6

#define INADDR_LOOPBACK 0x7f000001

typedef struct {
  unsigned short sun_family;
  char sun_path[108];
} sockaddr_un;


typedef struct {
  u16 sin_family;
  u16 sin_port;
  u32 sin_addr;
  u64 sin_zero;
} sockaddr_in;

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
#define MAP_PRIVATE      0x02
#define MAP_ANONYMOUS    0x20
#define MAP_POPULATE     0x08000
#define MAP_STACK        0x20000

#define MAP_FAILED ((void*)-1)

// clone3
#define CLONE_VM      0x00000100
#define CLONE_FS      0x00000200
#define CLONE_FILES   0x00000400
#define CLONE_SIGHAND 0x00000800
#define CLONE_THREAD  0x00010000
#define CLONE_PARENT_SETTID 0x00100000
#define CLONE_CHILD_CLEARTID 0x00200000

typedef struct {
  uint64_t flags;
  uint64_t pidfd;
  uint64_t child_tid;
  uint64_t parent_tid;
  uint64_t exit_signal;
  uint64_t stack;
  uint64_t stack_size;
  uint64_t tls;
  uint64_t set_tid;
  uint64_t set_tid_size;
  uint64_t cgroup;
} clone_args;

// io uring
typedef struct {
  uint32_t head;
  uint32_t tail;
  uint32_t ring_mask;
  uint32_t ring_entries;
  uint32_t flags;
  uint32_t dropped;
  uint32_t array;
  uint32_t resv1;
  uint64_t user_addr;
} io_sqring_offsets;

typedef struct {
  u32 head;
  u32 tail;
  u32 ring_mask;
  u32 ring_entries;
  u32 overflow;
  u32 cqes;
  u32 flags;
  u32 resv1;
  u64 user_addr;
} io_cqring_offsets;

typedef struct {
  uint32_t sq_entries;
  uint32_t cq_entries;
  uint32_t flags;
  uint32_t sq_thread_cpu;
  uint32_t sq_thread_idle;
  uint32_t features;
  uint32_t wq_fd;
  uint32_t resv[3];
  io_sqring_offsets sq_off;
  io_cqring_offsets cq_off;
} io_uring_params;

typedef struct {
  u8 opcode;
  u8 flags;
  u16 ioprio;
  i32 fd;

  union {
    u64 off;
    u64 addr2;
    struct {
      u32 cmd_op;
      u32 pad1;
    };
  };

  union {
    u64 addr;
    u64 splice_off_in;
    struct {
      u32 level;
      u32 optname;
    };
  };

  u32 len;

  union {
    u32 rw_flags;
    u32 fsync_flags;
    u16 poll_events;
    u32 poll32_events;
    u32 sync_range_flags;
    u32 msg_flags;
    u32 timeout_flags;
    u32 accept_flags;
    u32 cancel_flags;
    u32 open_flags;
    u32 statx_flags;
    u32 fadvise_advice;
    u32 splice_flags;
    u32 rename_flags;
    u32 unlink_flags;
    u32 hardlink_flags;
    u32 xattr_flags;
    u32 msg_ring_flags;
    u32 uring_cmd_flags;
    u32 waitid_flags;
    u32 futex_flags;
    u32 install_fd_flags;
    u32 nop_flags;
    u32 pipe_flags;
  };

  u64 user_data;

  union {
    u16 buf_index;
    u16 buf_group;
  } __attribute__((packed));

  u16 personality;

  union {
    i32 splice_fd_in;
    u32 file_index;
    u32 optlen;
    struct {
      u16 addr_len;
      u16 pad3[1];
    };
  };
  union {
    struct {
      u64 addr3;
      u64 pad2[1];
    };
    u64 optval;
    u8 cmd[0];
  };
} io_uring_sqe;

typedef struct {
  u64 user_data;
  i32 res;
  u32 flags;
} io_uring_cqe;

enum io_uring_op {
  IORING_OP_NOP,
  IORING_OP_READV,
  IORING_OP_WRITEV,
  IORING_OP_FSYNC,
  IORING_OP_READ_FIXED,
  IORING_OP_WRITE_FIXED,
  IORING_OP_POLL_ADD,
  IORING_OP_POLL_REMOVE,
  IORING_OP_SYNC_FILE_RANGE,
  IORING_OP_SENDMSG,
  IORING_OP_RECVMSG,
  IORING_OP_TIMEOUT,
  IORING_OP_TIMEOUT_REMOVE,
  IORING_OP_ACCEPT,
  IORING_OP_ASYNC_CANCEL,
  IORING_OP_LINK_TIMEOUT,
  IORING_OP_CONNECT,
  IORING_OP_FALLOCATE,
  IORING_OP_OPENAT,
  IORING_OP_CLOSE,
  IORING_OP_FILES_UPDATE,
  IORING_OP_STATX,
  IORING_OP_READ,
  IORING_OP_WRITE,
  IORING_OP_FADVISE,
  IORING_OP_MADVISE,
  IORING_OP_SEND,
  IORING_OP_RECV,
  IORING_OP_OPENAT2,
  IORING_OP_EPOLL_CTL,
  IORING_OP_SPLICE,
  IORING_OP_PROVIDE_BUFFERS,
  IORING_OP_REMOVE_BUFFERS,
  IORING_OP_TEE,
  IORING_OP_SHUTDOWN,
  IORING_OP_RENAMEAT,
  IORING_OP_UNLINKAT,
  IORING_OP_MKDIRAT,
  IORING_OP_SYMLINKAT,
  IORING_OP_LINKAT,
  IORING_OP_MSG_RING,
  IORING_OP_FSETXATTR,
  IORING_OP_SETXATTR,
  IORING_OP_FGETXATTR,
  IORING_OP_GETXATTR,
  IORING_OP_SOCKET,
  IORING_OP_URING_CMD,
  IORING_OP_SEND_ZC,
  IORING_OP_SENDMSG_ZC,
  IORING_OP_READ_MULTISHOT,
  IORING_OP_WAITID,
  IORING_OP_FUTEX_WAIT,
  IORING_OP_FUTEX_WAKE,
  IORING_OP_FUTEX_WAITV,
  IORING_OP_FIXED_FD_INSTALL,
  IORING_OP_FTRUNCATE,
  IORING_OP_BIND,
  IORING_OP_LISTEN,
  IORING_OP_RECV_ZC,
  IORING_OP_EPOLL_WAIT,
  IORING_OP_READV_FIXED,
  IORING_OP_WRITEV_FIXED,
  IORING_OP_PIPE,
  IORING_OP_NOP128,
  IORING_OP_URING_CMD128,
};

#define IORING_FEAT_SINGLE_MMAP    0x0001

#define IORING_ENTER_GETEVENTS     0x0001

#define IORING_OFF_SQ_RING 0ULL
#define IORING_OFF_CQ_RING 0x8000000ULL
#define IORING_OFF_SQES    0x10000000ULL


#define IORING_ACCEPT_MULTISHOT 0x01
