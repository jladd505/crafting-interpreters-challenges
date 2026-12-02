#include "refcount_gc.h"

#include <stdlib.h>

void rc_heap_init(RcHeap* heap) {
  heap->objects = NULL;
  heap->object_count = 0;
  heap->total_freed = 0;
}

RcObject* rc_object_new(RcHeap* heap, int id) {
  RcObject* object = malloc(sizeof(*object));
  if (object == NULL) return NULL;
  object->id = id;
  object->references = 1;
  object->child_count = 0;
  object->next = heap->objects;
  object->heap = heap;
  object->reachable = false;
  heap->objects = object;
  heap->object_count++;
  return object;
}

void rc_retain(RcObject* object) {
  if (object != NULL) object->references++;
}

static void unlink_object(RcObject* object) {
  RcObject** link = &object->heap->objects;
  while (*link != NULL && *link != object) link = &(*link)->next;
  if (*link == object) *link = object->next;
}

void rc_release(RcObject* object) {
  if (object == NULL || object->references == 0) return;
  object->references--;
  if (object->references != 0) return;

  RcHeap* heap = object->heap;
  RcObject* children[RC_MAX_CHILDREN];
  size_t child_count = object->child_count;
  for (size_t i = 0; i < child_count; i++) children[i] = object->children[i];

  unlink_object(object);
  free(object);
  heap->object_count--;
  heap->total_freed++;

  for (size_t i = 0; i < child_count; i++) rc_release(children[i]);
}

bool rc_add_child(RcObject* owner, RcObject* child) {
  if (owner == NULL || child == NULL || owner->child_count == RC_MAX_CHILDREN) {
    return false;
  }
  owner->children[owner->child_count++] = child;
  rc_retain(child);
  return true;
}

static size_t object_index(RcObject* const* objects, size_t count,
                           const RcObject* target) {
  for (size_t i = 0; i < count; i++) {
    if (objects[i] == target) return i;
  }
  return count;
}

static void mark_reachable(RcObject* object) {
  if (object == NULL || object->reachable) return;
  object->reachable = true;
  for (size_t i = 0; i < object->child_count; i++) {
    mark_reachable(object->children[i]);
  }
}

size_t rc_collect_cycles(RcHeap* heap) {
  size_t count = heap->object_count;
  if (count == 0) return 0;

  RcObject** objects = malloc(count * sizeof(*objects));
  size_t* trial = malloc(count * sizeof(*trial));
  if (objects == NULL || trial == NULL) {
    free(objects);
    free(trial);
    return 0;
  }

  size_t index = 0;
  for (RcObject* object = heap->objects; object != NULL; object = object->next) {
    objects[index] = object;
    trial[index] = object->references;
    object->reachable = false;
    index++;
  }

  for (size_t i = 0; i < count; i++) {
    for (size_t j = 0; j < objects[i]->child_count; j++) {
      size_t child = object_index(objects, count, objects[i]->children[j]);
      if (child < count && trial[child] > 0) trial[child]--;
    }
  }

  for (size_t i = 0; i < count; i++) {
    if (trial[i] > 0) mark_reachable(objects[i]);
  }

  size_t freed = 0;
  for (size_t i = 0; i < count; i++) {
    if (!objects[i]->reachable) {
      for (size_t j = 0; j < objects[i]->child_count; j++) {
        RcObject* child = objects[i]->children[j];
        if (child->reachable && child->references > 0) child->references--;
      }
    }
  }

  for (size_t i = 0; i < count; i++) {
    if (!objects[i]->reachable) {
      unlink_object(objects[i]);
      free(objects[i]);
      heap->object_count--;
      heap->total_freed++;
      freed++;
    }
  }

  free(trial);
  free(objects);
  return freed;
}

void rc_heap_free(RcHeap* heap) {
  RcObject* object = heap->objects;
  while (object != NULL) {
    RcObject* next = object->next;
    free(object);
    object = next;
  }
  rc_heap_init(heap);
}

