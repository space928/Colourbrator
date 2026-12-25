#pragma once

#include <WString.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <cstdarg>

typedef struct _StringBuilderSegment_t {
    uint32_t capacity;
    uint32_t count;
    char* buff;
    _StringBuilderSegment_t* next;

    char* nextChar() const { return &buff[count]; }
} _StringBuilderSegment;

class StringBuilder {
   public:
    StringBuilder(int capacity = 128)
        : first_segment({0}),
          last_segment(&first_segment),
          segment_capacity(capacity),
          num_segments(1),
          last_str(nullptr) {}
    StringBuilder(String str, int capacity = 128)
        : StringBuilder(str.c_str(), capacity) {}
    StringBuilder(const StringBuilder& other)
        : StringBuilder(other._toString()) {}
    StringBuilder(StringBuilder&& other)
        : first_segment(
              std::exchange(other.first_segment, _StringBuilderSegment())),
          last_segment(std::exchange(other.last_segment, &other.first_segment)),
          segment_capacity(other.segment_capacity),
          num_segments(std::exchange(other.num_segments, 1)),
          last_str(std::exchange(other.last_str, nullptr)) {}
    StringBuilder(const char* str, int capacity = 128)
        : segment_capacity(capacity),
          num_segments(1),
          last_segment(&first_segment),
          last_str(nullptr) {
        int len = strlen(str);
        char* buff = (char*)malloc(len + 1);
        first_segment.buff = strcpy(buff, str);
        first_segment.capacity = (uint32_t)std::max(len, capacity);
        first_segment.count = (uint32_t)len;
        last_segment = &first_segment;
    }
    ~StringBuilder() {
        clear();
        if (last_str != nullptr) free((void*)last_str);
        last_str = nullptr;
    }

    const char* toString() {
        if (last_str != nullptr) free((void*)last_str);

        const char* dst = _toString();

        last_str = dst;
        return dst;
    }

    void clear() {
        _StringBuilderSegment* seg = &first_segment;
        if (seg->buff) free(seg->buff);
        seg = seg->next;
        while (seg) {
            if (seg->buff) free(seg->buff);
            auto* prev = seg;
            seg = seg->next;
            delete prev;
        }
        last_segment = &first_segment;
        num_segments = 0;

        memset(&first_segment, 0, sizeof(first_segment));
    }

    StringBuilder* append(char c) {
        auto* seg = getFreeSegment(1);
        *seg->nextChar() = c;
        seg->count++;
        return this;
    }
    StringBuilder* append(const char* s) {
        uint32_t len = strlen(s);
        auto* seg = getFreeSegment(len);
        memcpy(seg->nextChar(), s, len);
        seg->count += len;
        return this;
    }
    StringBuilder* append(const String& s) { return append(s.c_str()); }
    StringBuilder* appendSprintf(uint32_t max_size, const char* format, ...) {
        std::va_list args;
        va_start(args, format);
        auto* seg = getFreeSegment(max_size);
        int len = vsnprintf(seg->nextChar(), max_size, format, args);
        len = min(max(len, 0), (int)max_size);
        va_end(args);
        seg->count += len;

        return this;
    }
    StringBuilder* appendLine() { return append('\n'); }
    StringBuilder* appendLine(const char* s) {
        uint32_t len = strlen(s);
        auto* seg = getFreeSegment(len + 1);
        memcpy(seg->nextChar(), s, len);
        seg->count += len;
        *seg->nextChar() = '\n';
        seg->count++;
        return this;
    }
    StringBuilder* appendLine(const String& s) { return appendLine(s.c_str()); }

    StringBuilder* append(uint64_t x) {
        auto* seg = getFreeSegment(20);
        int len = sprintf(seg->nextChar(), "%llu", x);
        seg->count += len;
        return this;
    }
    StringBuilder* append(uint32_t x) {
        auto* seg = getFreeSegment(11);
        int len = sprintf(seg->nextChar(), "%d", x);
        // strlen(utoa(x, seg->buff, 10));
        seg->count += len;
        return this;
    }
    StringBuilder* append(uint16_t x) { return append((uint32_t)x); }
    StringBuilder* append(uint8_t x) { return append((uint32_t)x); }

    StringBuilder* append(int64_t x) {
        auto* seg = getFreeSegment(32);
        int len = sprintf(seg->nextChar(), "%ll", x);
        seg->count += len;
        return this;
    }
    StringBuilder* append(int32_t x) {
        auto* seg = getFreeSegment(16);
        int len = sprintf(seg->nextChar(), "%d", x);
        seg->count += len;
        return this;
    }
    StringBuilder* append(int16_t x) { return append((uint32_t)x); }
    StringBuilder* append(int8_t x) { return append((uint32_t)x); }

    StringBuilder* append(float x, int decimal_places = -1) {
        auto* seg = getFreeSegment(32);
        char fmt_buff[16];
        const char* fmt;
        switch (decimal_places) {
            case -1:
                fmt = "%f";
                break;
            case 0:
                fmt = "%.0f";
                break;
            case 1:
                fmt = "%.1f";
                break;
            case 2:
                fmt = "%.2f";
                break;
            case 3:
                fmt = "%.3f";
                break;
            case 4:
                fmt = "%.4f";
                break;
            case 5:
                fmt = "%.5f";
                break;
            case 6:
                fmt = "%.6f";
                break;
            default:
                sprintf(fmt_buff, "%%f.%d", decimal_places);
                fmt = fmt_buff;
                break;
        }

        int len = sprintf(seg->nextChar(), fmt, x);

        seg->count += len;
        return this;
    }

    StringBuilder* append(bool x) {
        auto* seg = getFreeSegment(5);
        strcpy(seg->nextChar(), x ? "true" : "false");
        seg->count += x ? 4 : 5;
        return this;
    }

   private:
    const uint32_t segment_capacity;
    uint32_t num_segments;
    _StringBuilderSegment first_segment;
    _StringBuilderSegment* last_segment;
    char const* last_str;

    _StringBuilderSegment* getFreeSegment(uint32_t required_space) {
        auto* seg = last_segment;
        if (seg->capacity == 0) {
            seg->capacity = std::max(required_space, segment_capacity);
            seg->buff = (char*)malloc(seg->capacity);
            if (num_segments == 0) num_segments++;
            return seg;
        }
        if (seg->capacity - seg->count >= required_space) return seg;

        seg = new _StringBuilderSegment();
        num_segments++;
        seg->capacity = std::max(required_space, segment_capacity);
        seg->buff = (char*)malloc(seg->capacity);
        last_segment->next = seg;
        last_segment = seg;
        return seg;
    }

    const char* _toString() const {
        uint32_t size = 0;
        const _StringBuilderSegment* seg = &first_segment;
        while (seg) {
            size += seg->count;
            seg = seg->next;
        }

        char* dst = (char*)malloc(size + 1);
        if (dst == nullptr) return nullptr;
        dst[size] = '\0';

        uint32_t pos = 0;
        seg = &first_segment;
        while (seg) {
            uint32_t count = seg->count;
            if (seg->buff != nullptr) memcpy(dst + pos, seg->buff, count);
            pos += count;
            seg = seg->next;
        }

        return dst;
    }
};
