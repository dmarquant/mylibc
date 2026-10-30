#include "syscall.h"
#include "format.h"

#include "string.h"

typedef struct {
  int fd;

  int rrp, rwp;
  char rbuffer[8192];

  int wrp, wwp;
  char wbuffer[8192];
} WaylandConnection;

void WaylandConnection_init(WaylandConnection* c, int fd) {
  c->fd = fd;
  c->rrp = 0;
  c->rwp = 0;
  c->wrp = 0;
  c->wwp = 0;
}

void WaylandConnection_send_uint(WaylandConnection* c, uint32_t uint) {
  // TODO: Flush if no space left

  __builtin_memcpy(c->wbuffer + c->wwp, &uint, sizeof(uint));
  c->wwp += sizeof(uint);
}

void WaylandConnection_send_header(WaylandConnection* c, uint32_t obj, uint16_t op, uint16_t len) {
  WaylandConnection_send_uint(c, obj);
  WaylandConnection_send_uint(c, len << 16 | op);
}

void WaylandConnection_send_string(WaylandConnection* c, String s) {
  // TODO: flush if no space left
  uint32_t len = s.len + 1;
  uint32_t padded_len = (len + 3) & ~(uint32_t)3;
  WaylandConnection_send_uint(c, len);

  for (int i = 0; i < s.len; i++) {
    c->wbuffer[c->wwp++] = s.data[i];
  }
  for (int i = s.len; i < padded_len; i++) {
    c->wbuffer[c->wwp++] = 0;
  }
}

void WaylandConnection_send_bind(WaylandConnection* c, uint32_t name, String interface, uint32_t version, uint32_t newid) {
  uint32_t padded_len = (interface.len + 4) & ~(uint32_t)3;
  // header + name + string length + padded string + version + new id
  uint32_t msglen = 8 + 4 + 4 + padded_len + 4 + 4;

  WaylandConnection_send_header(c, 2, 0, msglen);
  WaylandConnection_send_uint(c, name);
  WaylandConnection_send_string(c, interface);
  WaylandConnection_send_uint(c, version);
  WaylandConnection_send_uint(c, newid);
}

void WaylandConnection_flush(WaylandConnection* c) {
  // TODO: Do proper ring buffer
  iovec iov = {
    .iov_base = c->wbuffer + c->wrp,
    .iov_len = c->wwp - c->wrp,
  };
  msghdr mhdr = {0};
  mhdr.msg_iov = &iov;
  mhdr.msg_iovlen = 1;

  // TODO: Loop in case of EINTR
  long nsent = sys_sendmsg(c->fd, &mhdr, 0);
  // TODO: Check errors
  // TODO: Wrap around
  c->wrp += nsent;    
}

void WaylandConnection_ensure_bytes_available(WaylandConnection* c, size_t size) {
  // TODO: Check if capacity can actually hold size
  while (c->rwp - c->rrp < size) {
    iovec iov = {
      .iov_base = c->rbuffer + c->rwp,
      .iov_len = sizeof(c->rbuffer) - c->rwp
    };
    msghdr mhdr = {
      .msg_iov = &iov,
      .msg_iovlen = 1,
    };

    long nread = sys_recvmsg(c->fd, &mhdr, 0);
    c->rwp += nread;
  }
}

void WaylandConnection_skip_bytes(WaylandConnection* c, size_t size) {
  WaylandConnection_ensure_bytes_available(c, size);
  c->rrp += size;
}

void WaylandConnection_read_uint(WaylandConnection* c, uint32_t* uint) {
  WaylandConnection_ensure_bytes_available(c, sizeof(*uint));

  __builtin_memcpy(uint, c->rbuffer + c->rrp, sizeof(*uint));
  c->rrp += sizeof(*uint);
}

void WaylandConnection_read_string(WaylandConnection* c, String* s) {
  uint32_t len;
  WaylandConnection_read_uint(c, &len);

  // len includes the null terminator, and the string is padded to 4 bytes.
  uint32_t padded_len = (len + 3) & ~(uint32_t)3;
  WaylandConnection_ensure_bytes_available(c, padded_len);

  // TODO: shift over string if on ring buffer boundary

  s->len = len-1;
  s->data = c->rbuffer + c->rrp;
  c->rrp += padded_len;
}

// The kernel enters _start with a 16-byte aligned stack, but the SysV ABI
// gives functions an 8-byte offset (the call return address). Realign it so
// callees don't fault on aligned SSE spills such as msghdr initialization.
__attribute__((force_align_arg_pointer))
void _start() {
    sockaddr_un addr = {0};
    addr.sun_family = AF_LOCAL;
    __builtin_memcpy(addr.sun_path, "/run/user/1000/wayland-0", sizeof("/run/user/1000/wayland-0"));

    int sock = sys_socket(AF_LOCAL, SOCK_STREAM, 0);
    int conn = sys_connect(sock, &addr, sizeof(addr));
    if (conn == -1) {
      printf("Failed connecting to socket!\n");
      sys_exit(1);
    }

    uint32_t next_id = 2;

    WaylandConnection c = {0};
    WaylandConnection_init(&c, sock);

    WaylandConnection_send_header(&c, 1, 1, 12);
    WaylandConnection_send_uint(&c, next_id++);
    
    WaylandConnection_send_header(&c, 1, 0, 12);
    WaylandConnection_send_uint(&c, next_id++);

    WaylandConnection_flush(&c);

    String wl_seat_interface = STRING_FROM_CONST("wl_seat");
    String wl_compositor_interface = STRING_FROM_CONST("wl_compositor");
    String wl_shm_interface = STRING_FROM_CONST("wl_shm");
    String xdg_wm_base_interface = STRING_FROM_CONST("xdg_wm_base");
    String zxdg_decoration_manager_v1_interface = STRING_FROM_CONST("zxdg_decoration_manager_v1");

    uint32_t wl_seat, wl_compositor, wl_shm, xdg_wm_base, zxdg_decoration_manager_v1;
    uint32_t wl_surface, xdg_surface;

    for (;;) {
      uint32_t test;
      WaylandConnection_read_uint(&c, &test);

      uint32_t lenop;
      WaylandConnection_read_uint(&c, &lenop);
      uint32_t len = lenop >> 16;
      uint32_t op = lenop & 0xffff;

      if (test == 3) {
        uint32_t data;
        WaylandConnection_read_uint(&c, &data);
        break;
      }

      uint32_t name;
      WaylandConnection_read_uint(&c, &name);

      String interface_name;
      WaylandConnection_read_string(&c, &interface_name);

      uint32_t version;
      WaylandConnection_read_uint(&c, &version);

      if (String_equal(wl_seat_interface, interface_name))
      {
        wl_seat = next_id++;
        printf("Binding wl_seat to %u\n", wl_seat);
        WaylandConnection_send_bind(&c, name, wl_seat_interface, version, wl_seat);
      }
      else if (String_equal(wl_compositor_interface, interface_name))
      {
        wl_compositor = next_id++;
        printf("Binding wl_compositor to %u\n", wl_compositor);
        WaylandConnection_send_bind(&c, name, interface_name, version, wl_compositor);

        wl_surface = next_id++;
        printf("Requesting new surface: %u\n", wl_surface);
        WaylandConnection_send_header(&c, wl_compositor, 0, 12);
        WaylandConnection_send_uint(&c, wl_surface);
      }
      else if (String_equal(wl_shm_interface, interface_name))
      {
        wl_shm = next_id++;
        printf("Binding wl_shm to %u\n", wl_shm);
        WaylandConnection_send_bind(&c, name, interface_name, version, wl_shm);

        //wl_shm_pool = next_id++;
        //printf("Requesting shm pool: %u\n", wl_shm_pool);
        // TODO: Need ancillary data
      }
      else if (String_equal(xdg_wm_base_interface, interface_name))
      {
        xdg_wm_base = next_id++;
        printf("Binding xdg_wm_base to %u\n", xdg_wm_base);
        WaylandConnection_send_bind(&c, name, interface_name, version, xdg_wm_base);
      }
      else if (String_equal(zxdg_decoration_manager_v1_interface, interface_name))
      {
        zxdg_decoration_manager_v1 = next_id++;
        printf("Binding zxdg_decoration_manager_v1 to %u\n", zxdg_decoration_manager_v1);
        WaylandConnection_send_bind(&c, name, interface_name, version, zxdg_decoration_manager_v1);
      }
    }

    xdg_surface = next_id++;
    WaylandConnection_send_header(&c, xdg_wm_base, 2, 16);
    WaylandConnection_send_uint(&c, xdg_surface);
    WaylandConnection_send_uint(&c, wl_surface);

    uint32_t xdg_toplevel = next_id++;
    WaylandConnection_send_header(&c, xdg_surface, 1, 12);
    WaylandConnection_send_uint(&c, xdg_toplevel);

    WaylandConnection_send_header(&c, 1, 0, 12);

    uint32_t sync = next_id++;
    WaylandConnection_send_uint(&c, sync);
    WaylandConnection_flush(&c);

    {
      uint32_t test;
      WaylandConnection_read_uint(&c, &test);

      uint32_t lenop;
      WaylandConnection_read_uint(&c, &lenop);
      uint32_t len = lenop >> 16;
      uint32_t op = lenop & 0xffff;

      uint32_t id;
      WaylandConnection_read_uint(&c, &id);
      printf("Read %u, %u, %u, %u\n", test, op, len, id);
    }

    for (;;)
    {
      uint32_t test;
      WaylandConnection_read_uint(&c, &test);

      uint32_t lenop;
      WaylandConnection_read_uint(&c, &lenop);
      uint32_t len = lenop >> 16;
      uint32_t op = lenop & 0xffff;

      WaylandConnection_skip_bytes(&c, len - 8);

      if (test == sync) {
        break;
      }
      
      printf("Read %u, %u, %u\n", test, op, len);
    }
    sys_exit(0);
}
