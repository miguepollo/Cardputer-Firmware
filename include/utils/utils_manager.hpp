/*
 * Cardputer ADV - Utils Manager
 * Flashlight, Format SD, OTA updates
 */

#ifndef UTILS_MANAGER_HPP
#define UTILS_MANAGER_HPP

#include <string>
#include "core/event_bus.hpp"

namespace utils {

// Estados del Utils Manager
enum class FlashlightState : uint8_t {
    OFF,
    ON,
    STROBE,
    SOS
};

enum class FormatState : uint8_t {
    IDLE,
    FORMATTING,
    VERIFYING,
    COMPLETED,
    ERROR
};

enum class OTAState : uint8_t {
    IDLE,
    WAITING,
    DOWNLOADING,
    INSTALLING,
    COMPLETED,
    ERROR
};

// Singleton Utils Manager
class UtilsManager {
public:
    static UtilsManager& getInstance() {
        static UtilsManager instance;
        return instance;
    }

    // No copiable
    UtilsManager(const UtilsManager&) = delete;
    UtilsManager& operator=(const UtilsManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // ========== FLASHLIGHT ==========
    void setFlashlight(bool on);
    void toggleFlashlight();
    bool isFlashlightOn() const { return flashlight_state_ != FlashlightState::OFF; }
    FlashlightState getFlashlightState() const { return flashlight_state_; }

    void setFlashlightMode(FlashlightState mode);
    void setFlashlightBrightness(uint8_t brightness);  // 0-255

    // ========== FORMAT SD ==========
    bool startFormat();
    bool startFormatWithVerify();
    FormatState getFormatState() const { return format_state_; }
    uint8_t getFormatProgress() const { return format_progress_; }
    const char* getFormatStatus() const { return format_status_; }

    // ========== OTA ==========
    bool startOTAServer();
    void stopOTAServer();
    bool isOTAServerRunning() const { return ota_server_running_; }
    OTAState getOTAState() const { return ota_state_; }
    uint8_t getOTAProgress() const { return ota_progress_; }

    // OTA desde archivo
    bool flashFromFile(const std::string& path);
    bool flashFromURL(const std::string& url);

    // ========== SYSTEM INFO ==========
    std::string getChipInfo();
    std::string getSDKVersion();
    uint32_t getFreeHeap() const;
    uint32_t getTotalHeap() const;

    // ========== RESET ==========
    void restart();
    void factoryReset();

    // Update loop
    void update();

private:
    UtilsManager() = default;
    ~UtilsManager() = default;

    // Flashlight
    void setupFlashlightGPIO();
    void updateFlashlight();

    // Format
    bool doFormat();
    bool doVerify();

    // OTA
    void handleOTAUpload();
    void handleOTAEnd();

    // Flashlight state
    FlashlightState flashlight_state_ = FlashlightState::OFF;
    uint8_t flashlight_brightness_ = 255;
    bool flashlight_initialized_ = false;

    // Format state
    FormatState format_state_ = FormatState::IDLE;
    uint8_t format_progress_ = 0;
    char format_status_[64] = {0};

    // OTA state
    OTAState ota_state_ = OTAState::IDLE;
    uint8_t ota_progress_ = 0;
    bool ota_server_running_ = false;

    // Strobe/SOS
    uint32_t last_strobe_time_ = 0;
    bool strobe_on_ = false;

    bool initialized_ = false;
};

} // namespace utils

#endif // UTILS_MANAGER_HPP
