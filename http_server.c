#include "format.h"
#include "syscall.h"
#include "thread.h"

#define NUM_CONNECTIONS 4

void fatalError(const char* message) {
  printf("[E] Fatal: %s\n", message);
  sys_exit(1);
}

void checkSyscall(long result, const char* message) {
  if (result < 0) {
    printf("[E] Syscall (%ld): %s\n", result, message);
    sys_exit(result);
  }
}

u16 bswap16(u16 x) {
    return (u16)((x << 8) | (x >> 8));
}

u32 bswap32(u32 x) {
    return ((x & 0x000000FFu) << 24) |
           ((x & 0x0000FF00u) << 8)  |
           ((x & 0x00FF0000u) >> 8)  |
           ((x & 0xFF000000u) >> 24);
}

typedef struct {
  int num;
  int sock_fd;
} ThreadArg;

void* handleConnection(void* arg) {
  ThreadArg* thread_arg = arg;

  for (;;) {
    int peer_fd = sys_accept4(thread_arg->sock_fd, 0, 0, 0);
    checkSyscall(peer_fd, "failed to accept");

    printf("T[%d]: Got a new connection\n", thread_arg->num);
  }

  return 0;
}

__attribute__((force_align_arg_pointer))
void _start() {
  int sock_fd = sys_socket(AF_INET, SOCK_STREAM, 0);
  checkSyscall(sock_fd, "failed to create socket");

  sockaddr_in addr = {
    .sin_family = AF_INET,
    .sin_port = bswap16(8002),
    .sin_addr = bswap32(INADDR_LOOPBACK),
  };
  checkSyscall(sys_bind(sock_fd, &addr, sizeof(addr)), "failed to bind");
  checkSyscall(sys_listen(sock_fd, 64), "failed to listen");


  ThreadArg args[NUM_CONNECTIONS] = {};
  for (int t = 0; t < NUM_CONNECTIONS; t++) {
    args[t].num = t;
    args[t].sock_fd = sock_fd;
  }

  Thread* threads[NUM_CONNECTIONS] = {};
  for (int t = 0; t < NUM_CONNECTIONS; t++) {
    threads[t] = launchThread(handleConnection, &args[t]);
  }

  for (int t = 0; t < NUM_CONNECTIONS; t++) {
    joinThread(threads[t]);
  }

  sys_exit(0);
}

