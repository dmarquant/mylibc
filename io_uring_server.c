#include "syscall.h"
#include "format.h"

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


typedef struct {
  i32 fd;

  u32* sring_tail;
  u32* sring_mask;
  u32* sring_array;

  u32* cring_head;
  u32* cring_tail;
  u32* cring_mask;

  io_uring_sqe* sqes;
  io_uring_cqe* cqes;
} IoUring;

void submit(IoUring* ring, io_uring_sqe sqe) {
  u32 tail = *ring->sring_tail;
  u32 index = tail & *ring->sring_mask;

  ring->sqes[index] = sqe;
  ring->sring_array[index] = index;
  tail++;

  __atomic_store_n(ring->sring_tail, tail, __ATOMIC_RELEASE);
}

io_uring_cqe nextCompletion(IoUring* ring) {
  io_uring_cqe cqe = {};

  u32 tail = __atomic_load_n(ring->cring_tail, __ATOMIC_ACQUIRE);
  u32 head = *ring->cring_head;

  if (head == tail) {
    fatalError("no completion available");
  }

  cqe = ring->cqes[head & (*ring->cring_mask)];

  head++;
  __atomic_store_n(ring->cring_head, head, __ATOMIC_RELEASE);

  return cqe;
}

io_uring_cqe submitAndWait(IoUring* ring, io_uring_sqe sqe) {
  submit(ring, sqe);

  long res = sys_io_uring_enter(ring->fd, 1, 1, IORING_ENTER_GETEVENTS, 0);
  checkSyscall(res, "Submission of SQE failed");

  return nextCompletion(ring);
}

io_uring_cqe waitForCompletion(IoUring* ring) {
  long res = sys_io_uring_enter(ring->fd, 0, 1, IORING_ENTER_GETEVENTS, 0);
  checkSyscall(res, "Submission of SQE failed");

  return nextCompletion(ring);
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

__attribute__((force_align_arg_pointer))
void _start() {
  io_uring_params params = {};

  long ring_fd = sys_io_uring_setup(10, &params);
  checkSyscall(ring_fd, "Failed to setup io uring");

  if (!(params.features & IORING_FEAT_SINGLE_MMAP)) {
    fatalError("Need single mmap, please update your kernel");
  }

  // With single mmap the ring contains both ring buffers. Therefore the size is the maximum of the
  // two. 
  u64 sq_size = params.sq_off.array + params.sq_entries * sizeof(u32);
  u64 cq_size = params.cq_off.cqes + params.cq_entries * sizeof(io_uring_cqe);
  u64 ring_size = (sq_size < cq_size) ? cq_size : sq_size;

  void* ptr = sys_mmap(0, ring_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, ring_fd, IORING_OFF_SQ_RING);
  io_uring_sqe* sqes = sys_mmap(0, params.sq_entries * sizeof(io_uring_sqe), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, ring_fd, IORING_OFF_SQES);
  if (ptr == MAP_FAILED || sqes == MAP_FAILED) {
    fatalError("failed to mmap io uring regions");
  }

  IoUring ring = {
    .fd = ring_fd
  };
  ring.sring_tail = ptr + params.sq_off.tail;
  ring.sring_mask = ptr + params.sq_off.ring_mask;
  ring.sring_array = ptr + params.sq_off.array;

  ring.cring_head = ptr + params.cq_off.head;
  ring.cring_tail = ptr + params.cq_off.tail;
  ring.cring_mask = ptr + params.cq_off.ring_mask;

  ring.sqes = sqes;
  ring.cqes = ptr + params.cq_off.cqes;

  io_uring_sqe socket_sqe = {
    .opcode = IORING_OP_SOCKET,
    .fd = AF_INET,
    .off = SOCK_STREAM,
  };
  io_uring_cqe completion = submitAndWait(&ring, socket_sqe);

  i32 sock_fd = completion.res;
  checkSyscall(sock_fd, "failed to create socket");

  printf("Sock fd: %d\n", sock_fd);

  sockaddr_in addr = {
    .sin_family = AF_INET,
    .sin_port = bswap16(8002),
    .sin_addr = bswap32(INADDR_LOOPBACK),
  };

  io_uring_sqe bind_sqe = {
    .opcode = IORING_OP_BIND,
    .fd = sock_fd,
    .addr = (u64)&addr,
    .addr2 = sizeof(addr),
  };
  completion = submitAndWait(&ring, bind_sqe);
  checkSyscall(completion.res, "failed to bind");

  io_uring_sqe listen_sqe = {
    .opcode = IORING_OP_LISTEN,
    .fd = sock_fd,
    .len = 64,
  }; 
  completion = submitAndWait(&ring, listen_sqe);
  checkSyscall(completion.res, "failed to listen");

  sockaddr_in addr_client = {};
  u32 addr_len = 0;
  io_uring_sqe accept_sqe = {
    .opcode = IORING_OP_ACCEPT,
    .ioprio = IORING_ACCEPT_MULTISHOT,
    .fd = sock_fd,
    .addr = (u64)&addr_client,
    .addr2 = (u64)&addr_len,
  };

  completion = submitAndWait(&ring, accept_sqe);
  checkSyscall(completion.res, "failed to accept incoming connection");

  while (1) {
    printf("Got a new connection!\n");

    completion = waitForCompletion(&ring);
    checkSyscall(completion.res, "failed to accept incoming connection");
  }

  sys_exit(0);
}
