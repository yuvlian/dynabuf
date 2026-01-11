#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_NAME 64
#define MAX_FIELDS 128
#define MAX_MESSAGES 64
#define MAX_ENUMS 64
#define MAX_ENUM_VALUES 64

typedef enum {
    TYPE_DOUBLE, TYPE_FLOAT, TYPE_INT64, TYPE_UINT64, TYPE_INT32,
    TYPE_FIXED64, TYPE_FIXED32, TYPE_BOOL, TYPE_STRING, TYPE_GROUP,
    TYPE_MESSAGE, TYPE_BYTES, TYPE_UINT32, TYPE_ENUM, TYPE_SFIXED32,
    TYPE_SFIXED64, TYPE_SINT32, TYPE_SINT64
} FieldType;

typedef struct {
    char name[MAX_NAME];
    FieldType type;
    char type_name[MAX_NAME]; // enums
    int number;
    bool repeated;
    bool packed;
} Field;

typedef struct {
    char name[MAX_NAME];
    Field fields[MAX_FIELDS];
    int field_count;
} Message;

typedef struct {
    char name[MAX_NAME];
    int value;
} EnumValue;

typedef struct {
    char name[MAX_NAME];
    EnumValue values[MAX_ENUM_VALUES];
    int value_count;
} Enum;

typedef struct {
    char package[MAX_NAME];
    Message messages[MAX_MESSAGES];
    int message_count;
    Enum enums[MAX_ENUMS];
    int enum_count;
    // map entries will be treated as nested messages
} ProtoDefinition;

static const char DYNABUF_H_INLINE[] =
// "#ifndef DYNABUF_H\n"
// "#define DYNABUF_H\n"
// "\n"
// "#include <stdint.h>\n"
// "#include <stddef.h>\n"
// "#include <string.h>\n"
// "#include <stdbool.h>\n"
// "\n"
"#define DYNABUF_WIRE_VARINT 0\n"
"#define DYNABUF_WIRE_I64    1\n"
"#define DYNABUF_WIRE_LEN    2\n"
"#define DYNABUF_WIRE_I32    5\n"
"\n"
"typedef struct {\n"
"    uint8_t* data;\n"
"    size_t size;\n"
"    size_t capacity;\n"
"    bool own_data; // if true, data is malloced and should be freed\n"
"} dynabuf_str;\n"
"\n"
"typedef struct {\n"
"    uint8_t* buf;\n"
"    size_t len;\n"
"    size_t cap;\n"
"    bool failed;\n"
"} dynabuf_writer;\n"
"\n"
"typedef struct {\n"
"    const uint8_t* buf;\n"
"    size_t len;\n"
"    size_t pos;\n"
"} dynabuf_reader;\n"
"\n"
"static inline void dynabuf_writer_init(dynabuf_writer* w, uint8_t* buf, size_t cap) {\n"
"    w->buf = buf;\n"
"    w->len = 0;\n"
"    w->cap = cap;\n"
"    w->failed = false;\n"
"}\n"
"\n"
"static inline void dynabuf_write_byte(dynabuf_writer* w, uint8_t b) {\n"
"    if (w->len < w->cap) {\n"
"        w->buf[w->len++] = b;\n"
"    } else {\n"
"        w->failed = true;\n"
"    }\n"
"}\n"
"\n"
"static inline void dynabuf_write_bytes(dynabuf_writer* w, const uint8_t* data, size_t size) {\n"
"    if (w->len + size <= w->cap) {\n"
"        memcpy(w->buf + w->len, data, size);\n"
"        w->len += size;\n"
"    } else {\n"
"        w->failed = true;\n"
"    }\n"
"}\n"
"\n"
"static inline void dynabuf_write_varint(dynabuf_writer* w, uint64_t val) {\n"
"    while (val >= 0x80) {\n"
"        dynabuf_write_byte(w, (uint8_t)(val | 0x80));\n"
"        val >>= 7;\n"
"    }\n"
"    dynabuf_write_byte(w, (uint8_t)val);\n"
"}\n"
"\n"
"static inline void dynabuf_write_tag(dynabuf_writer* w, uint32_t field_num, uint8_t wire_type) {\n"
"    dynabuf_write_varint(w, ((uint64_t)field_num << 3) | wire_type);\n"
"}\n"
"\n"
"static inline void dynabuf_write_fixed32(dynabuf_writer* w, uint32_t val) {\n"
"    dynabuf_write_bytes(w, (uint8_t*)&val, 4);\n"
"}\n"
"\n"
"static inline void dynabuf_write_fixed64(dynabuf_writer* w, uint64_t val) {\n"
"    dynabuf_write_bytes(w, (uint8_t*)&val, 8);\n"
"}\n"
"\n"
"static inline uint32_t dynabuf_zigzag32(int32_t n) {\n"
"    return (uint32_t)((n << 1) ^ (n >> 31));\n"
"}\n"
"\n"
"static inline uint64_t dynabuf_zigzag64(int64_t n) {\n"
"    return (uint64_t)((n << 1) ^ (n >> 63));\n"
"}\n"
"\n"
"static inline void dynabuf_reader_init(dynabuf_reader* r, const uint8_t* buf, size_t len) {\n"
"    r->buf = buf;\n"
"    r->len = len;\n"
"    r->pos = 0;\n"
"}\n"
"\n"
"static inline bool dynabuf_read_byte(dynabuf_reader* r, uint8_t* out) {\n"
"    if (r->pos < r->len) {\n"
"        *out = r->buf[r->pos++];\n"
"        return true;\n"
"    }\n"
"    return false;\n"
"}\n"
"\n"
"static inline bool dynabuf_read_varint(dynabuf_reader* r, uint64_t* out) {\n"
"    uint64_t val = 0;\n"
"    int shift = 0;\n"
"    while (true) {\n"
"        if (r->pos >= r->len) return false;\n"
"        uint8_t b = r->buf[r->pos++];\n"
"        val |= ((uint64_t)(b & 0x7F)) << shift;\n"
"        if ((b & 0x80) == 0) break;\n"
"        shift += 7;\n"
"        if (shift >= 64) return false;\n"
"    }\n"
"    *out = val;\n"
"    return true;\n"
"}\n"
"\n"
"static inline bool dynabuf_read_tag(dynabuf_reader* r, uint32_t* field_num, uint8_t* wire_type) {\n"
"    if (r->pos >= r->len) return false;\n"
"    uint64_t val;\n"
"    if (!dynabuf_read_varint(r, &val)) return false;\n"
"    *field_num = (uint32_t)(val >> 3);\n"
"    *wire_type = (uint8_t)(val & 7);\n"
"    return true;\n"
"}\n"
"\n"
"static inline bool dynabuf_read_fixed32(dynabuf_reader* r, uint32_t* out) {\n"
"    if (r->pos + 4 > r->len) return false;\n"
"    memcpy(out, r->buf + r->pos, 4);\n"
"    r->pos += 4;\n"
"    return true;\n"
"}\n"
"\n"
"static inline bool dynabuf_read_fixed64(dynabuf_reader* r, uint64_t* out) {\n"
"    if (r->pos + 8 > r->len) return false;\n"
"    memcpy(out, r->buf + r->pos, 8);\n"
"    r->pos += 8;\n"
"    return true;\n"
"}\n"
"\n"
"static inline int64_t dynabuf_unzigzag64(uint64_t n) {\n"
"    return (int64_t)((n >> 1) ^ -(int64_t)(n & 1));\n"
"}\n"
"\n"
"static inline int32_t dynabuf_unzigzag32(uint32_t n) {\n"
"    return (int32_t)((n >> 1) ^ -(int32_t)(n & 1));\n"
"}\n"
"\n"
"static inline size_t dynabuf_varint_size(uint64_t val) {\n"
"    if (val < (1ULL << 7)) return 1;\n"
"    if (val < (1ULL << 14)) return 2;\n"
"    if (val < (1ULL << 21)) return 3;\n"
"    if (val < (1ULL << 28)) return 4;\n"
"    if (val < (1ULL << 35)) return 5;\n"
"    if (val < (1ULL << 42)) return 6;\n"
"    if (val < (1ULL << 49)) return 7;\n"
"    if (val < (1ULL << 56)) return 8;\n"
"    if (val < (1ULL << 63)) return 9;\n"
"    return 10;\n"
"}\n"
"\n"
"static inline size_t dynabuf_tag_size(uint32_t field_num) {\n"
"    return dynabuf_varint_size((uint64_t)field_num << 3);\n"
"}\n"
"\n"
// "#endif // DYNABUF_H\n"
;

#endif
