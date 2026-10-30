#pragma once
#include "types.h"

typedef struct {
  size_t len;
  const char* data;
} String; 

void* memset(void* p, int byte, size_t len) {
  char* cp = (char*)p;
  for (int i = 0; i < len; i++) {
    cp[i] = 0;
  }
  return p;
}

int String_equal(String s1, String s2) {
  if (s1.len != s2.len)
    return 0;

  size_t ix = 0;
  while (ix < s1.len) {
    if (s1.data[ix] != s2.data[ix])
      return 0;
    ix++;
  }
  return 1;
}

#define STRING_FROM_CONST(s) (String){ .len = sizeof(s)-1, .data = s }
