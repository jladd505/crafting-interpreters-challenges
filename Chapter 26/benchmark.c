#include "packed_header.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define ACCESS_ITERATIONS 30000000
#define OBJECT_COUNT 1000000
#define COLLECTIONS 20

static double seconds(clock_t start) {
  return (double)(clock() - start) / CLOCKS_PER_SEC;
}

int main(void) {
  BaselineHeader plain = {COMPACT_STRING, false, NULL};
  PackedHeader packed;
  if (!packed_header_init(&packed, COMPACT_STRING, false, NULL)) return 1;

  volatile unsigned long checksum = 0;
  clock_t start = clock();
  for (int i = 0; i < ACCESS_ITERATIONS; i++) {
    checksum += (unsigned long)plain.type + (unsigned long)plain.is_marked;
  }
  double plain_access = seconds(start);

  start = clock();
  for (int i = 0; i < ACCESS_ITERATIONS; i++) {
    checksum += (unsigned long)packed_header_type(&packed) +
                (unsigned long)packed_header_marked(&packed);
  }
  double packed_access = seconds(start);

  volatile bool* marks = malloc(OBJECT_COUNT * sizeof(*marks));
  if (marks == NULL) return 1;
  for (int i = 0; i < OBJECT_COUNT; i++) marks[i] = true;

  start = clock();
  for (int cycle = 0; cycle < COLLECTIONS; cycle++) {
    for (int i = 0; i < OBJECT_COUNT; i++) marks[i] = false;
  }
  double clear_marks = seconds(start);

  volatile bool mark_value = true;
  start = clock();
  for (int cycle = 0; cycle < COLLECTIONS; cycle++) mark_value = !mark_value;
  double toggle_epoch = seconds(start);
  free((void*)marks);

  printf("baseline header: %zu bytes\n", sizeof(BaselineHeader));
  printf("packed header: %zu bytes\n", sizeof(PackedHeader));
  printf("plain access: %.6f seconds\n", plain_access);
  printf("packed access: %.6f seconds\n", packed_access);
  printf("clear %d marks x %d: %.6f seconds\n",
         OBJECT_COUNT, COLLECTIONS, clear_marks);
  printf("toggle epoch x %d: %.6f seconds\n", COLLECTIONS, toggle_epoch);
  printf("checksum: %lu, epoch: %d\n", checksum, (int)mark_value);
  return 0;
}

