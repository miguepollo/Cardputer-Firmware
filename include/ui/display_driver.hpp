/*
 * Cardputer ADV - Display Driver
 * TFT_eSPI wrapper para renderizado de UI
 */

#ifndef DISPLAY_DRIVER_HPP
#define DISPLAY_DRIVER_HPP

#include <TFT_eSPI.h>
#include <SPI.h>
#include "cardputer_config.hpp"

namespace ui {

// Colores (RGB565)
namespace colors {
    constexpr uint16_t BLACK = 0x0000;
    constexpr uint16_t WHITE = 0xFFFF;
    constexpr uint16_t GRAY = 0x8410;       // 128/256
    constexpr uint16_t DARK_GRAY = 0x4208;  // 64/256
    constexpr uint16_t RED = 0xF800;
    constexpr uint16_t GREEN = 0x07E0;
    constexpr uint16_t BLUE = 0x001F;
    constexpr uint16_t YELLOW = 0xFFE0;
    constexpr uint16_t CYAN = 0x07FF;
    constexpr uint16_t MAGENTA = 0xF81F;
    constexpr uint16_t ORANGE = 0xFD20;

    // Colores de la UI
    constexpr uint16_t BACKGROUND = 0x0000;       // Negro
    constexpr uint16_t PRIMARY = 0x07FF;          // Cyan
    constexpr uint16_t SECONDARY = 0xF800;        // Rojo
    constexpr uint16_t ACCENT = 0xFFE0;           // Amarillo
    constexpr uint16_t TEXT = 0xFFFF;             // Blanco
    constexpr uint16_t TEXT_DIM = 0x8410;         // Gris
    constexpr uint16_t SELECTED = 0x07E0;         // Verde
    constexpr uint16_t DISABLED = 0x4208;         // Gris oscuro
}

// Fuente sizes
enum class FontSize : uint8_t {
    SMALL,
    MEDIUM,
    LARGE,
    TITLE
};

// Singleton Display Driver
class DisplayDriver {
public:
    static DisplayDriver& getInstance() {
        static DisplayDriver instance;
        return instance;
    }

    // No copiable
    DisplayDriver(const DisplayDriver&) = delete;
    DisplayDriver& operator=(const DisplayDriver&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Control básico
    void on();
    void off();
    bool isOn() const { return display_on_; }

    // Clear
    void clear(uint16_t color = colors::BACKGROUND);
    void clearRect(int x, int y, int w, int h, uint16_t color = colors::BACKGROUND);

    // Renderizado primitivo
    void drawPixel(int x, int y, uint16_t color);
    void drawLine(int x0, int y0, int x1, int y1, uint16_t color);
    void drawRect(int x, int y, int w, int h, uint16_t color);
    void fillRect(int x, int y, int w, int h, uint16_t color);
    void drawRoundRect(int x, int y, int w, int h, int r, uint16_t color);
    void fillRoundRect(int x, int y, int w, int h, int r, uint16_t color);
    void drawCircle(int x, int y, int r, uint16_t color);
    void fillCircle(int x, int y, int r, uint16_t color);

    // Texto
    void setFont(FontSize size);
    void setTextSize(uint8_t size);
    void setTextColor(uint16_t color);
    void setTextColor(uint16_t fg, uint16_t bg);
    void setTextDatum(uint8_t datum);
    void setTextPadding(uint16_t x);

    void drawString(const char* string, int x, int y);
    void drawString(const char* string, int x, int y, uint16_t color);
    void drawCentreString(const char* string, int x, int y);
    void drawRightString(const char* string, int x, int y);

    int textWidth(const char* string);
    int fontHeight();
    int getStringWidth(const char* str);

    // Iconos (1-bit bitmaps)
    void drawIcon1Bit(const uint8_t* bitmap, int x, int y, int w, int h,
                      uint16_t fg_color, uint16_t bg_color = colors::BACKGROUND);

    // Scroll
    void scrollVertical(int16_t lines);
    void scrollHorizontal(int16_t pixels);

    // Progress bar
    void drawProgressBar(int x, int y, int w, int h, uint8_t progress,
                        uint16_t color = colors::PRIMARY);

    // Battery indicator
    void drawBattery(int x, int y, float percentage, bool charging = false);

    // Status indicator (punto)
    void drawStatusDot(int x, int y, bool online, bool error = false);

    // Double buffering (para transiciones)
    void* getBuffer();
    void pushBuffer(int x, int y, int w, int h);
    void pushSprite(int x, int y);

    // Transiciones
    void fadeIn(int ms = 200);
    void fadeOut(int ms = 200);
    void slideLeft(int ms = 200);
    void slideRight(int ms = 200);

    // Utilidades
    int width() const { return width_; }
    int height() const { return height_; }
    uint16_t color565(uint8_t r, uint8_t g, uint8_t b);

    // TFT_eSPI instance (para acceso directo si es necesario)
    TFT_eSPI& tft() { return tft_; }

private:
    DisplayDriver() = default;
    ~DisplayDriver() = default;

    TFT_eSPI tft_;
    bool display_on_ = false;
    int width_ = cardputer::display::WIDTH;
    int height_ = cardputer::display::HEIGHT;

    // Double buffer
    uint16_t* buffer_ = nullptr;
    size_t buffer_size_ = 0;
};

} // namespace ui

#endif // DISPLAY_DRIVER_HPP
