#include "vietnamese_text.h"

#include "vietnamese_font_data.h"

namespace {
using navora_font::Glyph;
struct Face {
    const Glyph* glyphs;
    size_t count;
    const uint8_t* bitmap;
    int baseline_shift;
};

template <size_t N>
Face MakeFace(const Glyph (&glyphs)[N], const uint8_t* bitmap, int baseline_shift) {
    return {glyphs, N, bitmap, baseline_shift};
}

Face SelectFace(uint8_t size) {
    using namespace navora_font;
    if (size >= 3) return MakeFace(kLargeGlyphs, kLargeBitmap, 8);
    if (size == 2) return MakeFace(kMediumGlyphs, kMediumBitmap, 5);
    return MakeFace(kSmallGlyphs, kSmallBitmap, 4);
}

uint32_t NextCode(const char*& p) {
    const uint8_t head = *p++;
    if (head < 0x80) return head;
    int tail;
    uint32_t code, minimum;
    if (head >= 0xC2 && head <= 0xDF) { tail = 1; code = head & 0x1F; minimum = 0x80; }
    else if (head <= 0xEF && head >= 0xE0) { tail = 2; code = head & 0x0F; minimum = 0x800; }
    else if (head >= 0xF0 && head <= 0xF4) { tail = 3; code = head & 0x07; minimum = 0x10000; }
    else return '?';
    for (int i = 0; i < tail; ++i) {
        const uint8_t next = *p;
        if ((next & 0xC0) != 0x80) return '?';
        ++p;
        code = (code << 6) | (next & 0x3F);
    }
    if (code < minimum || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) return '?';
    return code;
}

const Glyph& FindGlyph(const Face& face, uint32_t code) {
    size_t lo = 0, hi = face.count;
    while (lo < hi) {
        const size_t mid = lo + (hi - lo) / 2;
        if (face.glyphs[mid].code < code) lo = mid + 1;
        else hi = mid;
    }
    if (lo < face.count && face.glyphs[lo].code == code) return face.glyphs[lo];
    return face.glyphs['?' - ' '];
}

uint16_t Blend(uint16_t fg, uint16_t bg, int a) {
    const int b = 3 - a;
    const int r = ((fg >> 11) * a + (bg >> 11) * b + 1) / 3;
    const int g = (((fg >> 5) & 63) * a + ((bg >> 5) & 63) * b + 1) / 3;
    const int l = ((fg & 31) * a + (bg & 31) * b + 1) / 3;
    return (r << 11) | (g << 5) | l;
}

void DrawGlyph(GFXcanvas16& canvas, const Face& face, const Glyph& glyph,
               int x, int baseline, uint16_t color, int clip_left, int clip_right) {
    const uint8_t* pixels = face.bitmap + glyph.offset;
    for (int dy = 0; dy < glyph.h; ++dy) {
        const int y = baseline + glyph.top + dy;
        for (int dx = 0; dx < glyph.w; ++dx) {
            const int px = x + glyph.left + dx;
            if (px < clip_left || px >= clip_right) continue;
            const unsigned i = dy * glyph.w + dx;
            const int a = (pixels[i / 4] >> (6 - 2 * (i % 4))) & 3;
            if (a) canvas.drawPixel(px, y, a == 3 ? color : Blend(color, canvas.getPixel(px, y), a));
        }
    }
}
}  // namespace

void DrawVietnamese(GFXcanvas16& canvas, const char* text, int x, int center_y, uint8_t size,
                    uint16_t color, int max_width, bool centered) {
    if (max_width <= 0) return;
    const Face face = SelectFace(size);
    const Glyph& ellipsis = FindGlyph(face, 0x2026);
    int width = 0;
    const char* end = text;
    while (*end && width <= max_width) width += FindGlyph(face, NextCode(end)).step;
    const bool clipped = width > max_width;
    if (clipped) {
        width = ellipsis.step;
        if (width > max_width) return;
        end = text;
        while (*end) {
            const char* next = end;
            const int step = FindGlyph(face, NextCode(next)).step;
            if (width + step > max_width) break;
            width += step;
            end = next;
        }
    }
    const int clip_left = centered ? x - max_width / 2 : x;
    const int clip_right = clip_left + max_width;
    if (centered) x -= width / 2;
    const int baseline = center_y + face.baseline_shift;
    while (text < end) {
        const Glyph& glyph = FindGlyph(face, NextCode(text));
        DrawGlyph(canvas, face, glyph, x, baseline, color, clip_left, clip_right);
        x += glyph.step;
    }
    if (clipped) DrawGlyph(canvas, face, ellipsis, x, baseline, color, clip_left, clip_right);
}

String LimitUtf8(const String& text, unsigned int max_bytes) {
    if (text.length() <= max_bytes) return text;
    while (max_bytes && (static_cast<uint8_t>(text[max_bytes]) & 0xC0) == 0x80) --max_bytes;
    return text.substring(0, max_bytes);
}
