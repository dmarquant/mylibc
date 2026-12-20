#include "syscall.h"
#include "format.h"
#include "string.h"

#include "wayland.h"

#define WINDOW_WIDTH     320
#define WINDOW_HEIGHT    240
#define BYTES_PER_PIXEL  4

#define WINDOW_STRIDE    (WINDOW_WIDTH * BYTES_PER_PIXEL)
#define WINDOW_SIZE      (WINDOW_STRIDE * WINDOW_HEIGHT)

typedef struct {
  int fd;
  uint32_t* pixels;
  size_t size;
} ShmBuffer;

ShmBuffer ShmBuffer_create(void) {
  ShmBuffer buffer = {
    .size = WINDOW_SIZE,
  };

  buffer.fd = sys_memfd_create("mylibc-shm", 0);
  if (buffer.fd < 0) {
    printf("Failed to create shared memory file descriptor!\n");
    sys_exit(1);
  }

  if (sys_ftruncate(buffer.fd, buffer.size) < 0) {
    printf("Failed to resize shared memory region!\n");
    sys_exit(1);
  }

  buffer.pixels = sys_mmap(0, buffer.size, PROT_READ | PROT_WRITE, MAP_SHARED, buffer.fd, 0);
  if ((long)buffer.pixels < 0) {
    printf("Failed to map shared memory region!\n");
    sys_exit(1);
  }

  return buffer;
}


// The kernel enters _start with a 16-byte aligned stack, but the SysV ABI
// gives functions an 8-byte offset (the call return address). Realign it so
// callees don't fault on aligned SSE spills such as msghdr initialization.
__attribute__((force_align_arg_pointer))
void _start() {
  // TODO: Get pointer to env variables to get the proper wayland socket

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

  uint32_t registry = next_id++;
  uint32_t registry_callback = next_id++;
  WaylandConnection_get_global_registry(&c, registry);
  WaylandConnection_sync(&c, registry_callback);
  WaylandConnection_flush(&c);

  uint32_t wl_seat, wl_compositor, wl_shm, wl_shm_pool, xdg_wm_base, zxdg_decoration_manager_v1;
  uint32_t wl_surface, xdg_surface, wl_buffer = 0;
  ShmBuffer shm_buffer;

  for (;;) {
    uint32_t obj, lenop;
    WaylandConnection_read_uint(&c, &obj);
    WaylandConnection_read_uint(&c, &lenop);

    if (obj == registry_callback) {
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
      WaylandConnection_send_bind(&c, registry, name, wl_seat_interface, version, wl_seat);
    }
    else if (String_equal(wl_compositor_interface, interface_name))
    {
      wl_compositor = next_id++;
      printf("Binding wl_compositor to %u\n", wl_compositor);
      WaylandConnection_send_bind(&c, registry, name, interface_name, version, wl_compositor);

      wl_surface = next_id++;
      printf("Requesting new surface: %u\n", wl_surface);
      WaylandConnection_send_header(&c, wl_compositor, 0, 12);
      WaylandConnection_send_uint(&c, wl_surface);
    }
    else if (String_equal(wl_shm_interface, interface_name))
    {
      wl_shm = next_id++;
      printf("Binding wl_shm to %u\n", wl_shm);
      WaylandConnection_send_bind(&c, registry, name, interface_name, version, wl_shm);

      shm_buffer = ShmBuffer_create();

      wl_shm_pool = next_id++;
      printf("Requesting shm pool: %u\n", wl_shm_pool);
      WaylandConnection_send_header(&c, wl_shm, 0, 16);
      WaylandConnection_send_uint(&c, wl_shm_pool);
      WaylandConnection_send_fd(&c, shm_buffer.fd);
      WaylandConnection_send_uint(&c, shm_buffer.size);
    }
    else if (String_equal(xdg_wm_base_interface, interface_name))
    {
      xdg_wm_base = next_id++;
      printf("Binding xdg_wm_base to %u\n", xdg_wm_base);
      WaylandConnection_send_bind(&c, registry, name, interface_name, version, xdg_wm_base);
    }
    else if (String_equal(zxdg_decoration_manager_v1_interface, interface_name))
    {
      zxdg_decoration_manager_v1 = next_id++;
      printf("Binding zxdg_decoration_manager_v1 to %u\n", zxdg_decoration_manager_v1);
      WaylandConnection_send_bind(&c, registry, name, interface_name, version, zxdg_decoration_manager_v1);
    }
  }

  xdg_surface = next_id++;
  WaylandConnection_send_header(&c, xdg_wm_base, 2, 16);
  WaylandConnection_send_uint(&c, xdg_surface);
  WaylandConnection_send_uint(&c, wl_surface);

  uint32_t xdg_toplevel = next_id++;
  WaylandConnection_send_header(&c, xdg_surface, 1, 12);
  WaylandConnection_send_uint(&c, xdg_toplevel);

  uint32_t zxdg_toplevel_decoration_v1 = next_id++;
  printf("Requesting server-side decorations: %u\n", zxdg_toplevel_decoration_v1);
  WaylandConnection_send_set_window_decorations(&c, zxdg_decoration_manager_v1, xdg_toplevel, zxdg_toplevel_decoration_v1);

  WaylandConnection_send_commit(&c, wl_surface);

  WaylandConnection_send_header(&c, 1, 0, 12);

  uint32_t sync = next_id++;
  WaylandConnection_send_uint(&c, sync);
  WaylandConnection_flush(&c);

  int quit = 0;
  while (!quit)
  {
    uint32_t obj, lenop;
    WaylandConnection_read_uint(&c, &obj);
    WaylandConnection_read_uint(&c, &lenop);
    uint32_t len = lenop >> 16;
    uint32_t op = lenop & 0xffff;

    
    if (obj == WAYLAND_DISPLAY && op == 0) // error
    {
      uint32_t object_id, code;
      WaylandConnection_read_uint(&c, &object_id);
      WaylandConnection_read_uint(&c, &code);

      String message;
      WaylandConnection_read_string(&c, &message);

      printf("Display error: object %u, code %u: %s\n", object_id, code, message.data);
      sys_exit(1);
    }
    else if (obj == xdg_wm_base)
    {
      if (op == 0) // ping
      {
        uint32_t serial;
        WaylandConnection_read_uint(&c, &serial);
        WaylandConnection_pong(&c, obj, serial);
      }
    }
    else if (obj == xdg_surface)
    {
      if (op == 0) // configure
      {
        uint32_t serial;
        WaylandConnection_read_uint(&c, &serial);
        printf("xdg-surface configure: %u\n", serial);

        WaylandConnection_send_ack_configure(&c, xdg_surface, serial);
        WaylandConnection_send_commit(&c, wl_surface);
        WaylandConnection_flush(&c);
      }
      else
      {
        printf("xdg-surface event: %u, %u\n", op, len);
        WaylandConnection_skip_bytes(&c, len - 8);
      }
    }
    else if (obj == xdg_toplevel)
    {
      if (op == 0) // configure
      {
        uint32_t width, height;
        WaylandConnection_read_uint(&c, &width);
        WaylandConnection_read_uint(&c, &height);
        printf("Toplevel configure: %u, %u\n", width, height);

        if (width != WINDOW_WIDTH || height != WINDOW_HEIGHT)
        {
          if (wl_buffer == 0) {
            wl_buffer = next_id++;
            printf("Requesting wl_buffer: %u\n", wl_buffer);
            WaylandConnection_send_create_buffer(&c, wl_shm_pool, wl_buffer, 0,
                WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_STRIDE, WL_SHM_FORMAT_XRGB8888);
          }

          WaylandConnection_send_attach(&c, wl_surface, wl_buffer, 0, 0);
          WaylandConnection_send_damage(&c, wl_surface, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
        }
        WaylandConnection_skip_bytes(&c, len - 16);
      }
      else if (op == 1) // close
      {
        printf("Quitting...\n");
        quit = 1;
      }
      else
      {
        printf("xdg-toplevel event: %u, %u\n", op, len);
        WaylandConnection_skip_bytes(&c, len - 8);
      }
    }
    else
    {
      printf("Read %u, %u, %u\n", obj, op, len);
      WaylandConnection_skip_bytes(&c, len - 8);
    }
  }
  sys_exit(0);
}
