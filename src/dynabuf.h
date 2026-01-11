#ifndef DYNABUF_H
#define DYNABUF_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>

#define DYNABUF_WIRE_VARINT 0
#define DYNABUF_WIRE_I64    1
#define DYNABUF_WIRE_LEN    2
#define DYNABUF_WIRE_I32    5

typedef struct {
    uint8_t* data;
    size_t size;
    size_t capacity;
    bool own_data; // if true, data is malloced and should be freed
} dynabuf_str;

typedef struct {
    uint8_t* buf;
    size_t len;
    size_t cap;
    bool failed;
} dynabuf_writer;

typedef struct {
    const uint8_t* buf;
    size_t len;
    size_t pos;
} dynabuf_reader;

static inline void dynabuf_writer_init(dynabuf_writer* w, uint8_t* buf, size_t cap) {
    w->buf = buf;
    w->len = 0;
    w->cap = cap;
    w->failed = false;
}

static inline void dynabuf_write_byte(dynabuf_writer* w, uint8_t b) {
    if (w->len < w->cap) {
        w->buf[w->len++] = b;
    } else {
        w->failed = true;
    }
}

static inline void dynabuf_write_bytes(dynabuf_writer* w, const uint8_t* data, size_t size) {
    if (w->len + size <= w->cap) {
        memcpy(w->buf + w->len, data, size);
        w->len += size;
    } else {
        w->failed = true;
    }
}

static inline void dynabuf_write_varint(dynabuf_writer* w, uint64_t val) {
    while (val >= 0x80) {
        dynabuf_write_byte(w, (uint8_t)(val | 0x80));
        val >>= 7;
    }
    dynabuf_write_byte(w, (uint8_t)val);
}

static inline void dynabuf_write_tag(dynabuf_writer* w, uint32_t field_num, uint8_t wire_type) {
    dynabuf_write_varint(w, ((uint64_t)field_num << 3) | wire_type);
}

static inline void dynabuf_write_fixed32(dynabuf_writer* w, uint32_t val) {
    dynabuf_write_bytes(w, (uint8_t*)&val, 4);
}

static inline void dynabuf_write_fixed64(dynabuf_writer* w, uint64_t val) {
    dynabuf_write_bytes(w, (uint8_t*)&val, 8);
}

static inline uint32_t dynabuf_zigzag32(int32_t n) {
    return (uint32_t)((n << 1) ^ (n >> 31));
}

static inline uint64_t dynabuf_zigzag64(int64_t n) {
    return (uint64_t)((n << 1) ^ (n >> 63));
}

static inline void dynabuf_reader_init(dynabuf_reader* r, const uint8_t* buf, size_t len) {
    r->buf = buf;
    r->len = len;
    r->pos = 0;
}

static inline bool dynabuf_read_byte(dynabuf_reader* r, uint8_t* out) {
    if (r->pos < r->len) {
        *out = r->buf[r->pos++];
        return true;
    }
    return false;
}

static inline bool dynabuf_read_varint(dynabuf_reader* r, uint64_t* out) {
    uint64_t val = 0;
    int shift = 0;
    while (true) {
        if (r->pos >= r->len) return false;
        uint8_t b = r->buf[r->pos++];
        val |= ((uint64_t)(b & 0x7F)) << shift;
        if ((b & 0x80) == 0) break;
        shift += 7;
        if (shift >= 64) return false;
    }
    *out = val;
    return true;
}

static inline bool dynabuf_read_tag(dynabuf_reader* r, uint32_t* field_num, uint8_t* wire_type) {
    if (r->pos >= r->len) return false;
    uint64_t val;
    if (!dynabuf_read_varint(r, &val)) return false;
    *field_num = (uint32_t)(val >> 3);
    *wire_type = (uint8_t)(val & 7);
    return true;
}

static inline bool dynabuf_read_fixed32(dynabuf_reader* r, uint32_t* out) {
    if (r->pos + 4 > r->len) return false;
    memcpy(out, r->buf + r->pos, 4);
    r->pos += 4;
    return true;
}

static inline bool dynabuf_read_fixed64(dynabuf_reader* r, uint64_t* out) {
    if (r->pos + 8 > r->len) return false;
    memcpy(out, r->buf + r->pos, 8);
    r->pos += 8;
    return true;
}

static inline int64_t dynabuf_unzigzag64(uint64_t n) {
    return (int64_t)((n >> 1) ^ -(int64_t)(n & 1));
}

static inline int32_t dynabuf_unzigzag32(uint32_t n) {
    return (int32_t)((n >> 1) ^ -(int32_t)(n & 1));
}

static inline size_t dynabuf_varint_size(uint64_t val) {
    if (val < (1ULL << 7)) return 1;
    if (val < (1ULL << 14)) return 2;
    if (val < (1ULL << 21)) return 3;
    if (val < (1ULL << 28)) return 4;
    if (val < (1ULL << 35)) return 5;
    if (val < (1ULL << 42)) return 6;
    if (val < (1ULL << 49)) return 7;
    if (val < (1ULL << 56)) return 8;
    if (val < (1ULL << 63)) return 9;
    return 10;
}

static inline size_t dynabuf_tag_size(uint32_t field_num) {
    return dynabuf_varint_size((uint64_t)field_num << 3);
}

#endif // DYNABUF_H
