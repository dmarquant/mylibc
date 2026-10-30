#include "syscall.h"
#include "systypes.h"


int printf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

int puts(const char* string) {
  int ix = 0;
  while (string[ix]) ix++;

  // TODO: Avoid the second syscall by buffering
  sys_write(1, string, ix);
  sys_write(1, "\n", 1);
  return ix+1;
}

int format_int(char* output, unsigned long num) {
  int ix = 0;
  do {
    char digit = '0' + (num % 10);
    output[ix] = digit;
    num /= 10;
    ix++;
  } while (num);

  for (int i = 0; i < ix/2; i++) {
    char tmp = output[i];
    output[i] = output[ix-i-1];
    output[ix-i-1] = tmp;
  }
  return ix;
}

int printf(const char* fmt, ...) {
  __builtin_va_list list;
  __builtin_va_start(list, fmt);

  // TODO: Buffer the output

  int ix = 0;

  int wp = 0;
  char output_buffer[2048];

#define FLUSH() \
  sys_write(1, output_buffer, wp); \
  wp = 0;

#define ENSURE_CAPACITY(capacity) \
  if (sizeof(output_buffer) - wp < capacity) { \
    sys_write(1, output_buffer, wp); \
    wp = 0; \
  }


  for (;;) {
    if (fmt[ix] == 0) {
      break;
    } else if (fmt[ix] == '%') {
      ix++;

      // length modifiers
      int byte_size = 4;
      switch (fmt[ix]) {
        case '0':
          FLUSH()
          __builtin_va_end(list);
          return 0;
          break;

        case 'h':
          ix++;
          if (fmt[ix] == 'h') {
            byte_size = 1;
            ix++;
          } else {
            byte_size = 2;
          }
          break;

        case 'l':
          byte_size = 8;
          ix++;
          if (fmt[ix] == 'l') {
            ix++;
          }
          break;

        case 'j':
        case 'z':
        case 't':
          byte_size = 8;
          ix++;
          break;
      }

      switch (fmt[ix]) {
        case '0':
          FLUSH()
          __builtin_va_end(list);
          return 0;

        case 'd':
          {
            ENSURE_CAPACITY(20);
            long d = (byte_size <= 4) ? __builtin_va_arg(list, int) : __builtin_va_arg(list, long); 

            if (d < 0) {
              output_buffer[wp++] = '-';
              d = -d;
            }
            wp += format_int(output_buffer + wp, d);
            ix++;
          }
          break;
        case 'u':
          {
            ENSURE_CAPACITY(20);
            // TODO: Check capacity first
            unsigned long u = (byte_size <= 4) ? __builtin_va_arg(list, unsigned int) : __builtin_va_arg(list, unsigned long); 
            wp += format_int(output_buffer + wp, u);
            ix++;
          }
          break;

        case 's':
          {
            ix++;
            const char* s = __builtin_va_arg(list, char*);
            while (*s) {
              ENSURE_CAPACITY(1);
              output_buffer[wp++] = *s++;
            }
          }
          break;
      }

    } else {
      ENSURE_CAPACITY(1);
      output_buffer[wp++] = fmt[ix++];
    }
  }

  FLUSH()
  __builtin_va_end(list);

#undef FLUSH
  return 0;
}

void _start() {
    sys_write(1, "Hello, inline assembly syscall!\n", 32);

    printf("H\n");
    printf("Hello printf!\n");
    printf("Some large number: %u, wow\n", 34452324);
    printf("Size of int: %u!!!!\n", (unsigned int)sizeof(int));
    printf("Size of size_t: %u!\n", (unsigned int)sizeof(size_t));

    printf("some int: %d, some negative int: %d\n", 3424, -1313);
    printf("char: %hhd, short: %hd, long: %ld\n", 220, 24023, 341514352134125123);

    printf("int64 range: [%ld ; %ld]\n", -9223372036854775807L - 1L, 9223372036854775807L);
    printf("uint64 range: [%lu ; %lu]\n", 0LU, 18446744073709551615LU);

    printf("The name is '%s'\n", "Dennis");

    sockaddr_un addr = {0};
    addr.sun_family = AF_LOCAL;
    __builtin_memcpy(addr.sun_path, "/run/user/1000", sizeof("/run/user/1000"));

    int sock = sys_socket(AF_LOCAL, SOCK_STREAM, 0);
    int conn = sys_connect(sock, &addr, sizeof(addr));
    if (conn != -1) {
      printf("Connected to socket!\n");
    }

    sys_exit(0);
}
