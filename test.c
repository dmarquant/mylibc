#include <stdio.h>

typedef typeof(sizeof(0)) my_size_t;

int main() {
  printf("Size of size_t: %zu\n", sizeof(my_size_t));
  return 0;
}
