#pragma once

#include <Adafruit_GFX.h>

void DrawVietnamese(GFXcanvas16& canvas, const char* text, int x, int center_y,
                    uint8_t size, uint16_t color, int max_width, bool centered);
// Cut at a code point boundary so route name limits never split a UTF-8 glyph.
String LimitUtf8(const String& text, unsigned int max_bytes);
