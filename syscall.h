#pragma once
#include "types.h"
#include "systypes.h"

/// x86_64: syscall calling conventions
/// 
/// syscall# | rax 
/// arg1     | rdi 
/// arg2     | rsi 
/// arg3     | rdx 
/// arg4     | r10 
/// arg5     | r8  
/// arg6     | r9  

static inline long syscall1(int num, long arg0) {
  register long rax asm("rax") = num;
  register long rdi asm("rdi") = arg0;
  asm volatile(
      "syscall"
      : "+r" (rax)
      : "r" (rdi)
      : "rcx", "r11", "memory"
  );
  return rax;
}

static inline long syscall3(int num, long arg0, long arg1, long arg2) {
  register long rax asm("rax") = num;
  register long rdi asm("rdi") = arg0;
  register long rsi asm("rsi") = arg1;
  register long rdx asm("rdx") = arg2;
  asm volatile(
      "syscall"
      : "+r" (rax)
      : "r" (rdi), "r" (rsi), "r" (rdx)
      : "rcx", "r11", "memory"
  );
  return rax;
}

static inline long sys_read(unsigned int fd, char* buf, size_t count) {
  return syscall3(0, fd, (long)buf, count);
}
static inline long sys_write(unsigned int fd, const char* buf, size_t count) {
  return syscall3(1, fd, (long)buf, count);
}
static inline long sys_socket(int family, int type, int protocol) {
  return syscall3(41, family, type, protocol);
}
static inline long sys_connect(int fd, void* address, int addrlen) {
  return syscall3(42, fd, (long)address, addrlen);
}
static inline long sys_sendmsg(int fd, const msghdr* msg, int flags) {
  return syscall3(46, fd, (long)msg, flags);
}
static inline long sys_recvmsg(int fd, msghdr* msg, int flags) {
  return syscall3(47, fd, (long)msg, flags);
}
static inline long sys_exit(int error_code) {
  return syscall1(60, error_code);
}

