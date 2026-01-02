/*
 * Cardputer ADV - Security Manager
 * Beacon Spamming y WiFi Password Testing (SOLO para redes propias o CTF)
 */

#ifndef SECURITY_MANAGER_HPP
#define SECURITY_MANAGER_HPP

#include <string>
#include <vector>
#include "core/event_bus.hpp"

namespace security {

// ADVERTENCIA: Este módulo es SOLO para uso en redes propias o con permiso explícito
// Uso legítimo: Testing de seguridad, CTF, investigación, educación

// Tipos de ataque/modo
enum class SecurityMode : uint8_t {
    NONE,
    BEACON_SPAM,
    DEAUTH_FLOOD,    // Solo en modo research
    PROBE_REQ,       // Probe request flood
    BRUTEFORCE       // Password testing
};

// Configuración de Beacon Spam
struct BeaconSpamConfig {
    bool use_random = true;
    bool use_fixed_list = true;
    bool use_replay = true;
    uint32_t interval_ms = 100;  // Entre beacons
    uint32_t duration_sec = 0;   // 0 = infinito
};

// Configuración de Bruteforce
struct BruteforceConfig {
    std::string target_bssid;
    std::string target_ssid;
    std::string wordlist_path;
    uint32_t delay_between_attempts_ms = 500;
    uint32_t max_attempts = 0;  // 0 = sin límite
    bool stop_on_success = true;
};

// Estados del Security Manager
enum class SecurityState : uint8_t {
    IDLE,
    SCANNING_TARGETS,
    RUNNING,
    PAUSED,
    COMPLETED,
    ERROR
};

// Resultado de operación
struct SecurityResult {
    bool success;
    std::string message;
    uint32_t packets_sent;
    uint32_t attempts_made;
    std::string found_password;  // Para bruteforce
};

// SSID para beacon spam
struct BeaconSSID {
    std::string ssid;
    uint8_t bssid[6];
    uint8_t channel;
};

// Singleton Security Manager
class SecurityManager {
public:
    static SecurityManager& getInstance() {
        static SecurityManager instance;
        return instance;
    }

    // No copiable
    SecurityManager(const SecurityManager&) = delete;
    SecurityManager& operator=(const SecurityManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Beacon Spam
    bool startBeaconSpam(const BeaconSpamConfig& config);
    bool stopBeaconSpam();
    bool isBeaconSpamRunning() const { return mode_ == SecurityMode::BEACON_SPAM; }

    void addFixedSSID(const std::string& ssid);
    void addRandomSSID(const std::string& ssid);
    void enableReplayMode(bool enable) { replay_enabled_ = enable; }

    // Bruteforce (Password Testing)
    bool startBruteforce(const BruteforceConfig& config);
    bool stopBruteforce();
    bool isBruteforceRunning() const { return mode_ == SecurityMode::BRUTEFORCE; }
    const BruteforceConfig& getBruteforceConfig() const { return bruteforce_config_; }

    // Wordlists
    bool loadWordlist(const std::string& path);
    std::vector<std::string> getDefaultPasswords();
    const std::vector<std::string>& getWordlist() const { return wordlist_; }

    // Escaneo de objetivos
    bool startTargetScan();
    std::vector<BeaconSSID> getScannedTargets() const { return scanned_targets_; }

    // Estado y resultados
    SecurityState getState() const { return state_; }
    SecurityMode getMode() const { return mode_; }
    const SecurityResult& getResult() const { return result_; }
    const char* getLastError() const { return last_error_; }

    // Disclaimer
    static const char* getDisclaimer() {
        return "USO SOLO EN REDES PROPIAS O CON PERMISO. CTF/Investigacion/Educacion.";
    }

    // Update loop
    void update();

private:
    SecurityManager() = default;
    ~SecurityManager() = default;

    void setupWiFi();
    void restoreWiFi();

    // Beacon spam implementation
    void sendBeaconFrame(const std::string& ssid, uint8_t channel);
    void generateRandomSSIDs();
    void replayScannedNetworks();

    // Bruteforce implementation
    bool tryPassword(const std::string& password);
    bool loadWordlistFromFile(const std::string& path);
    void processBruteforceQueue();

    // Estado
    SecurityState state_ = SecurityState::IDLE;
    SecurityMode mode_ = SecurityMode::NONE;
    char last_error_[128] = {0};
    bool initialized_ = false;
    bool wifi_original_state_ = false;

    // Resultados
    SecurityResult result_;

    // Beacon Spam
    BeaconSpamConfig beacon_config_;
    std::vector<std::string> fixed_ssids_;
    std::vector<std::string> random_ssids_;
    bool replay_enabled_ = true;
    uint32_t beacon_count_ = 0;

    // Targets escaneados
    std::vector<BeaconSSID> scanned_targets_;

    // Bruteforce
    BruteforceConfig bruteforce_config_;
    std::vector<std::string> wordlist_;
    size_t wordlist_index_ = 0;
    uint32_t bruteforce_start_time_ = 0;

    // Timers
    uint32_t last_action_time_ = 0;
};

} // namespace security

#endif // SECURITY_MANAGER_HPP
