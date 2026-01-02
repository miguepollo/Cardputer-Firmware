/*
 * Cardputer ADV - Display Driver Implementation
 */

#include "ui/display_driver.hpp"
#include "esp_log.h"
#include <cstring>

static const char* TAG = "DisplayDriver";

namespace ui {

bool DisplayDriver::init() {
    ESP_LOGI(TAG, "Iniciando display...");

    tft_.begin();
    tft_.setRotation(1);  // Horizontal para Cardputer
    tft_.fillScreen(colors::BACKGROUND);

    width_ = tft_.width();
    height_ = tft_.height();

    ESP_LOGI(TAG, "Display iniciado: %dx%d", width_, height_);

    display_on_ = true;

    // Allocar buffer para double buffering (opcional)
    // buffer_size_ = width_ * height_ * 2;
    // buffer_ = (uint16_t*)ps_malloc(buffer_size_);

    return true;
}

void DisplayDriver::deinit() {
    off();
    if (buffer_) {
        free(buffer_);
        buffer_ = nullptr;
    }
}

void DisplayDriver::on() {
    if (!display_on_) {
        tft_.writecommand(0x11); // Sleep out
        delay(120);
        display_on_ = true;
    }
}

void DisplayDriver::off() {
    if (display_on_) {
        tft_.writecommand(0x10); // Sleep in
        display_on_ = false;
    }
}

void DisplayDriver::clear(uint16_t color) {
    tft_.fillScreen(color);
}

void DisplayDriver::clearRect(int x, int y, int w, int h, uint16_t color) {
    tft_.fillRect(x, y, w, h, color);
}

void DisplayDriver::drawPixel(int x, int y, uint16_t color) {
    tft_.drawPixel(x, y, color);
}

void DisplayDriver::drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
    tft_.drawLine(x0, y0, x1, y1, color);
}

void DisplayDriver::drawRect(int x, int y, int w, int h, uint16_t color) {
    tft_.drawRect(x, y, w, h, color);
}

void DisplayDriver::fillRect(int x, int y, int w, int h, uint16_t color) {
    tft_.fillRect(x, y, w, h, color);
}

void DisplayDriver::drawRoundRect(int x, int y, int w, int h, int r, uint16_t color) {
    tft_.drawRoundRect(x, y, w, h, r, color);
}

void DisplayDriver::fillRoundRect(int x, int y, int w, int h, int r, uint16_t color) {
    tft_.fillRoundRect(x, y, w, h, r, color);
}

void DisplayDriver::drawCircle(int x, int y, int r, uint16_t color) {
    tft_.drawCircle(x, y, r, color);
}

void DisplayDriver::fillCircle(int x, int y, int r, uint16_t color) {
    tft_.fillCircle(x, y, r, color);
}

void DisplayDriver::setFont(FontSize size) {
    switch (size) {
        case FontSize::SMALL:
            tft_.setTextFont(1);  // 8x8
            break;
        case FontSize::MEDIUM:
            tft_.setTextFont(2);  // 12x16
            break;
        case FontSize::LARGE:
            tft_.setTextFont(4);  // 26x48
            break;
        case FontSize::TITLE:
            tft_.setTextFont(6);  // 48x75 (puede ser muy grande)
            break;
    }
}

void DisplayDriver::setTextSize(uint8_t size) {
    tft_.setTextSize(size);
}

void DisplayDriver::setTextColor(uint16_t color) {
    tft_.setTextColor(color);
}

void DisplayDriver::setTextColor(uint16_t fg, uint16_t bg) {
    tft_.setTextColor(fg, bg);
}

void DisplayDriver::setTextDatum(uint8_t datum) {
    tft_.setTextDatum(datum);
}

void DisplayDriver::setTextPadding(uint16_t x) {
    tft_.setTextPadding(x);
}

void DisplayDriver::drawString(const char* string, int x, int y) {
    tft_.drawString(string, x, y);
}

void DisplayDriver::drawString(const char* string, int x, int y, uint16_t color) {
    tft_.setTextColor(color);
    tft_.drawString(string, x, y);
}

void DisplayDriver::drawCentreString(const char* string, int x, int y) {
    tft_.drawCentreString(string, x, y);
}

void DisplayDriver::drawRightString(const char* string, int x, int y) {
    tft_.drawRightString(string, x, y);
}

int DisplayDriver::textWidth(const char* string) {
    return tft_.textWidth(string);
}

int DisplayDriver::fontHeight() {
    return tft_.fontHeight();
}

int DisplayDriver::getStringWidth(const char* str) {
    return tft_.textWidth(str);
}

void DisplayDriver::drawIcon1Bit(const uint8_t* bitmap, int x, int y, int w, int h,
                                  uint16_t fg_color, uint16_t bg_color) {
    // Dibujar bitmap 1-bit (cada byte es 8 pixels horizontal)
    int bytesPerRow = (w + 7) / 8;

    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int byteIndex = row * bytesPerRow + col / 8;
            int bitIndex = 7 - (col % 8);

            bool set = (bitmap[byteIndex] >> bitIndex) & 1;

            tft_.drawPixel(x + col, y + row, set ? fg_color : bg_color);
        }
    }
}

void DisplayDriver::scrollVertical(int16_t lines) {
    tft_.scrollVertical(lines);
}

void DisplayDriver::scrollHorizontal(int16_t pixels) {
    tft_.scrollHorizontal(pixels); // Si está disponible
}

void DisplayDriver::drawProgressBar(int x, int y, int w, int h, uint8_t progress,
                                     uint16_t color) {
    // Background
    tft_.fillRoundRect(x, y, w, h, h/2, colors::DARK_GRAY);

    // Progress
    int fill_width = (w * progress) / 100;
    if (fill_width > 0) {
        tft_.fillRoundRect(x, y, fill_width, h, h/2, color);
    }

    // Border
    tft_.drawRoundRect(x, y, w, h, h/2, colors::WHITE);

    // Texto de porcentaje
    if (h >= 12) {
        char pct[8];
        snprintf(pct, sizeof(pct), "%d%%", progress);
        setFont(FontSize::SMALL);
        drawCentreString(pct, x + w/2, y + h/2);
    }
}

void DisplayDriver::drawBattery(int x, int y, float percentage, bool charging) {
    const int w = 24;
    const int h = 10;
    const int tip = 3;

    // Color según nivel
    uint16_t color = colors::GREEN;
    if (percentage < 20) color = colors::RED;
    else if (percentage < 60) color = colors::YELLOW;

    // Body (outline)
    tft_.drawRect(x, y, w, h, colors::WHITE);

    // Tip
    tft_.fillRect(x + w, y + 2, tip, h - 4, colors::WHITE);

    // Fill
    if (percentage > 0) {
        int fill_w = (w - 2) * (percentage / 100.0f);
        tft_.fillRect(x + 1, y + 1, fill_w, h - 2, color);
    }

    // Charging indicator
    if (charging) {
        tft_.fillTriangle(x + w/2 - 2, y + 2,
                         x + w/2 + 2, y + 2,
                         x + w/2, y + h - 2,
                         colors::YELLOW);
    }
}

void DisplayDriver::drawStatusDot(int x, int y, bool online, bool error) {
    const int radius = 4;

    if (error) {
        // Rojo parpadeando si hay error
        uint32_t ms = millis();
        if ((ms / 500) % 2 == 0) {
            tft_.fillCircle(x, y, radius, colors::RED);
        } else {
            tft_.fillCircle(x, y, radius, colors::BACKGROUND);
        }
    } else if (online) {
        // Verde si online
        tft_.fillCircle(x, y, radius, colors::GREEN);
    } else {
        // Rojo sólido si offline
        tft_.fillCircle(x, y, radius, colors::RED);
    }
}

void* DisplayDriver::getBuffer() {
    return buffer_;
}

void DisplayDriver::pushBuffer(int x, int y, int w, int h) {
    if (buffer_) {
        tft_.pushRect(x, y, w, h, (uint16_t*)buffer_);
    }
}

void DisplayDriver::pushSprite(int x, int y) {
    if (buffer_) {
        tft_.pushImage(x, y, width_, height_, (uint16_t*)buffer_);
    }
}

void DisplayDriver::fadeIn(int ms) {
    // Simular fadeIn con delay
    // En hardware real sin PWM de backlight, esto es solo un delay
    delay(ms);
}

void DisplayDriver::fadeOut(int ms) {
    delay(ms);
}

void DisplayDriver::slideLeft(int ms) {
    // TODO: Implementar animación de slide
    delay(ms);
}

void DisplayDriver::slideRight(int ms) {
    // TODO: Implementar animación de slide
    delay(ms);
}

uint16_t DisplayDriver::color565(uint8_t r, uint8_t g, uint8_t b) {
    return tft_.color565(r, g, b);
}

} // namespace ui
