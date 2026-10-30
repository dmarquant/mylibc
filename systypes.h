/// Definition of types needed for the system interfaces.
///

// sockets

// address families
#define AF_UNSPEC 0
#define AF_LOCAL  1
#define AF_INET   2

#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define SOCK_RAW 3

typedef struct {
  unsigned short sun_family;
  char sun_path[108];
} sockaddr_un;
