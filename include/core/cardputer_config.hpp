/*
 * Cardputer ADV - Configuration
 * M5Stack Cardputer ADV v1.0
 * ESP32-S3FN8 + ST7789V2 240x135
 */

#ifndef CARDPUTER_CONFIG_HPP
#define CARDPUTER_CONFIG_HPP

#include <cstdint>
#include <cstddef>

namespace cardputer {

// ========== Hardware Pins - M5Stack Cardputer ADV v1.0 ==========
// Basado en schematic oficial Sch_M5CardputerAdv_v1.0

namespace pins {
    // ========== ST7789V Display (Página 3 del schematic) ==========
    constexpr int TFT_MISO = -1;   // No conectado (solo escritura)
    constexpr int TFT_MOSI = 35;
    constexpr int TFT_SCLK = 36;
    constexpr int TFT_CS   = 37;
    constexpr int TFT_DC   = 38;
    constexpr int TFT_RST  = 40;
    constexpr int TFT_BL   = 41;

    // ========== microSD Card (Página 3) ==========
    constexpr int SD_MOSI = 33;
    constexpr int SD_MISO = 34;
    constexpr int SD_CLK  = 36;  // Compartido con display
    constexpr int SD_CS   = 32;

    // ========== I2C (ES8311 Audio + BMI270 IMU) (Página 4) ==========
    constexpr int I2C_SDA = 18;
    constexpr int I2C_SCL = 8;

    // ========== IR Transmitter (Página 4) ==========
    constexpr int IR_TX   = 3;

    // ========== Keyboard Matrix 4x14 (Página 4) ==========
    constexpr int KB_ROW0 = 1;
    constexpr int KB_ROW1 = 2;
    constexpr int KB_ROW2 = 42;
    constexpr int KB_ROW3 = 45;

    // Shift register 74HC164 para columnas
    constexpr int KB_SR_DATA  = 13;
    constexpr int KB_SR_CLK   = 12;
    constexpr int KB_SR_LATCH = 11;

    // ========== LED / Backlight ==========
    constexpr int LED_PIN = 41;  // TFT_BL (GPIO41)

    // ========== Audio ES8311 I2S (Página 4) ==========
    constexpr int AUDIO_I2S_BCK  = 15;
    constexpr int AUDIO_I2S_LRCK = 16;
    constexpr int AUDIO_I2S_DIN  = 17;
    constexpr int AUDIO_DFR_MUTE = 7;

    // ========== Battery ADC (Página 4) ==========
    constexpr int BATTERY_ADC = 10;

    // ========== Boot Button ==========
    constexpr int BTN_BOOT = 0;
}

// ========== Display ==========
namespace display {
    constexpr int WIDTH  = 240;
    constexpr int HEIGHT = 135;
    constexpr int FPS    = 60;
}

// ========== Keyboard ==========
namespace keyboard {
    constexpr int ROWS = 4;
    constexpr int COLS = 14;
    constexpr int TOTAL_KEYS = ROWS * COLS;
}

// ========== Power Management ==========
namespace power {
    constexpr float BATTERY_MAX_VOLTAGE = 4.2f;
    constexpr float BATTERY_MIN_VOLTAGE = 3.0f;

    // Umbrales de batería para sleep
    constexpr float BATTERY_DEEP_SLEEP_THRESHOLD = 20.0f;
    constexpr float BATTERY_LIGHT_SLEEP_THRESHOLD = 60.0f;
}

// ========== WiFi ==========
namespace wifi {
    constexpr int MAX_NETWORKS = 20;
    constexpr int CONNECTION_TIMEOUT_MS = 30000;
}

// ========== Storage ==========
namespace storage {
    constexpr char SD_MOUNT_POINT[] = "/sd";
    constexpr char CONFIG_DIR[] = "/sd/cardputer/config";
    constexpr char ICONS_DIR[] = "/sd/cardputer/icons";
    constexpr char IR_DIR[] = "/sd/cardputer/ir";
    constexpr char WORDLISTS_DIR[] = "/sd/cardputer/wordlists";
}

// ========== System ==========
namespace system {
    constexpr int EVENT_QUEUE_SIZE = 32;
    constexpr int STACK_SIZE_UI = 8192;
    constexpr int STACK_SIZE_NETWORK = 4096;
    constexpr int STACK_SIZE_AUDIO = 4096;
    constexpr int STACK_SIZE_KEYBOARD = 2048;

    // PSRAM (8MB en ESP32-S3FN8)
    constexpr bool HAS_PSRAM = true;
    constexpr size_t PSRAM_SIZE = 8 * 1024 * 1024;
}

// ========== Audio (ES8311) ==========
namespace audio {
    constexpr int SAMPLE_RATE = 44100;
    constexpr int BUFFER_SIZE = 512;
    constexpr int I2C_ADDRESS = 0x18;  // ES8311 I2C address
}

// ========== IMU (BMI270) ==========
namespace imu {
    constexpr int I2C_ADDRESS = 0x69;
}

// ========== Battery ==========
namespace battery {
    constexpr float ADC_VREF = 3.3f;
    constexpr int ADC_RESOLUTION = 4095;  // 12-bit
    constexpr float VOLTAGE_DIVIDER = 2.0f;
}

} // namespace cardputer

#endif // CARDPUTER_CONFIG_HPP
