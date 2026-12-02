#include "packed_header.h"

#include <stddef.h>

#define TYPE_SHIFT 56
#define MARK_SHIFT 48
#define TYPE_MASK UINT64_C(0xff00000000000000)
#define MARK_MASK UINT64_C(0x0001000000000000)
#define POINTER_MASK UINT64_C(0x0000ffffffffffff)

bool packed_pointer_fits(const void* pointer) {
  uintptr_t value = (uintptr_t)pointer;
  return (value & ~(uintptr_t)POINTER_MASK) == 0;
}

bool packed_header_init(PackedHeader* header, CompactObjType type,
                        bool is_marked, const void* next) {
  if (!packed_pointer_fits(next)) return false;
  header->bits = ((uint64_t)type << TYPE_SHIFT) |
                 ((uint64_t)is_marked << MARK_SHIFT) |
                 ((uint64_t)(uintptr_t)next & POINTER_MASK);
  return true;
}

CompactObjType packed_header_type(const PackedHeader* header) {
  return (CompactObjType)((header->bits & TYPE_MASK) >> TYPE_SHIFT);
}

bool packed_header_marked(const PackedHeader* header) {
  return ((header->bits & MARK_MASK) >> MARK_SHIFT) != 0;
}

void* packed_header_next(const PackedHeader* header) {
  return (void*)(uintptr_t)(header->bits & POINTER_MASK);
}

void packed_header_set_type(PackedHeader* header, CompactObjType type) {
  header->bits = (header->bits & ~TYPE_MASK) |
                 ((uint64_t)type << TYPE_SHIFT);
}

void packed_header_set_marked(PackedHeader* header, bool is_marked) {
  header->bits = (header->bits & ~MARK_MASK) |
                 ((uint64_t)is_marked << MARK_SHIFT);
}

bool packed_header_set_next(PackedHeader* header, const void* next) {
  if (!packed_pointer_fits(next)) return false;
  header->bits = (header->bits & ~POINTER_MASK) |
                 ((uint64_t)(uintptr_t)next & POINTER_MASK);
  return true;
}

