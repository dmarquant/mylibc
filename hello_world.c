#include "format.h"
#include "syscall.h"


void _start() {
  puts("Hello, world!");
  sys_exit(0);
}
