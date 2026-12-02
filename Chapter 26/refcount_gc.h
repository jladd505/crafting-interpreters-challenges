#ifndef CHAPTER26_REFCOUNT_GC_H
#define CHAPTER26_REFCOUNT_GC_H

#include <stdbool.h>
#include <stddef.h>

#define RC_MAX_CHILDREN 4

typedef struct RcHeap RcHeap;
typedef struct RcObject RcObject;

struct RcObject {
  int id;
  size_t references;
  size_t child_count;
  RcObject* children[RC_MAX_CHILDREN];
  RcObject* next;
  RcHeap* heap;
  bool reachable;
};

struct RcHeap {
  RcObject* objects;
  size_t object_count;
  size_t total_freed;
};

void rc_heap_init(RcHeap* heap);
RcObject* rc_object_new(RcHeap* heap, int id);
void rc_retain(RcObject* object);
void rc_release(RcObject* object);
bool rc_add_child(RcObject* owner, RcObject* child);
size_t rc_collect_cycles(RcHeap* heap);
void rc_heap_free(RcHeap* heap);

#endif

