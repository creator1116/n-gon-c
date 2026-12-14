#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "jssort.h"
static int key[4096], mode; static long logv[200000]; static int nlog;
static double c(int a, int b, void *ctx) { (void)ctx; logv[nlog++] = (long)a * 65536 + b;
  if (mode == 1) return key[a] == key[b] ? 0 : (key[a] < key[b] ? -1 : 1); return (double)key[a] - key[b]; }
int main(void) {
  int sizes[] = {2,3,5,8,15,16,17,20,31,32,33,63,64,65,100,127,128,200,333,544,1000}; int ns = sizeof sizes / sizeof *sizes;
  printf("[");
  int first = 1;
  for (mode = 0; mode < 4; mode++) for (int z = 0; z < ns; z++) {
    int n = sizes[z]; uint32_t s = (uint32_t)(n * 7 + mode * 1000 + 1);
    for (int i = 0; i < n; i++) { s = s * 1664525u + 1013904223u; uint32_t v = s;
      key[i] = mode == 0 ? (int)(v % 1000) : mode == 1 ? (int)(v % 3) : mode == 2 ? (i < n / 2.0 ? i : n - i) : ((v % 7) < 5 ? i : (int)(v % 50)); }
    int arr[4096]; for (int i = 0; i < n; i++) arr[i] = i; nlog = 0;
    js_sort(arr, n, c, NULL);
    printf("%s[%d,%d,[", first ? "" : ",", mode, n); first = 0;
    for (int i = 0; i < n; i++) printf("%s%d", i ? "," : "", arr[i]);
    printf("],["); for (int i = 0; i < nlog; i++) printf("%s%ld", i ? "," : "", logv[i]); printf("]]");
  }
  printf("]\n");
}
