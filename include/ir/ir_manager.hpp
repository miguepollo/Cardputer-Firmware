/*
 * Cardputer ADV - IR Manager
 * Captura, emisión y base de datos de códigos IR
 */

#ifndef IR_MANAGER_HPP
#define IR_MANAGER_HPP

#include <string>
#include <vector>
#include <map>
#include "core/event_bus.hpp"

namespace ir {

// Tipos de protocolos IR soportados
enum class IRProtocol : uint8_t {
    UNKNOWN,
    NEC,
    NEC_EXT,
    RC5,
    RC6,
    SONY,
    SAMSUNG,
    PANASONIC,
    JVC,
    RAW
};

// Datos de una señal IR cruda
struct RawIRSignal {
    std::vector<uint32_t> timings;  // Microsegundos
    uint32_t frequency;             // Hz (usualmente 38000)
    uint16_t bits;                  // Número de bits (si aplica)

    size_t size() const { return timings.size() * sizeof(uint32_t); }
    bool is_valid() const { return !timings.empty() && timings.size() % 2 == 0; }
};

// Código IR guardado en la BD
struct IRCode {
    std::string id;
    std::string name;
    std::string brand;
    std::string device_type;
    IRProtocol protocol;
    RawIRSignal raw_signal;

    bool is_valid() const { return !id.empty() && raw_signal.is_valid(); }
};

// Estados del IR Manager
enum class IRState : uint8_t {
    IDLE,
    CAPTURING,
    LEARNING_MODE,
    TRANSMITTING,
    PLAYING
};

// Modos de operación
enum class IRMode : uint8_t {
    POCO,      // Probar códigos secuencialmente
    LEARNING,  // Capturar desde mando
    TRANSMIT,  // Emitir código específico
    DATABASE   // Gestión de BD
};

// Configuración de modo POCO
struct POCOConfig {
    std::string brand;
    std::string device_type;  // TV, AC, etc.
    bool auto_confirm = false;
    uint16_t delay_between_codes_ms = 1000;
};

// Singleton IR Manager
class IRManager {
public:
    static IRManager& getInstance() {
        static IRManager instance;
        return instance;
    }

    // No copiable
    IRManager(const IRManager&) = delete;
    IRManager& operator=(const IRManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Captura de señales
    bool startCapture();
    bool stopCapture();
    const RawIRSignal* getCapturedSignal() const { return &captured_signal_; }
    bool isCapturing() const { return state_ == IRState::CAPTURING || state_ == IRState::LEARNING_MODE; }

    // Análisis de señal capturada
    IRProtocol detectProtocol(const RawIRSignal& signal);
    std::string getProtocolName(IRProtocol protocol);

    // Emisión de señales
    bool transmit(const RawIRSignal& signal);
    bool transmit(const IRCode& code);
    bool transmitById(const std::string& id);

    // Modo POCO
    bool startPocoMode(const POCOConfig& config);
    bool pocoTryNext();
    bool pocoConfirm();
    bool pocoReject();
    void stopPocoMode();
    size_t getPocoProgress() const { return poco_current_index_; }
    size_t getPocoTotal() const { return poco_candidates_.size(); }

    // Modo Learning
    bool startLearningMode(const std::string& name, const std::string& brand);
    bool saveCapturedCode(const std::string& name, const std::string& brand, const std::string& device_type);

    // Base de datos
    bool loadDatabase();
    bool saveDatabase();
    const std::vector<IRCode>& getCodes() const { return codes_; }
    std::vector<IRCode> getCodesByBrand(const std::string& brand);
    std::vector<IRCode> getCodesByDevice(const std::string& device_type);
    bool addCode(const IRCode& code);
    bool removeCode(const std::string& id);
    const IRCode* findCode(const std::string& id);

    // Estado
    IRState getState() const { return state_; }
    IRMode getMode() const { return mode_; }
    const char* getLastError() const { return last_error_; }

    // Update loop
    void update();

private:
    IRManager() = default;
    ~IRManager() = default;

    void setupHardware();
    void processCapturedData();
    bool loadDatabaseFromFile(const std::string& path);
    bool saveDatabaseToFile(const std::string& path);

    // Estado
    IRState state_ = IRState::IDLE;
    IRMode mode_ = IRMode::DATABASE;
    char last_error_[128] = {0};
    bool initialized_ = false;

    // Hardware
    constexpr static int IR_TX_PIN = cardputer::pins::IR_TX;
    constexpr static int IR_RX_PIN = cardputer::pins::IR_RX;
    constexpr static uint32_t IR_CARRIER_FREQ = 38000;

    // Captura
    RawIRSignal captured_signal_;
    uint32_t capture_start_time_ = 0;
    constexpr static uint32_t CAPTURE_TIMEOUT_MS = 5000;

    // POCO mode
    POCOConfig poco_config_;
    std::vector<IRCode> poco_candidates_;
    size_t poco_current_index_ = 0;

    // Base de datos
    std::vector<IRCode> codes_;
    std::string db_path_ = "/sd/cardputer/ir/database.json";
};

} // namespace ir

#endif // IR_MANAGER_HPP
