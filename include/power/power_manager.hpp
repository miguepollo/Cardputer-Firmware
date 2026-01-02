/*
 * Cardputer ADV - Power Manager
 * Gestión de batería y modos de sleep
 */

#ifndef POWER_MANAGER_HPP
#define POWER_MANAGER_HPP

#include "core/event_bus.hpp"

namespace power {

// Singleton Power Manager
class PowerManager {
public:
    static PowerManager& getInstance() {
        static PowerManager instance;
        return instance;
    }

    // No copiable
    PowerManager(const PowerManager&) = delete;
    PowerManager& operator=(const PowerManager&) = delete;

    void init();
    void update();

    float getBatteryPercentage() const { return battery_percentage_; }
    float getBatteryVoltage() const { return battery_voltage_; }

private:
    PowerManager() = default;
    ~PowerManager() = default;

    void readBattery();
    void checkSleepThresholds();
    void enterLightSleep();
    void enterDeepSleep();

    float battery_percentage_ = 100.0f;
    float battery_voltage_ = 4.2f;
    bool initialized_ = false;
};

} // namespace power

#endif // POWER_MANAGER_HPP
