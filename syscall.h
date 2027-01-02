#pragma once
#include "types.h"
#include "systypes.h"

#define ALWAYS_INLINE static __attribute__((always_inline)) inline

/// x86_64: syscall calling conventions
/// 
/// syscall# | rax 
/// arg1     | rdi 
/// arg2     | rsi 
/// arg3     | rdx 
/// arg4     | r10 
/// arg5     | r8  
/// arg6     | r9  

ALWAYS_INLINE long syscall1(int num, long arg0) {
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

ALWAYS_INLINE long syscall2(int num, long arg0, long arg1) {
  register long rax asm("rax") = num;
  register long rdi asm("rdi") = arg0;
  register long rsi asm("rsi") = arg1;
  asm volatile(
      "syscall"
      : "+r" (rax)
      : "r" (rdi), "r" (rsi)
      : "rcx", "r11", "memory"
  );
  return rax;
}

ALWAYS_INLINE long syscall3(int num, long arg0, long arg1, long arg2) {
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

ALWAYS_INLINE long syscall4(int num, long arg0, long arg1, long arg2, long arg3) {
  register long rax asm("rax") = num;
  register long rdi asm("rdi") = arg0;
  register long rsi asm("rsi") = arg1;
  register long rdx asm("rdx") = arg2;
  register long r10 asm("r10") = arg3;
  asm volatile(
      "syscall"
      : "+r" (rax)
      : "r" (rdi), "r" (rsi), "r" (rdx), "r" (r10)
      : "rcx", "r11", "memory"
  );
  return rax;
}


ALWAYS_INLINE long syscall5(int num, long arg0, long arg1, long arg2, long arg3, long arg4) {
  register long rax asm("rax") = num;
  register long rdi asm("rdi") = arg0;
  register long rsi asm("rsi") = arg1;
  register long rdx asm("rdx") = arg2;
  register long r10 asm("r10") = arg3;
  register long r8  asm("r8")  = arg4;
  asm volatile(
      "syscall"
      : "+r" (rax)
      : "r" (rdi), "r" (rsi), "r" (rdx), "r" (r10), "r" (r8)
      : "rcx", "r11", "memory"
  );
  return rax;
}

ALWAYS_INLINE long syscall6(int num, long arg0, long arg1, long arg2, long arg3, long arg4, long arg5) {
  register long rax asm("rax") = num;
  register long rdi asm("rdi") = arg0;
  register long rsi asm("rsi") = arg1;
  register long rdx asm("rdx") = arg2;
  register long r10 asm("r10") = arg3;
  register long r8  asm("r8")  = arg4;
  register long r9  asm("r9")  = arg5;
  asm volatile(
      "syscall"
      : "+r" (rax)
      : "r" (rdi), "r" (rsi), "r" (rdx), "r" (r10), "r" (r8), "r" (r9)
      : "rcx", "r11", "memory"
  );
  return rax;
}

ALWAYS_INLINE void sys_exit(int error_code) __attribute__((noreturn));

ALWAYS_INLINE long sys_read(unsigned int fd, char* buf, size_t count) {
  return syscall3(0, fd, (long)buf, count);
}
ALWAYS_INLINE long sys_write(unsigned int fd, const char* buf, size_t count) {
  return syscall3(1, fd, (long)buf, count);
}
ALWAYS_INLINE long sys_open(const char* filename, int flags, int mode) {
  return syscall3(2, (long)filename, flags, mode);
}
ALWAYS_INLINE long sys_close(int fd) {
  return syscall1(3, fd);
}
ALWAYS_INLINE long sys_readv(unsigned int fd, const iovec* vec, unsigned long vlen) {
  return syscall3(19, fd, (long)vec, vlen);
}
ALWAYS_INLINE long sys_writev(unsigned int fd, const iovec* vec, unsigned long vlen) {
  return syscall3(20, fd, (long)vec, vlen);
}
ALWAYS_INLINE long sys_socket(int family, int type, int protocol) {
  return syscall3(41, family, type, protocol);
}
ALWAYS_INLINE long sys_connect(int fd, void* address, int addrlen) {
  return syscall3(42, fd, (long)address, addrlen);
}
ALWAYS_INLINE long sys_sendmsg(int fd, const msghdr* msg, int flags) {
  return syscall3(46, fd, (long)msg, flags);
}
ALWAYS_INLINE long sys_recvmsg(int fd, msghdr* msg, int flags) {
  return syscall3(47, fd, (long)msg, flags);
}

ALWAYS_INLINE long sys_shutdown(int fd, int how) {
  return syscall2(48, fd, how);
}

ALWAYS_INLINE long sys_bind(int fd, void* addr, int addrlen) {
  return syscall3(49, fd, (long)addr, addrlen);
}

ALWAYS_INLINE long sys_listen(int fd, int backlog) {
  return syscall2(50, fd, backlog);
}

ALWAYS_INLINE long sys_memfd_create(const char* name, unsigned int flags) {
  return syscall2(319, (long)name, flags);
}
ALWAYS_INLINE void* sys_mmap(void* addr, size_t length, int prot, int flags, int fd, long offset) {
  return (void*)syscall6(9, (long)addr, length, prot, flags, fd, offset);
}
ALWAYS_INLINE long sys_munmap(void* addr, size_t length) {
  return syscall2(11, (long)addr, length);
}
ALWAYS_INLINE long sys_ftruncate(unsigned int fd, off_t length) {
  return syscall2(77, fd, length);
}
ALWAYS_INLINE void sys_exit(int error_code) {
  syscall1(60, error_code);
  __builtin_unreachable();
}

ALWAYS_INLINE long sys_openat(int fd, const char* filename, int flags, int mode) {
  return syscall4(257, fd, (long)filename, flags, mode);
}

ALWAYS_INLINE long sys_accept4(int fd, void* peer_address, int* peer_addrlen, int flags) {
  return syscall4(288, fd, (long)peer_address, (long)peer_addrlen, flags);
}

ALWAYS_INLINE long sys_io_uring_setup(uint32_t entries, io_uring_params* params) {
  return syscall2(425, entries, (long)params);
}

ALWAYS_INLINE long sys_io_uring_enter(unsigned int fd, unsigned int to_submit, unsigned int min_complete, unsigned int flags, unsigned long* sig) {
  // TODO: Figure this out exactly
  return syscall6(426, fd, to_submit, min_complete, flags, (long)sig, 0);
}

ALWAYS_INLINE long sys_clone3(clone_args* args, size_t args_size) {
  return syscall2(435, (long)args, args_size);
}

#undef ALWAYS_INLINE
