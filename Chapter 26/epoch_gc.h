#ifndef CHAPTER26_EPOCH_GC_H
#define CHAPTER26_EPOCH_GC_H

#include <stdbool.h>
#include <stddef.h>

typedef struct EpochObject EpochObject;
struct EpochObject {
  int id;
  bool mark;
  EpochObject* child;
  EpochObject* next;
};

typedef struct {
  EpochObject* objects;
  bool mark_value;
  size_t object_count;
} EpochHeap;

void epoch_heap_init(EpochHeap* heap);
EpochObject* epoch_object_new(EpochHeap* heap, int id);
void epoch_object_set_child(EpochObject* object, EpochObject* child);
bool epoch_object_is_marked(const EpochHeap* heap, const EpochObject* object);
void epoch_mark(EpochHeap* heap, EpochObject* object);
size_t epoch_collect(EpochHeap* heap, EpochObject* const* roots,
                     size_t root_count);
void epoch_heap_free(EpochHeap* heap);

#endif

