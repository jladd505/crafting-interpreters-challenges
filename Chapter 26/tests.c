#include "epoch_gc.h"
#include "packed_header.h"
#include "refcount_gc.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void test_packed_header(void) {
  assert(sizeof(BaselineHeader) >= 16);
  assert(sizeof(PackedHeader) == 8);

  void* allocation = malloc(8);
  assert(allocation != NULL);
  assert(packed_pointer_fits(allocation));

  PackedHeader header;
  assert(packed_header_init(&header, COMPACT_STRING, false, allocation));
  assert(packed_header_type(&header) == COMPACT_STRING);
  assert(!packed_header_marked(&header));
  assert(packed_header_next(&header) == allocation);

  packed_header_set_type(&header, COMPACT_CLOSURE);
  packed_header_set_marked(&header, true);
  assert(packed_header_set_next(&header, NULL));
  assert(packed_header_type(&header) == COMPACT_CLOSURE);
  assert(packed_header_marked(&header));
  assert(packed_header_next(&header) == NULL);
  free(allocation);
}

static void test_epoch_marks(void) {
  EpochHeap heap;
  epoch_heap_init(&heap);
  EpochObject* root = epoch_object_new(&heap, 1);
  EpochObject* child = epoch_object_new(&heap, 2);
  EpochObject* garbage = epoch_object_new(&heap, 3);
  assert(root != NULL && child != NULL && garbage != NULL);
  epoch_object_set_child(root, child);

  EpochObject* roots[] = {root};
  assert(epoch_collect(&heap, roots, 1) == 1);
  assert(heap.object_count == 2);
  assert(!epoch_object_is_marked(&heap, root));
  assert(!epoch_object_is_marked(&heap, child));

  assert(epoch_collect(&heap, NULL, 0) == 2);
  assert(heap.object_count == 0);
  epoch_heap_free(&heap);
}

static void test_reference_counting(void) {
  RcHeap heap;
  rc_heap_init(&heap);
  RcObject* parent = rc_object_new(&heap, 1);
  RcObject* child = rc_object_new(&heap, 2);
  assert(parent != NULL && child != NULL);
  assert(rc_add_child(parent, child));
  rc_release(child);
  assert(heap.object_count == 2);
  rc_release(parent);
  assert(heap.object_count == 0);
  assert(heap.total_freed == 2);
}

static void test_cycle_collection(void) {
  RcHeap heap;
  rc_heap_init(&heap);
  RcObject* a = rc_object_new(&heap, 10);
  RcObject* b = rc_object_new(&heap, 20);
  assert(a != NULL && b != NULL);
  assert(rc_add_child(a, b));
  assert(rc_add_child(b, a));

  rc_release(a);
  rc_release(b);
  assert(heap.object_count == 2);
  assert(rc_collect_cycles(&heap) == 2);
  assert(heap.object_count == 0);
  rc_heap_free(&heap);
}

static void test_live_cycle_survives(void) {
  RcHeap heap;
  rc_heap_init(&heap);
  RcObject* a = rc_object_new(&heap, 30);
  RcObject* b = rc_object_new(&heap, 40);
  assert(a != NULL && b != NULL);
  assert(rc_add_child(a, b));
  assert(rc_add_child(b, a));
  rc_release(b);

  assert(rc_collect_cycles(&heap) == 0);
  assert(heap.object_count == 2);
  rc_release(a);
  assert(rc_collect_cycles(&heap) == 2);
  rc_heap_free(&heap);
}

int main(void) {
  test_packed_header();
  test_epoch_marks();
  test_reference_counting();
  test_cycle_collection();
  test_live_cycle_survives();
  puts("All Chapter 26 tests passed.");
  return 0;
}

