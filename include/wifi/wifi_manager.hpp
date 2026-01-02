/*
 * Cardputer ADV - WiFi Manager
 * Gestión de conexión WiFi, escaneo y persistencia
 */

#ifndef WIFI_MANAGER_HPP
#define WIFI_MANAGER_HPP

#include <string>
#include <vector>
#include "esp_wifi.h"
#include "esp_event.h"
#include "core/event_bus.hpp"

namespace wifi {

// Información de una red escaneada
struct NetworkInfo {
    std::string ssid;
    uint8_t bssid[6];
    int8_t rssi;
    uint8_t channel;
    wifi_auth_mode_t auth_mode;

    bool is_open() const { return auth_mode == WIFI_AUTH_OPEN; }
};

// Configuración de red guardada
struct SavedNetwork {
    std::string ssid;
    std::string password;
};

// Estados de la conexión WiFi
enum class WifiState : uint8_t {
    IDLE,
    SCANNING,
    SCAN_COMPLETE,
    CONNECTING,
    CONNECTED,
    DISCONNECTED,
    CONNECTION_FAILED,
    ERROR
};

// Singleton WiFi Manager
class WifiManager {
public:
    static WifiManager& getInstance() {
        static WifiManager instance;
        return instance;
    }

    // No copiable
    WifiManager(const WifiManager&) = delete;
    WifiManager& operator=(const WifiManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Escaneo de redes
    bool startScan();
    bool isScanning() const { return state_ == WifiState::SCANNING; }
    const std::vector<NetworkInfo>& getScanResults() const { return scan_results_; }

    // Conexión
    bool connect(const std::string& ssid, const std::string& password);
    bool connectToSaved();
    void disconnect();
    bool isConnected() const { return state_ == WifiState::CONNECTED; }
    const char* getSSID() const { return current_ssid_.c_str(); }
    int8_t getRSSI() const { return current_rssi_; }
    WifiState getState() const { return state_; }

    // Persistencia
    bool saveNetwork(const std::string& ssid, const std::string& password);
    bool loadSavedNetwork(SavedNetwork& network);
    bool clearSavedNetwork();
    bool hasSavedNetwork() const { return !saved_ssid_.empty(); }

    // Update loop (llamar desde network_task)
    void update();

private:
    WifiManager() = default;
    ~WifiManager() = default;

    // Event handlers
    static void wifiEventHandler(void* arg, esp_event_base_t event_base,
                                 int32_t event_id, void* event_data);
    void handleWifiEvent(esp_event_base_t event_base, int32_t event_id, void* event_data);
    void handleIPEvent(void* arg, esp_event_base_t event_base,
                       int32_t event_id, void* event_data);

    // Archivos de configuración
    bool saveConfigToFile();
    bool loadConfigFromFile();

    // Estado
    WifiState state_ = WifiState::IDLE;
    std::string current_ssid_;
    int8_t current_rssi_ = 0;
    uint32_t last_scan_time_ = 0;

    // Redes escaneadas
    std::vector<NetworkInfo> scan_results_;
    size_t scan_count_ = 0;

    // Red guardada
    std::string saved_ssid_;
    std::string saved_password_;

    // Inicializado
    bool initialized_ = false;

    // Config WiFi
    wifi_config_t wifi_config_ = {};
};

} // namespace wifi

#endif // WIFI_MANAGER_HPP
