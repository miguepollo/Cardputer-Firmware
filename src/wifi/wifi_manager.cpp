/*
 * Cardputer ADV - WiFi Manager Implementation
 */

#include "wifi/wifi_manager.hpp"
#include "esp_log.h"
#include "esp_spiffs.h"
#include "nvs_flash.h"
#include <cstring>
#include <cstdio>

static const char* TAG = "WifiManager";

// Config file path
constexpr char WIFI_CONFIG_FILE[] = "/sd/cardputer/config/wifi.json";

namespace wifi {

bool WifiManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "WiFi Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando WiFi Manager...");

    // Inicializar stack WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 1;  // Usar NVS para almacenamiento interno

    esp_err_t ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error iniciando WiFi: %s", esp_err_to_name(ret));
        return false;
    }

    // Registrar event handlers
    ret = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                      &WifiManager::wifiEventHandler, this);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error registrando WiFi handler: %s", esp_err_to_name(ret));
        esp_wifi_deinit();
        return false;
    }

    ret = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                      &WifiManager::wifiEventHandler, this);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error registrando IP handler: %s", esp_err_to_name(ret));
        esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                      &WifiManager::wifiEventHandler);
        esp_wifi_deinit();
        return false;
    }

    // Configurar como STA
    ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error configurando modo STA: %s", esp_err_to_name(ret));
        esp_wifi_deinit();
        return false;
    }

    // Cargar configuración guardada
    loadConfigFromFile();

    // Iniciar WiFi
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error arrancando WiFi: %s", esp_err_to_name(ret));
        esp_wifi_deinit();
        return false;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "WiFi Manager iniciado");

    // Si hay red guardada, intentar conectar
    if (hasSavedNetwork()) {
        ESP_LOGI(TAG, "Red guardada encontrada, conectando...");
        connectToSaved();
    }

    return true;
}

void WifiManager::deinit() {
    if (!initialized_) return;

    esp_wifi_stop();
    esp_wifi_deinit();
    esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                  &WifiManager::wifiEventHandler);
    esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                  &WifiManager::wifiEventHandler);

    initialized_ = false;
}

bool WifiManager::startScan() {
    if (!initialized_) {
        ESP_LOGE(TAG, "WiFi Manager no inicializado");
        return false;
    }

    if (state_ == WifiState::SCANNING) {
        ESP_LOGW(TAG, "Escaneo ya en curso");
        return false;
    }

    ESP_LOGI(TAG, "Iniciando escaneo de redes...");
    scan_results_.clear();

    wifi_scan_config_t scan_config = {
        .ssid = nullptr,
        .bssid = nullptr,
        .channel = 0,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
        .scan_time.active.min = 100,
        .scan_time.active.max = 300,
    };

    esp_err_t ret = esp_wifi_scan_start(&scan_config, false);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error iniciando escaneo: %s", esp_err_to_name(ret));
        return false;
    }

    state_ = WifiState::SCANNING;

    // Publicar evento
    core::EventBus::getInstance().publish(core::EventType::WIFI_SCAN_STARTED);

    return true;
}

bool WifiManager::connect(const std::string& ssid, const std::string& password) {
    if (!initialized_) {
        ESP_LOGE(TAG, "WiFi Manager no inicializado");
        return false;
    }

    ESP_LOGI(TAG, "Conectando a %s...", ssid.c_str());

    // Detener escaneo si está activo
    if (state_ == WifiState::SCANNING) {
        esp_wifi_scan_stop();
    }

    // Configurar red
    memset(&wifi_config_, 0, sizeof(wifi_config_t));
    strncpy(reinterpret_cast<char*>(wifi_config_.sta.ssid), ssid.c_str(),
            sizeof(wifi_config_.sta.ssid) - 1);
    strncpy(reinterpret_cast<char*>(wifi_config_.sta.password), password.c_str(),
            sizeof(wifi_config_.sta.password) - 1);

    wifi_config_.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    esp_err_t ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config_);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error configurando WiFi: %s", esp_err_to_name(ret));
        return false;
    }

    state_ = WifiState::CONNECTING;

    // Publicar evento
    core::EventBus::getInstance().publish(core::EventType::WIFI_CONNECTING);

    ret = esp_wifi_connect();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error iniciando conexión: %s", esp_err_to_name(ret));
        state_ = WifiState::CONNECTION_FAILED;

        core::EventBus::getInstance().publish(core::EventType::WIFI_CONNECTION_FAILED);
        return false;
    }

    // Guardar configuración
    saved_ssid_ = ssid;
    saved_password_ = password;
    saveConfigToFile();

    return true;
}

bool WifiManager::connectToSaved() {
    if (!hasSavedNetwork()) {
        ESP_LOGW(TAG, "No hay red guardada");
        return false;
    }

    return connect(saved_ssid_, saved_password_);
}

void WifiManager::disconnect() {
    if (!initialized_) return;

    esp_wifi_disconnect();
    state_ = WifiState::DISCONNECTED;

    core::EventBus::getInstance().publish(core::EventType::WIFI_DISCONNECTED);
}

bool WifiManager::saveNetwork(const std::string& ssid, const std::string& password) {
    saved_ssid_ = ssid;
    saved_password_ = password;
    return saveConfigToFile();
}

bool WifiManager::loadSavedNetwork(SavedNetwork& network) {
    if (!hasSavedNetwork()) return false;

    network.ssid = saved_ssid_;
    network.password = saved_password_;
    return true;
}

bool WifiManager::clearSavedNetwork() {
    saved_ssid_.clear();
    saved_password_.clear();

    // Borrar archivo de config
    // TODO: Implementar borrado de archivo

    return true;
}

void WifiManager::update() {
    // Actualizar RSSI si estamos conectados
    if (state_ == WifiState::CONNECTED) {
        wifi_ap_record_t ap_info;
        if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
            current_rssi_ = ap_info.rssi;
        }
    }

    // Timeout para escaneo
    if (state_ == WifiState::SCANNING) {
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (now - last_scan_time_ > 30000) { // 30s timeout
            ESP_LOGW(TAG, "Timeout de escaneo");
            state_ = WifiState::SCAN_COMPLETE;
            esp_wifi_scan_stop();

            core::EventBus::getInstance().publish(core::EventType::WIFI_SCAN_COMPLETE);
        }
    }
}

bool WifiManager::saveConfigToFile() {
    // TODO: Implementar guardado JSON en SD
    ESP_LOGI(TAG, "Guardando config WiFi en SD...");
    ESP_LOGI(TAG, "  SSID: %s", saved_ssid_.c_str());

    // Placeholder - implementar con SPIFFS/SD card
    return true;
}

bool WifiManager::loadConfigFromFile() {
    // TODO: Implementar carga JSON desde SD
    ESP_LOGI(TAG, "Cargando config WiFi desde SD...");

    // Placeholder - implementar con SPIFFS/SD card
    return true;
}

// Event Handler (estático)
void WifiManager::wifiEventHandler(void* arg, esp_event_base_t event_base,
                                   int32_t event_id, void* event_data) {
    auto* manager = static_cast<WifiManager*>(arg);

    if (event_base == WIFI_EVENT) {
        manager->handleWifiEvent(event_base, event_id, event_data);
    } else if (event_base == IP_EVENT) {
        manager->handleIPEvent(arg, event_base, event_id, event_data);
    }
}

void WifiManager::handleWifiEvent(esp_event_base_t event_base,
                                   int32_t event_id, void* event_data) {
    switch (event_id) {
        case WIFI_EVENT_SCAN_DONE: {
            wifi_event_sta_scan_done_t* event =
                static_cast<wifi_event_sta_scan_done_t*>(event_data);

            ESP_LOGI(TAG, "Escaneo completado. Encontradas: %d redes", event->num);

            scan_results_.clear();

            if (event->status == ESP_OK && event->num > 0) {
                wifi_ap_list_t* ap_list = new wifi_ap_list_t[event->num];
                uint16_t num = event->num;

                esp_wifi_scan_get_ap_records(&num, ap_list);

                for (uint16_t i = 0; i < num; i++) {
                    NetworkInfo info;
                    info.ssid = reinterpret_cast<char*>(ap_list[i].ssid);
                    memcpy(info.bssid, ap_list[i].bssid, 6);
                    info.rssi = ap_list[i].rssi;
                    info.channel = ap_list[i].primary;
                    info.auth_mode = ap_list[i].authmode;

                    scan_results_.push_back(info);
                }

                delete[] ap_list;
            }

            state_ = WifiState::SCAN_COMPLETE;
            last_scan_time_ = xTaskGetTickCount() * portTICK_PERIOD_MS;

            core::EventBus::getInstance().publish(core::EventType::WIFI_SCAN_COMPLETE);
            break;
        }

        case WIFI_EVENT_STA_START:
            ESP_LOGI(TAG, "WiFi STA iniciado");
            break;

        case WIFI_EVENT_STA_CONNECTED: {
            wifi_event_sta_connected_t* event =
                static_cast<wifi_event_sta_connected_t*>(event_data);

            current_ssid_ = reinterpret_cast<char*>(event->ssid);
            ESP_LOGI(TAG, "Conectado a %s", current_ssid_.c_str());
            break;
        }

        case WIFI_EVENT_STA_DISCONNECTED: {
            wifi_event_sta_disconnected_t* event =
                static_cast<wifi_event_sta_disconnected_t*>(event_data);

            ESP_LOGW(TAG, "Desconectado de %s (razón: %d)",
                     current_ssid_.c_str(), event->reason);

            state_ = WifiState::DISCONNECTED;
            current_ssid_.clear();

            core::EventBus::getInstance().publish(core::EventType::WIFI_DISCONNECTED);

            // Reintentar conexión si hay red guardada
            if (hasSavedNetwork() && event->reason != WIFI_REASON_ASSOC_LEAVE) {
                ESP_LOGI(TAG, "Reintentando conexión...");
                vTaskDelay(pdMS_TO_TICKS(2000));
                connectToSaved();
            }
            break;
        }

        default:
            break;
    }
}

void WifiManager::handleIPEvent(void* arg, esp_event_base_t event_base,
                                 int32_t event_id, void* event_data) {
    if (event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = static_cast<ip_event_got_ip_t*>(event_data);

        ESP_LOGI(TAG, "Obtenida IP: " IPSTR, IP2STR(&event->ip_info.ip));

        state_ = WifiState::CONNECTED;

        core::EventBus::getInstance().publish(core::EventType::WIFI_CONNECTED);
    }
}

} // namespace wifi
