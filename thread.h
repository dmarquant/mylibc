#pragma once
#include "syscall.h"


typedef struct {
  _Alignas(4) int32_t child_tid;
  int32_t tid;
  void* (*start_routine) (void*);
  void* arg;
} Thread;

Thread* launchThread(void* (*start_routine) (void*), void* arg) {
  const size_t PAGE_SIZE = 4096;

  // TODO: Allow configuring the stack size
  const size_t STACK_SIZE = 4096 * 4096;
  void* threadmem = sys_mmap(0, STACK_SIZE + PAGE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
  if (!threadmem) {
    return 0;
  }

  Thread* thread = threadmem;
  thread->child_tid = 1;
  thread->start_routine = start_routine;
  thread->arg = arg;

  void* stackmem = threadmem + PAGE_SIZE;

  clone_args args = {
    .flags        = CLONE_FILES | CLONE_FS | CLONE_VM | CLONE_SIGHAND |
                    CLONE_THREAD | CLONE_CHILD_CLEARTID,
    .exit_signal  = 0,
    .stack        = (uint64_t)stackmem,
    .stack_size   = STACK_SIZE,
    .child_tid    = (uint64_t)&thread->child_tid,
  };

  long res = sys_clone3(&args, sizeof(args));
  if (res < 0) {
    sys_munmap(threadmem, STACK_SIZE + PAGE_SIZE);
    return 0;
  } else if (res == 0) {
    thread->start_routine(thread->arg);
    sys_exit(0);
  } else {
    thread->tid = res;
  }

  return thread;
}

void joinThread(Thread* thread) {
  for (;;) {
    int tid = __atomic_load_n(&thread->child_tid, __ATOMIC_ACQUIRE);
    if (tid == 0) break;

    // TODO: Futex wait or backoff
    __builtin_ia32_pause();
  }
  const size_t PAGE_SIZE = 4096;
  const size_t STACK_SIZE = 4096 * 4096;
  sys_munmap(thread, PAGE_SIZE + STACK_SIZE);
}
