#include "epoch_gc.h"

#include <stdlib.h>

void epoch_heap_init(EpochHeap* heap) {
  heap->objects = NULL;
  heap->mark_value = true;
  heap->object_count = 0;
}

EpochObject* epoch_object_new(EpochHeap* heap, int id) {
  EpochObject* object = malloc(sizeof(*object));
  if (object == NULL) return NULL;
  object->id = id;
  object->mark = !heap->mark_value;
  object->child = NULL;
  object->next = heap->objects;
  heap->objects = object;
  heap->object_count++;
  return object;
}

void epoch_object_set_child(EpochObject* object, EpochObject* child) {
  object->child = child;
}

bool epoch_object_is_marked(const EpochHeap* heap,
                            const EpochObject* object) {
  return object->mark == heap->mark_value;
}

void epoch_mark(EpochHeap* heap, EpochObject* object) {
  if (object == NULL || epoch_object_is_marked(heap, object)) return;
  object->mark = heap->mark_value;
  epoch_mark(heap, object->child);
}

size_t epoch_collect(EpochHeap* heap, EpochObject* const* roots,
                     size_t root_count) {
  for (size_t i = 0; i < root_count; i++) epoch_mark(heap, roots[i]);

  size_t freed = 0;
  EpochObject* previous = NULL;
  EpochObject* object = heap->objects;
  while (object != NULL) {
    if (epoch_object_is_marked(heap, object)) {
      previous = object;
      object = object->next;
    } else {
      EpochObject* unreached = object;
      object = object->next;
      if (previous == NULL) {
        heap->objects = object;
      } else {
        previous->next = object;
      }
      free(unreached);
      heap->object_count--;
      freed++;
    }
  }

  heap->mark_value = !heap->mark_value;
  return freed;
}

void epoch_heap_free(EpochHeap* heap) {
  EpochObject* object = heap->objects;
  while (object != NULL) {
    EpochObject* next = object->next;
    free(object);
    object = next;
  }
  epoch_heap_init(heap);
}

