/*
 * Cardputer ADV Firmware
 * Main entry point - Arduino framework version
 */

#include <Arduino.h>
#include "core/event_bus.hpp"
#include "core/cardputer_config.hpp"
#include "ui/ui_manager.hpp"
#include "wifi/wifi_manager.hpp"
#include "power/power_manager.hpp"
#include "weather/weather_manager.hpp"
#include "youtube/youtube_manager.hpp"
#include "dashboard/dashboard_manager.hpp"
#include "files/file_manager.hpp"

static const char* TAG = "MAIN";

// Task handles
TaskHandle_t uiTaskHandle = nullptr;
TaskHandle_t networkTaskHandle = nullptr;
TaskHandle_t powerTaskHandle = nullptr;

// UI Task (alta prioridad para responsividad)
static void uiTask(void* pvParameters) {
    ESP_LOGI(TAG, "UI Task iniciada");

    auto* ui_manager = ui::UIManager::getInstance();
    ui_manager->init();

    while (true) {
        ui_manager->update();
        vTaskDelay(pdMS_TO_TICKS(16)); // ~60 FPS
    }
}

// Network Task (WiFi, APIs)
static void networkTask(void* pvParameters) {
    ESP_LOGI(TAG, "Network Task iniciada");

    auto* wifi_manager = wifi::WifiManager::getInstance();
    wifi_manager->init();

    auto* weather_manager = weather::WeatherManager::getInstance();
    weather_manager->init();

    auto* youtube_manager = youtube::YoutubeManager::getInstance();
    youtube_manager->init();

    while (true) {
        wifi_manager->update();
        weather_manager->update();
        youtube_manager->update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// Power Monitor Task
static void powerTask(void* pvParameters) {
    ESP_LOGI(TAG, "Power Task iniciada");

    auto* power_manager = power::PowerManager::getInstance();
    power_manager->init();

    while (true) {
        power_manager->update();
        vTaskDelay(pdMS_TO_TICKS(5000)); // Chequear cada 5s
    }
}

void setup() {
    Serial.begin(115200);
    delay(100);

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  Cardputer ADV Firmware Iniciando...");
    ESP_LOGI(TAG, "========================================");

    // Inicializar SD card
    auto* file_manager = files::FileManager::getInstance();
    if (file_manager->init()) {
        ESP_LOGI(TAG, "SD card montada en %s", file_manager->getMountPoint());
    } else {
        ESP_LOGW(TAG, "No se pudo montar SD card");
    }

    // Inicializar Dashboard
    auto* dashboard_manager = dashboard::DashboardManager::getInstance();
    dashboard_manager->init();

    // Inicializar Event Bus
    if (!core::EventBus::getInstance().init()) {
        ESP_LOGE(TAG, "Error al iniciar Event Bus");
        return;
    }
    ESP_LOGI(TAG, "Event Bus iniciado");

    // Crear tareas
    xTaskCreatePinnedToCore(uiTask, "ui_task", 8192, nullptr, 5, &uiTaskHandle, 1);
    xTaskCreatePinnedToCore(networkTask, "network_task", 4096, nullptr, 4, &networkTaskHandle, 0);
    xTaskCreatePinnedToCore(powerTask, "power_task", 2048, nullptr, 3, &powerTaskHandle, 0);

    ESP_LOGI(TAG, "Todas las tareas creadas");
    ESP_LOGI(TAG, "Setup completo - RAM libre: %d bytes", ESP.getFreeHeap());
}

void loop() {
    // El loop principal no hace nada, las tareas corren en FreeRTOS
    vTaskDelay(pdMS_TO_TICKS(10000));
}
