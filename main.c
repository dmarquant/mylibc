#include "syscall.h"


int printf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

int puts(const char* string) {
  int ix = 0;
  while (string[ix]) ix++;

  // TODO: Avoid the second syscall by buffering
  sys_write(1, string, ix);
  sys_write(1, "\n", 1);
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

  int const_start = -1;

  for (;;) {
    if (fmt[ix] == 0) {
      if (const_start != -1) {
        sys_write(1, fmt + const_start, ix - const_start);
        const_start = -1;
      }
      break;
    } else if (fmt[ix] == '%') {
      if (const_start != -1) {
        sys_write(1, fmt + const_start, ix - const_start);
        const_start = -1;
      }
      ix++;

      // length modifiers
      int byte_size = 4;
      switch (fmt[ix]) {
        case '0':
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
          __builtin_va_end(list);
          return 0;
          break;

        case 'd':
          {
            char buffer[100];
            long d = (byte_size <= 4) ? __builtin_va_arg(list, int) : __builtin_va_arg(list, long); 

            if (d < 0) {
              buffer[0] = '-';
              int n = format_int(buffer + 1, -d);
              sys_write(1, buffer, n + 1);
            } else {
              int n = format_int(buffer, d);
              sys_write(1, buffer, n);
            }
            ix++;
          }
          break;
        case 'u':
          {
            char buffer[100];
            unsigned long u = __builtin_va_arg(list, unsigned int);
            int n = format_int(buffer, u);
            sys_write(1, buffer, n);
            ix++;
          }
          break;
      }

    } else {
      if (const_start == -1) {
        const_start = ix;
      }
      ix++;
    }
  }
  __builtin_va_end(list);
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

    sys_exit(0);
}
