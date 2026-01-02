/*
 * Cardputer ADV - Security Manager Implementation
 * SOLO para uso en redes propias o con permiso explícito
 * CTF / Pentesting autorizado / Investigación / Educación
 */

#include "security/security_manager.hpp"
#include "wifi/wifi_manager.hpp"
#include "files/file_manager.hpp"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_system.h"
#include <cstring>
#include <cstdio>

static const char* TAG = "SecurityManager";
static const char* DISCLAIMER = "SOLO REDES PROPIAS O CON PERMISO. CTF/Investigacion/Educacion.";

namespace security {

bool SecurityManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "Security Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando Security Manager...");
    ESP_LOGW(TAG, "%s", DISCLAIMER);

    // Cargar wordlist por defecto
    getDefaultPasswords();

    initialized_ = true;
    ESP_LOGI(TAG, "Security Manager iniciado");

    return true;
}

void SecurityManager::deinit() {
    if (mode_ != SecurityMode::NONE) {
        stopBeaconSpam();
        stopBruteforce();
    }
    initialized_ = false;
}

void SecurityManager::setupWiFi() {
    // Guardar estado actual
    wifi_original_state_ = wifi::WifiManager::getInstance().isConnected();

    // Detener WiFi normal
    if (wifi_original_state_) {
        wifi::WifiManager::getInstance().disconnect();
    }
}

void SecurityManager::restoreWiFi() {
    // Restaurar WiFi normal
    if (wifi_original_state_) {
        wifi::WifiManager::getInstance().connectToSaved();
    }
}

// ========== BEACON SPAM ==========

bool SecurityManager::startBeaconSpam(const BeaconSpamConfig& config) {
    ESP_LOGW(TAG, "Iniciando Beacon Spam - %s", DISCLAIMER);

    setupWiFi();

    beacon_config_ = config;
    mode_ = SecurityMode::BEACON_SPAM;
    state_ = SecurityState::RUNNING;

    result_ = SecurityResult{true, "Beacon Spam iniciado", 0, 0, ""};

    // Generar SSIDs aleatorios si se habilitó
    if (config.use_random) {
        generateRandomSSIDs();
    }

    ESP_LOGI(TAG, "Beacon Spam iniciado - Fijas: %d, Random: %d, Replay: %d",
             fixed_ssids_.size(), random_ssids_.size(), replay_enabled_);

    return true;
}

bool SecurityManager::stopBeaconSpam() {
    if (mode_ != SecurityMode::BEACON_SPAM) {
        return false;
    }

    ESP_LOGI(TAG, "Deteniendo Beacon Spam - %d beacons enviados", beacon_count_);

    mode_ = SecurityMode::NONE;
    state_ = SecurityState::COMPLETED;

    restoreWiFi();

    return true;
}

void SecurityManager::addFixedSSID(const std::string& ssid) {
    fixed_ssids_.push_back(ssid);
    ESP_LOGD(TAG, "SSID fija agregada: %s", ssid.c_str());
}

void SecurityManager::addRandomSSID(const std::string& ssid) {
    random_ssids_.push_back(ssid);
    ESP_LOGD(TAG, "SSID random agregada: %s", ssid.c_str());
}

void SecurityManager::sendBeaconFrame(const std::string& ssid, uint8_t channel) {
    // TODO: Implementar envío real de beacon frame
    // usando esp_wifi_80211_tx() o similar

    beacon_count_++;
}

void SecurityManager::generateRandomSSIDs() {
    const char* prefixes[] = {
        "FreeWiFi", "Airport_Free", "Starbucks_WiFi", "Hotel_Guest",
        "TP-LINK_", "NETGEAR-", "Linksys", "DIRECT-"
    };

    const char* suffixes[] = {
        "5G", "2.4G", "Guest", "IoT", "Smart", "Home"
    };

    random_ssids_.clear();

    for (int i = 0; i < 20; i++) {
        char ssid[32];
        int p = rand() % (sizeof(prefixes) / sizeof(prefixes[0]));
        int s = rand() % (sizeof(suffixes) / sizeof(suffixes[0]));

        if (rand() % 2 == 0) {
            snprintf(ssid, sizeof(ssid), "%s%s", prefixes[p], suffixes[s]);
        } else {
            snprintf(ssid, sizeof(sssid), "%s%04d", prefixes[p], rand() % 10000);
        }

        random_ssids_.push_back(ssid);
    }

    ESP_LOGI(TAG, "%d SSIDs aleatorias generadas", random_ssids_.size());
}

void SecurityManager::replayScannedNetworks() {
    // Obtener redes escaneadas desde WiFi Manager
    const auto& scan_results = wifi::WifiManager::getInstance().getScanResults();

    for (const auto& network : scan_results) {
        BeaconSSID beacon;
        beacon.ssid = network.ssid;
        memcpy(beacon.bssid, network.bssid, 6);
        beacon.channel = network.channel;

        scanned_targets_.push_back(beacon);
    }

    ESP_LOGI(TAG, "Replay mode: %d redes para replay", scanned_targets_.size());
}

// ========== BRUTEFORCE ==========

bool SecurityManager::startBruteforce(const BruteforceConfig& config) {
    ESP_LOGW(TAG, "Iniciando Password Testing - %s", DISCLAIMER);

    if (config.target_bssid.empty() && config.target_ssid.empty()) {
        snprintf(last_error_, sizeof(last_error_), "No se especificó objetivo");
        state_ = SecurityState::ERROR;
        return false;
    }

    bruteforce_config_ = config;
    mode_ = SecurityMode::BRUTEFORCE;
    state_ = SecurityState::RUNNING;

    result_ = SecurityResult{false, "", 0, 0, ""};
    wordlist_index_ = 0;
    bruteforce_start_time_ = xTaskGetTickCount() * portTICK_PERIOD_MS;

    // Cargar wordlist
    if (!config.wordlist_path.empty()) {
        if (!loadWordlistFromFile(config.wordlist_path)) {
            // Si falla, usar la por defecto
            getDefaultPasswords();
        }
    }

    ESP_LOGI(TAG, "Password Testing iniciado - Target: %s, Wordlist: %d passwords",
             config.target_ssid.c_str(), wordlist_.size());

    return true;
}

bool SecurityManager::stopBruteforce() {
    if (mode_ != SecurityMode::BRUTEFORCE) {
        return false;
    }

    ESP_LOGI(TAG, "Deteniendo Password Testing - %d intentos realizados",
             result_.attempts_made);

    mode_ = SecurityMode::NONE;
    state_ = SecurityState::COMPLETED;

    return true;
}

bool SecurityManager::tryPassword(const std::string& password) {
    // TODO: Implementar intento real de conexión
    // usando esp_wifi_connect() con la password

    ESP_LOGD(TAG, "Probando password: %s", password.c_str());

    // Simulación
    vTaskDelay(pdMS_TO_TICKS(bruteforce_config_.delay_between_attempts_ms));

    // Por ahora, siempre retorna false (no encontrado)
    return false;
}

bool SecurityManager::loadWordlistFromFile(const std::string& path) {
    auto* fm = files::FileManager::getInstance();
    if (!fm->isMounted()) {
        ESP_LOGE(TAG, "SD no montada");
        return false;
    }

    std::string content = fm->readFile(path);
    if (content.empty()) {
        return false;
    }

    // Parsear wordlist (una password por línea)
    wordlist_.clear();
    std::string line;
    std::stringstream ss(content);

    while (std::getline(ss, line)) {
        if (!line.empty()) {
            wordlist_.push_back(line);
        }
    }

    ESP_LOGI(TAG, "Wordlist cargada: %d passwords", wordlist_.size());
    return true;
}

void SecurityManager::processBruteforceQueue() {
    if (state_ != SecurityState::RUNNING || mode_ != SecurityMode::BRUTEFORCE) {
        return;
    }

    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
    if (now - last_action_time_ < bruteforce_config_.delay_between_attempts_ms) {
        return;
    }

    if (wordlist_index_ >= wordlist_.size()) {
        // Wordlist agotada
        ESP_LOGI(TAG, "Wordlist agotada - %d intentos", result_.attempts_made);
        stopBruteforce();
        return;
    }

    // Chequear límite de intentos
    if (bruteforce_config_.max_attempts > 0 &&
        result_.attempts_made >= bruteforce_config_.max_attempts) {
        ESP_LOGI(TAG, "Límite de intentos alcanzado");
        stopBruteforce();
        return;
    }

    // Probar siguiente password
    const std::string& password = wordlist_[wordlist_index_];

    if (tryPassword(password)) {
        // Password encontrada
        ESP_LOGI(TAG, "¡Password encontrada!: %s", password.c_str());
        result_.success = true;
        result_.found_password = password;
        result_.message = "Password encontrada: " + password;

        if (bruteforce_config_.stop_on_success) {
            stopBruteforce();
        }
    }

    wordlist_index_++;
    result_.attempts_made++;
    last_action_time_ = now;

    ESP_LOGD(TAG, "Progreso: %d/%d", wordlist_index_, wordlist_.size());
}

std::vector<std::string> SecurityManager::getDefaultPasswords() {
    // Passwords comunes por defecto en routers
    const char* defaults[] = {
        "admin", "password", "12345678", "1234567890",
        "admin123", "password123", "root", "toor",
        "123456789", "12345678910", "11111111", "88888888",
        "",  // Password vacía
        "admin1234", "pass1234", "password1",
        // Router-specific
        "adminadmin", "AdminAdmin",
        // Spanish routers comunes
        "JAZZTEL_XXXX", "WIFI_XXXX", "Movistar_XXXX",
    };

    wordlist_.clear();
    for (size_t i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
        wordlist_.push_back(defaults[i]);
    }

    ESP_LOGI(TAG, "Wordlist por defecto cargada: %d passwords", wordlist_.size());
    return wordlist_;
}

bool SecurityManager::startTargetScan() {
    ESP_LOGI(TAG, "Escaneando objetivos...");

    state_ = SecurityState::SCANNING_TARGETS;
    scanned_targets_.clear();

    // Iniciar scan WiFi
    wifi::WifiManager::getInstance().startScan();

    return true;
}

// ========== UPDATE LOOP ==========

void SecurityManager::update() {
    if (state_ != SecurityState::RUNNING) {
        return;
    }

    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;

    switch (mode_) {
        case SecurityMode::BEACON_SPAM:
            // Enviar beacons periódicamente
            if (now - last_action_time_ >= beacon_config_.interval_ms) {
                // SSIDs fijas
                if (beacon_config_.use_fixed_list) {
                    for (const auto& ssid : fixed_ssids_) {
                        sendBeaconFrame(ssid, rand() % 13 + 1);
                    }
                }

                // SSIDs aleatorias
                if (beacon_config_.use_random) {
                    for (const auto& ssid : random_ssids_) {
                        sendBeaconFrame(ssid, rand() % 13 + 1);
                    }
                }

                // Replay de redes escaneadas
                if (beacon_config_.use_replay && replay_enabled_) {
                    for (const auto& beacon : scanned_targets_) {
                        sendBeaconFrame(beacon.ssid, beacon.channel);
                    }
                }

                last_action_time_ = now;
            }

            // Chequear duración
            if (beacon_config_.duration_sec > 0) {
                uint32_t elapsed = (now - bruteforce_start_time_) / 1000;
                if (elapsed >= beacon_config_.duration_sec) {
                    stopBeaconSpam();
                }
            }
            break;

        case SecurityMode::BRUTEFORCE:
            processBruteforceQueue();
            break;

        default:
            break;
    }
}

} // namespace security
