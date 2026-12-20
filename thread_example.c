#include "thread.h"
#include "format.h"

void* sayHello(void*) {
  printf("Hello from another thread!\n");
  return 0;
}

void _start() {
  Thread* thread = launchThread(sayHello, 0);
  if (!thread) {
    printf("Failed to create thread\n");
    sys_exit(1);
  }

  sys_exit(0);
}
