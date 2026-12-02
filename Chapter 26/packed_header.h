#ifndef CHAPTER26_PACKED_HEADER_H
#define CHAPTER26_PACKED_HEADER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  COMPACT_BOUND_METHOD,
  COMPACT_CLASS,
  COMPACT_CLOSURE,
  COMPACT_FUNCTION,
  COMPACT_INSTANCE,
  COMPACT_NATIVE,
  COMPACT_STRING,
  COMPACT_UPVALUE
} CompactObjType;

typedef struct BaselineHeader BaselineHeader;
struct BaselineHeader {
  CompactObjType type;
  bool is_marked;
  BaselineHeader* next;
};

typedef struct {
  uint64_t bits;
} PackedHeader;

bool packed_header_init(PackedHeader* header, CompactObjType type,
                        bool is_marked, const void* next);
CompactObjType packed_header_type(const PackedHeader* header);
bool packed_header_marked(const PackedHeader* header);
void* packed_header_next(const PackedHeader* header);
void packed_header_set_type(PackedHeader* header, CompactObjType type);
void packed_header_set_marked(PackedHeader* header, bool is_marked);
bool packed_header_set_next(PackedHeader* header, const void* next);
bool packed_pointer_fits(const void* pointer);

#endif

