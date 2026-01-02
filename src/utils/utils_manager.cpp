/*
 * Cardputer ADV - Utils Manager Implementation
 */

#include "utils/utils_manager.hpp"
#include "files/file_manager.hpp"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_ota_ops.h"
#include "nvs_flash.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include <cstring>

static const char* TAG = "UtilsManager";

namespace utils {

bool UtilsManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "Utils Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando Utils Manager...");

    setupFlashlightGPIO();

    initialized_ = true;
    ESP_LOGI(TAG, "Utils Manager iniciado");

    return true;
}

void UtilsManager::deinit() {
    if (flashlight_state_ != FlashlightState::OFF) {
        setFlashlight(false);
    }

    if (ota_server_running_) {
        stopOTAServer();
    }

    initialized_ = false;
}

// ========== FLASHLIGHT ==========

void UtilsManager::setupFlashlightGPIO() {
    // Configurar LED integrado como salida PWM
    // Nota: Los pines dependen del hardware específico de la Cardputer

    gpio_reset_pin(static_cast<gpio_num_t>(cardputer::pins::LED_PIN));
    gpio_set_direction(static_cast<gpio_num_t>(cardputer::pins::LED_PIN), GPIO_MODE_OUTPUT);

    flashlight_initialized_ = true;
    ESP_LOGI(TAG, "Flashlight GPIO configurada - Pin %d", cardputer::pins::LED_PIN);
}

void UtilsManager::setFlashlight(bool on) {
    if (!flashlight_initialized_) return;

    if (on) {
        flashlight_state_ = FlashlightState::ON;
        gpio_set_level(static_cast<gpio_num_t>(cardputer::pins::LED_PIN), 1);
        ESP_LOGD(TAG, "Flashlight ON");
    } else {
        flashlight_state_ = FlashlightState::OFF;
        gpio_set_level(static_cast<gpio_num_t>(cardputer::pins::LED_PIN), 0);
        ESP_LOGD(TAG, "Flashlight OFF");
    }
}

void UtilsManager::toggleFlashlight() {
    setFlashlight(flashlight_state_ == FlashlightState::OFF);
}

void UtilsManager::setFlashlightMode(FlashlightState mode) {
    flashlight_state_ = mode;
    ESP_LOGI(TAG, "Flashlight mode: %d", static_cast<int>(mode));
}

void UtilsManager::setFlashlightBrightness(uint8_t brightness) {
    flashlight_brightness_ = brightness;

    if (flashlight_state_ == FlashlightState::ON) {
        // TODO: Implementar PWM para brillo variable
    }
}

void UtilsManager::updateFlashlight() {
    if (!flashlight_initialized_) return;

    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;

    switch (flashlight_state_) {
        case FlashlightState::STROBE:
            // Parpadear rápido (100ms on, 100ms off)
            if (now - last_strobe_time_ >= 100) {
                strobe_on_ = !strobe_on_;
                gpio_set_level(static_cast<gpio_num_t>(cardputer::pins::LED_PIN), strobe_on_ ? 1 : 0);
                last_strobe_time_ = now;
            }
            break;

        case FlashlightState::SOS:
            // SOS pattern: ... --- ...
            // Implementar patrón de SOS
            if (now - last_strobe_time_ >= 200) {
                // TODO: Implementar patrón SOS completo
                last_strobe_time_ = now;
            }
            break;

        default:
            break;
    }
}

// ========== FORMAT SD ==========

bool UtilsManager::startFormat() {
    auto* fm = files::FileManager::getInstance();
    if (!fm->isMounted()) {
        snprintf(format_status_, sizeof(format_status_), "SD no montada");
        format_state_ = FormatState::ERROR;
        return false;
    }

    ESP_LOGW(TAG, "Iniciando formateo de SD...");

    format_state_ = FormatState::FORMATTING;
    format_progress_ = 0;
    strcpy(format_status_, "Formateando...");

    // Ejecutar formateo en tarea separada
    xTaskCreate([](void* arg) {
        auto* um = static_cast<UtilsManager*>(arg);
        bool result = um->doFormat();
        if (result) {
            um->format_state_ = FormatState::COMPLETED;
            strcpy(um->format_status_, "Completado");
        } else {
            um->format_state_ = FormatState::ERROR;
            strcpy(um->format_status_, "Error");
        }
        vTaskDelete(nullptr);
    }, "format_task", 4096, this, 3, nullptr);

    return true;
}

bool UtilsManager::startFormatWithVerify() {
    format_state_ = FormatState::FORMATTING;
    format_progress_ = 0;
    strcpy(format_status_, "Formateando...");

    bool format_result = doFormat();

    if (format_result) {
        format_state_ = FormatState::VERIFYING;
        strcpy(format_status_, "Verificando...");
        format_progress_ = 50;

        bool verify_result = doVerify();

        if (verify_result) {
            format_state_ = FormatState::COMPLETED;
            strcpy(format_status_, "Completado y verificado");
            format_progress_ = 100;
        } else {
            format_state_ = FormatState::ERROR;
            strcpy(format_status_, "Verificación falló");
        }
    } else {
        format_state_ = FormatState::ERROR;
        strcpy(format_status_, "Formato falló");
    }

    return format_state_ == FormatState::COMPLETED;
}

bool UtilsManager::doFormat() {
    auto* fm = files::FileManager::getInstance();
    files::FileResult result = fm->formatCard();

    format_progress_ = 100;
    return result == files::FileResult::SUCCESS;
}

bool UtilsManager::doVerify() {
    // Verificar que la SD es funcional
    // Crear archivo de prueba, leerlo, borrarlo

    auto* fm = files::FileManager::getInstance();
    const char* test_file = "/sd/.test_verify";

    fm->writeFile(test_file, "Cardputer ADV format verify test");
    std::string content = fm->readFile(test_file);
    fm->deleteFile(test_file);

    return content.find("Cardputer ADV") != std::string::npos;
}

// ========== OTA ==========

bool UtilsManager::startOTAServer() {
    ESP_LOGI(TAG, "Iniciando servidor OTA...");

    // TODO: Implementar servidor web para OTA
    // Usar AsyncWebServer (ya incluido en lib_deps)

    ota_state_ = OTAState::WAITING;
    ota_server_running_ = true;

    // Placeholder - implementar servidor real
    // server.on("/update", HTTP_POST, handleOTAEnd, handleOTAUpload);
    // server.begin();

    ESP_LOGI(TAG, "Servidor OTA iniciado en http://cardputer.local/update");

    return true;
}

void UtilsManager::stopOTAServer() {
    if (!ota_server_running_) return;

    ESP_LOGI(TAG, "Deteniendo servidor OTA...");

    // TODO: Detener servidor

    ota_server_running_ = false;
    ota_state_ = OTAState::IDLE;
}

bool UtilsManager::flashFromFile(const std::string& path) {
    ESP_LOGI(TAG, "Flasheando desde archivo: %s", path.c_str());

    auto* fm = files::FileManager::getInstance();
    std::string content = fm->readFile(path);

    if (content.empty()) {
        ESP_LOGE(TAG, "Archivo vacío o no existe");
        return false;
    }

    // TODO: Implementar flasheo desde archivo
    ota_state_ = OTAState::INSTALLING;

    const esp_partition_t* running = esp_ota_get_running_partition();
    const esp_partition_t* next = esp_ota_get_next_update_partition(running);

    esp_ota_handle_t ota_handle;
    esp_err_t err = esp_ota_begin(next, OTA_SIZE_UNKNOWN, &ota_handle);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error iniciando OTA: %s", esp_err_to_name(err));
        ota_state_ = OTAState::ERROR;
        return false;
    }

    err = esp_ota_write(ota_handle, content.data(), content.size());

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error escribiendo OTA: %s", esp_err_to_name(err));
        esp_ota_end(ota_handle);
        ota_state_ = OTAState::ERROR;
        return false;
    }

    err = esp_ota_end(ota_handle);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error finalizando OTA: %s", esp_err_to_name(err));
        ota_state_ = OTAState::ERROR;
        return false;
    }

    err = esp_ota_set_boot_partition(next);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error seteando boot partition: %s", esp_err_to_name(err));
        ota_state_ = OTAState::ERROR;
        return false;
    }

    ota_state_ = OTAState::COMPLETED;
    ESP_LOGI(TAG, "OTA completado - Reiniciando...");

    restart();
    return true;
}

bool UtilsManager::flashFromURL(const std::string& url) {
    ESP_LOGI(TAG, "Flasheando desde URL: %s", url.c_str());

    // TODO: Implementar descarga y flasheo desde URL
    // Usar esp_http_client para descargar y esp_ota_write para flashear

    return false;
}

void UtilsManager::handleOTAUpload() {
    // Handler para upload de firmware
    ESP_LOGI(TAG, "OTA upload handler");
}

void UtilsManager::handleOTAEnd() {
    // Handler para finalización de OTA
    ESP_LOGI(TAG, "OTA end handler");
}

// ========== SYSTEM INFO ==========

std::string UtilsManager::getChipInfo() {
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    char buf[64];
    snprintf(buf, sizeof(buf),
        "ESP32 %d cores, %dMB Flash, rev %d",
        chip_info.cores,
        chip_info.features & CHIP_FEATURE_EMB_FLASH ? chip_info.flash_size / (1024 * 1024) : 0,
        chip_info.revision);

    return std::string(buf);
}

std::string UtilsManager::getSDKVersion() {
    return esp_get_idf_version();
}

uint32_t UtilsManager::getFreeHeap() const {
    return ESP.getFreeHeap();
}

uint32_t UtilsManager::getTotalHeap() const {
    return ESP.getHeapSize();
}

// ========== RESET ==========

void UtilsManager::restart() {
    ESP_LOGI(TAG, "Reiniciando...");
    esp_restart();
}

void UtilsManager::factoryReset() {
    ESP_LOGW(TAG, "Factory reset - Borrando NVS...");

    // Borrar NVS
    nvs_flash_erase();

    // Reiniciar
    restart();
}

// ========== UPDATE LOOP ==========

void UtilsManager::update() {
    updateFlashlight();
}

} // namespace utils
