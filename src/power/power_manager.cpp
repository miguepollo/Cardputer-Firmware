/*
 * Cardputer ADV - Power Manager Implementation
 */

#include "power/power_manager.hpp"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_adc/adc_oneshot.h"
#include "core/cardputer_config.hpp"

static const char* TAG = "PowerManager";

namespace power {

void PowerManager::init() {
    ESP_LOGI(TAG, "Iniciando Power Manager...");

    // TODO: Configurar ADC para lectura de batería
    // adc_oneshot_unit_handle_t adc_handle;
    // ...

    // Leer batería inicial
    readBattery();

    // Publicar estado inicial
    core::events::BatteryEventData event;
    event.percentage = battery_percentage_;
    event.voltage = battery_voltage_;
    core::EventBus::getInstance().publish(
        core::EventType::BATTERY_LEVEL_CHANGED,
        &event,
        sizeof(event)
    );

    initialized_ = true;
    ESP_LOGI(TAG, "Power Manager iniciado - Batería: %.1f%% (%.2fV)",
             battery_percentage_, battery_voltage_);
}

void PowerManager::update() {
    if (!initialized_) return;

    readBattery();
    checkSleepThresholds();
}

void PowerManager::readBattery() {
    // TODO: Leer ADC real del pin de batería
    // Por ahora, valor simulado

    static uint32_t last_read = 0;
    uint32_t now = xTaskGetTickCount();

    // Solo leer cada 5 segundos
    if (now - last_read < pdMS_TO_TICKS(5000)) return;
    last_read = now;

    // Placeholder - implementar lectura ADC real
    // float adc_raw = read_adc(cardputer::pins::BATTERY_ADC);
    // battery_voltage_ = (adc_raw / 4095.0f) * ADC_VREF * VOLTAGE_DIVIDER;

    // Simulación (decremento lento para demo)
    static float sim_battery = 100.0f;
    sim_battery -= 0.01f;
    if (sim_battery < 0) sim_battery = 100.0f;

    battery_percentage_ = sim_battery;
    battery_voltage_ = 3.0f + (battery_percentage_ / 100.0f) * 1.2f;

    // Publicar cambio si significativo
    static float last_percentage = 0;
    if (battery_percentage_ - last_percentage > 1.0f ||
        last_percentage - battery_percentage_ > 1.0f) {

        core::events::BatteryEventData event;
        event.percentage = battery_percentage_;
        event.voltage = battery_voltage_;
        core::EventBus::getInstance().publish(
            core::EventType::BATTERY_LEVEL_CHANGED,
            &event,
            sizeof(event)
        );

        last_percentage = battery_percentage_;
    }
}

void PowerManager::checkSleepThresholds() {
    if (battery_percentage_ < cardputer::power::BATTERY_DEEP_SLEEP_THRESHOLD) {
        ESP_LOGW(TAG, "Batería crítica (%.1f%%), entrando deep sleep", battery_percentage_);

        // Publicar evento
        core::EventBus::getInstance().publish(core::EventType::BATTERY_LOW);
        core::EventBus::getInstance().publish(core::EventType::ENTERING_SLEEP);

        enterDeepSleep();
    } else if (battery_percentage_ < cardputer::power::BATTERY_LIGHT_SLEEP_THRESHOLD) {
        // Light sleep si está inactivo
        // TODO: Implementar detección de inactividad
        ESP_LOGD(TAG, "Batería baja (%.1f%%), considerando light sleep",
                 battery_percentage_);
    }
}

void PowerManager::enterLightSleep() {
    ESP_LOGI(TAG, "Entrando en light sleep...");

    // TODO: Configurar fuentes de wake-up
    // esp_sleep_enable_ext0_wakeup(cardputer::pins::BTN_OK, 0);

    // Light sleep
    // esp_light_sleep_start();
}

void PowerManager::enterDeepSleep() {
    ESP_LOGI(TAG, "Entrando en deep sleep...");

    // Configurar wake-up con botón GPIO0
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);

    // Deep sleep
    esp_deep_sleep_start();
}

} // namespace power
