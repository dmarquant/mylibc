#include "format.h"
#include "syscall.h"
#include "thread.h"
#include "string.h"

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

int hasCrLf(String string) {
  int ix = 1;
  while (ix < string.len) {
    if (string.data[ix] == '\n') {
      if (string.data[ix-1] == '\r') {
        return 1;
      } 
      ix += 2;
    } else if (string.data[ix] == '\r') {
      ix += 1;
    } else {
      ix += 2;
    }
  }

  return 0;
}

int isGet(String string) {
  if (string.len < 4) return 0;

  u32 first_bytes = *((u32*)string.data);
  return first_bytes == 0x20544547;
}

String getLocation(String string) {
  // TODO: assert isGet/hasCrLf
  
  String location = { .data = string.data + 3, .len = 1};
  *((char*)location.data) = '.';
  for (;;) {
    char c = location.data[location.len];
    if (c == '\r' || c == ' ' || c == '?') {
      return location;
    }
    location.len++;
  }
}

typedef struct {
  int num;
  int sock_fd;

  char buffer[4096 * 512];
} ThreadArg;

String not_found_response = STRING_FROM_CONST(
  "HTTP/1.1 404 Not Found\r\n"
  "Content-Type: text/html\r\n"
  "\r\n"
  "Resource not found"
);

String method_not_allowed_response = STRING_FROM_CONST(
  "HTTP/1.1 405 Method Not Allowed\r\n"
  "Content-Type: text/html\r\n"
  "\r\n"
  "Only GET is supported"
);

String found_header = STRING_FROM_CONST(
  "HTTP/1.1 200 Ok\r\n"
  "Content-Type: text/html\r\n"
  "\r\n"
);

void* handleConnection(void* arg) {
  ThreadArg* thread_arg = arg;

  for (;;) {
    int peer_fd = sys_accept4(thread_arg->sock_fd, 0, 0, 0);
    checkSyscall(peer_fd, "failed to accept");

    printf("T[%d]: Got a new connection\n", thread_arg->num);

    int received_bytes = 0;

    for (;;) {
      int ret = sys_read(peer_fd, thread_arg->buffer, sizeof(thread_arg->buffer) - received_bytes);
      if (ret < 0) {
        printf("Error while receiving: %d\n", ret);
        goto next_connection;
      } else if (ret == 0) {
        printf("No valid http request: %d\n", ret);
        goto next_connection;
      } else {
        received_bytes += ret;

        String request_string = { .len = received_bytes, .data = thread_arg->buffer };
        if (hasCrLf(request_string)) {
          break;
        }
      }
    }

    String request_string = { .len = received_bytes, .data = thread_arg->buffer };
    if (isGet(request_string)) {
      String location = getLocation(request_string);
      //printf("Location: %.*s\n", (int)location.len, location.data);

      *((char*)&location.data[location.len]) = 0;
      printf("Location: '%s'\n", location.data);

      int file_fd = sys_openat(AT_FDCWD, location.data, O_RDONLY, 0);
      if (file_fd < 0) {
        sys_write(peer_fd, not_found_response.data, not_found_response.len);
      } else {
        int nread = sys_read(file_fd, thread_arg->buffer, sizeof(thread_arg->buffer));
        // TODO: check errors

        sys_write(peer_fd, found_header.data, found_header.len);
        sys_write(peer_fd, thread_arg->buffer, nread);
        sys_close(file_fd);
      }
    } else {
      sys_write(peer_fd, method_not_allowed_response.data, method_not_allowed_response.len);
    }

next_connection:
    sys_close(peer_fd);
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

