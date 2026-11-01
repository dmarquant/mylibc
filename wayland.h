#include "syscall.h"
#include "format.h"
#include "string.h"


//
// communication primitives
//
#define WAYLAND_MAX_FDS 64

typedef struct {
  int fd;

  int rrp, rwp;
  char rbuffer[8192];

  int wrp, wwp;
  char wbuffer[8192];

  int frp, fwp;
  int fds[WAYLAND_MAX_FDS];
} WaylandConnection;

void WaylandConnection_init(WaylandConnection* c, int fd) {
  c->fd = fd;
  c->rrp = 0;
  c->rwp = 0;
  c->wrp = 0;
  c->wwp = 0;
  c->frp = 0;
  c->fwp = 0;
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

void WaylandConnection_send_fd(WaylandConnection* c, int fd) {
  // TODO: Flush if no space left
  c->fds[c->fwp++] = fd;
}

void WaylandConnection_flush(WaylandConnection* c) {
  // TODO: Do proper ring buffer
  iovec iov = {
    .iov_base = c->wbuffer + c->wrp,
    .iov_len = c->wwp - c->wrp,
  };

  union {
    cmsghdr align;
    char    data[CMSG_SPACE(sizeof(int) * WAYLAND_MAX_FDS)];
  } control = {0};

  msghdr mhdr = {0};
  mhdr.msg_iov = &iov;
  mhdr.msg_iovlen = 1;

  int fd_count = c->fwp - c->frp;
  if (fd_count > 0) {
    cmsghdr* cmsg = (cmsghdr*)control.data;
    cmsg->cmsg_len = CMSG_LEN(sizeof(int) * fd_count);
    cmsg->cmsg_level = SOL_SOCKET;
    cmsg->cmsg_type = SCM_RIGHTS;

    int* data = (int*)CMSG_DATA(cmsg);
    for (int i = 0; i < fd_count; i++) {
      data[i] = c->fds[c->frp + i];
    }

    mhdr.msg_control = control.data;
    mhdr.msg_controllen = CMSG_SPACE(sizeof(int) * fd_count);
  }

  // TODO: Loop in case of EINTR
  long nsent = sys_sendmsg(c->fd, &mhdr, 0);
  // TODO: Check errors
  // TODO: Wrap around
  c->wrp += nsent;

  if (nsent >= 0) {
    c->frp = c->fwp;
  }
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

//
// core protocol
//
#define WAYLAND_DISPLAY 1

#define WL_SHM_FORMAT_ARGB8888 0
#define WL_SHM_FORMAT_XRGB8888 1

String wl_seat_interface = STRING_FROM_CONST("wl_seat");
String wl_compositor_interface = STRING_FROM_CONST("wl_compositor");
String wl_shm_interface = STRING_FROM_CONST("wl_shm");

void WaylandConnection_get_global_registry(WaylandConnection* c, uint32_t registry) {
  WaylandConnection_send_header(c, WAYLAND_DISPLAY, 1, 12);
  WaylandConnection_send_uint(c, registry);
}

void WaylandConnection_sync(WaylandConnection* c, uint32_t callback) {
  WaylandConnection_send_header(c, WAYLAND_DISPLAY, 0, 12);
  WaylandConnection_send_uint(c, callback);
}


void WaylandConnection_send_bind(WaylandConnection* c, uint32_t registry, uint32_t name, String interface, uint32_t version, uint32_t newid) {
  uint32_t padded_len = (interface.len + 4) & ~(uint32_t)3;
  // header + name + string length + padded string + version + new id
  uint32_t msglen = 8 + 4 + 4 + padded_len + 4 + 4;

  WaylandConnection_send_header(c, registry, 0, msglen);
  WaylandConnection_send_uint(c, name);
  WaylandConnection_send_string(c, interface);
  WaylandConnection_send_uint(c, version);
  WaylandConnection_send_uint(c, newid);
}

void WaylandConnection_send_commit(WaylandConnection* c, uint32_t surface) {
  // wl_surface.commit
  WaylandConnection_send_header(c, surface, 6, 8);
}

void WaylandConnection_send_create_buffer(WaylandConnection* c, uint32_t pool, uint32_t buffer, int32_t offset, int32_t width, int32_t height, int32_t stride, uint32_t format) {
  // wl_shm_pool.create_buffer
  WaylandConnection_send_header(c, pool, 0, 32);
  WaylandConnection_send_uint(c, buffer);
  WaylandConnection_send_uint(c, offset);
  WaylandConnection_send_uint(c, width);
  WaylandConnection_send_uint(c, height);
  WaylandConnection_send_uint(c, stride);
  WaylandConnection_send_uint(c, format);
}

void WaylandConnection_send_attach(WaylandConnection* c, uint32_t surface, uint32_t buffer, int32_t x, int32_t y) {
  // wl_surface.attach
  WaylandConnection_send_header(c, surface, 1, 20);
  WaylandConnection_send_uint(c, buffer);
  WaylandConnection_send_uint(c, x);
  WaylandConnection_send_uint(c, y);
}

void WaylandConnection_send_damage(WaylandConnection* c, uint32_t surface, int32_t x, int32_t y, int32_t width, int32_t height) {
  // wl_surface.damage
  WaylandConnection_send_header(c, surface, 2, 24);
  WaylandConnection_send_uint(c, x);
  WaylandConnection_send_uint(c, y);
  WaylandConnection_send_uint(c, width);
  WaylandConnection_send_uint(c, height);
}

//
// xdg extensions
//
#define ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE 1
#define ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE 2

String xdg_wm_base_interface = STRING_FROM_CONST("xdg_wm_base");
String zxdg_decoration_manager_v1_interface = STRING_FROM_CONST("zxdg_decoration_manager_v1");

void WaylandConnection_pong(WaylandConnection* c, uint32_t wm_base, uint32_t serial) {
  WaylandConnection_send_header(c, wm_base, 3, 12);
  WaylandConnection_send_uint(c, serial);
}

void WaylandConnection_send_ack_configure(WaylandConnection* c, uint32_t surface, uint32_t serial) {
  // xdg_surface.ack_configure
  WaylandConnection_send_header(c, surface, 4, 12);
  WaylandConnection_send_uint(c, serial);
}

void WaylandConnection_send_set_window_decorations(WaylandConnection* c, uint32_t manager, uint32_t toplevel, uint32_t decoration) {
  // zxdg_decoration_manager_v1.get_toplevel_decoration
  WaylandConnection_send_header(c, manager, 1, 16);
  WaylandConnection_send_uint(c, decoration);
  WaylandConnection_send_uint(c, toplevel);

  // zxdg_toplevel_decoration_v1.set_mode
  WaylandConnection_send_header(c, decoration, 1, 12);
  WaylandConnection_send_uint(c, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
}

