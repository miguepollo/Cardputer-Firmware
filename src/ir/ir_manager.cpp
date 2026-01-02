/*
 * Cardputer ADV - IR Manager Implementation
 */

#include "ir/ir_manager.hpp"
#include "files/file_manager.hpp"
#include "esp_log.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_rx.h"
#include "driver/gptimer.h"
#include <cstring>
#include <cstdio>

static const char* TAG = "IRManager";

// RMT config para IR
#define IR_RMT_TX_CHANNEL RMT_CHANNEL_0
#define IR_RMT_RX_CHANNEL RMT_CHANNEL_1
#define IR_RMT_RESOLUTION_HZ 1000000 // 1MHz = 1us resolution

namespace ir {

bool IRManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "IR Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando IR Manager...");

    setupHardware();
    loadDatabase();

    initialized_ = true;
    ESP_LOGI(TAG, "IR Manager iniciado - %d códigos cargados", codes_.size());

    return true;
}

void IRManager::deinit() {
    // TODO: Detener RMT channels
    initialized_ = false;
}

void IRManager::setupHardware() {
    ESP_LOGI(TAG, "Configurando hardware IR...");
    ESP_LOGI(TAG, "  TX pin: %d, RX pin: %d", IR_TX_PIN, IR_RX_PIN);
    ESP_LOGI(TAG, "  Frecuencia portadora: %d Hz", IR_CARRIER_FREQ);

    // TODO: Configurar RMT para TX y RX
    // rmt_config_t tx_config = {...};
    // rmt_config(&tx_config);
    // rmt_driver_install(...);

    // Placeholder - hardware setup pendiente de implementación real
}

bool IRManager::startCapture() {
    if (!initialized_) {
        ESP_LOGE(TAG, "IR Manager no inicializado");
        return false;
    }

    ESP_LOGI(TAG, "Iniciando captura IR...");

    state_ = IRState::CAPTURING;
    captured_signal_.timings.clear();
    capture_start_time_ = xTaskGetTickCount() * portTICK_PERIOD_MS;

    // Publicar evento
    core::EventBus::getInstance().publish(core::EventType::IR_CODE_CAPTURED);

    return true;
}

bool IRManager::stopCapture() {
    if (state_ != IRState::CAPTURING && state_ != IRState::LEARNING_MODE) {
        return false;
    }

    ESP_LOGI(TAG, "Deteniendo captura - %d timings capturados",
             captured_signal_.timings.size());

    if (captured_signal_.is_valid()) {
        processCapturedData();
    } else {
        ESP_LOGW(TAG, "Señal capturada inválida");
        snprintf(last_error_, sizeof(last_error_), "Señal inválida");
    }

    state_ = IRState::IDLE;
    return true;
}

const ir::IRProtocol IRManager::detectProtocol(const RawIRSignal& signal) {
    // Análisis simple de timings para detectar protocolo
    // NEC: 9ms lead, 4.5ms space, 562.5us pulse
    // Sony: 2.4ms lead, 600us pulse
    // RC5: Manchester encoding, 888us per bit

    if (signal.timings.size() < 4) return IRProtocol::UNKNOWN;

    uint32_t lead = signal.timings[0];
    uint32_t space = signal.timings[1];

    ESP_LOGD(TAG, "Detect protocol - lead: %uus, space: %uus", lead, space);

    // NEC (lead ~9ms, space ~4.5ms)
    if (lead >= 8000 && lead <= 10000 && space >= 4000 && space <= 5000) {
        return IRProtocol::NEC;
    }

    // Sony (lead ~2.4ms, space ~600us)
    if (lead >= 2000 && lead <= 2800 && space >= 400 && space <= 800) {
        return IRProtocol::SONY;
    }

    // Samsung (similar a NEC)
    if (lead >= 4000 && lead <= 5000 && space >= 4000 && space <= 5000) {
        return IRProtocol::SAMSUNG;
    }

    // Si no coincide, usar RAW
    return IRProtocol::RAW;
}

std::string IRManager::getProtocolName(IRProtocol protocol) {
    switch (protocol) {
        case IRProtocol::NEC: return "NEC";
        case IRProtocol::NEC_EXT: return "NEC_EXT";
        case IRProtocol::RC5: return "RC5";
        case IRProtocol::RC6: return "RC6";
        case IRProtocol::SONY: return "Sony";
        case IRProtocol::SAMSUNG: return "Samsung";
        case IRProtocol::PANASONIC: return "Panasonic";
        case IRProtocol::JVC: return "JVC";
        case IRProtocol::RAW: return "RAW";
        default: return "Unknown";
    }
}

bool IRManager::transmit(const RawIRSignal& signal) {
    if (!signal.is_valid()) {
        ESP_LOGE(TAG, "Señal inválida para transmitir");
        return false;
    }

    ESP_LOGI(TAG, "Transmitiendo señal - %d timings", signal.timings.size());

    state_ = IRState::TRANSMITTING;

    // TODO: Implementar transmisión RMT real
    // rmt_write_items(IR_RMT_TX_CHANNEL, (rmt_item32_t*)signal.timings.data(),
    //                 signal.timings.size() / 2, true);

    // Simulación de delay
    vTaskDelay(pdMS_TO_TICKS(100));

    state_ = IRState::IDLE;

    core::EventBus::getInstance().publish(core::EventType::IR_CODE_TRANSMITTED);

    ESP_LOGI(TAG, "Transmisión completada");
    return true;
}

bool IRManager::transmit(const IRCode& code) {
    ESP_LOGI(TAG, "Transmitiendo código: %s", code.name.c_str());
    return transmit(code.raw_signal);
}

bool IRManager::transmitById(const std::string& id) {
    const IRCode* code = findCode(id);
    if (!code) {
        ESP_LOGE(TAG, "Código no encontrado: %s", id.c_str());
        return false;
    }
    return transmit(*code);
}

bool IRManager::startPocoMode(const POCOConfig& config) {
    ESP_LOGI(TAG, "Iniciando modo POCO - Brand: %s, Device: %s",
             config.brand.c_str(), config.device_type.c_str());

    poco_config_ = config;
    mode_ = IRMode::POCO;

    // Buscar códigos candidatos
    poco_candidates_ = getCodesByBrand(config.brand);

    // Filtrar por device type si se especificó
    if (!config.device_type.empty()) {
        std::vector<IRCode> filtered;
        for (const auto& code : poco_candidates_) {
            if (code.device_type == config.device_type) {
                filtered.push_back(code);
            }
        }
        poco_candidates_ = filtered;
    }

    poco_current_index_ = 0;

    if (poco_candidates_.empty()) {
        ESP_LOGW(TAG, "No se encontraron códigos para la marca");
        snprintf(last_error_, sizeof(last_error_), "No hay códigos");
        return false;
    }

    ESP_LOGI(TAG, "Modo POCO iniciado - %d códigos para probar",
             poco_candidates_.size());

    // Probar primer código
    return pocoTryNext();
}

bool IRManager::pocoTryNext() {
    if (poco_current_index_ >= poco_candidates_.size()) {
        ESP_LOGI(TAG, "No hay más códigos para probar");
        return false;
    }

    const IRCode& code = poco_candidates_[poco_current_index_];

    ESP_LOGI(TAG, "POCO: Probando código %d/%d: %s",
             poco_current_index_ + 1, poco_candidates_.size(), code.name.c_str());

    transmit(code);

    poco_current_index_++;

    if (poco_config_.auto_confirm) {
        // En auto-confirm mode, esperar feedback del usuario
    }

    return true;
}

bool IRManager::pocoConfirm() {
    ESP_LOGI(TAG, "POCO: Código confirmado!");

    // Guardar el código que funcionó
    if (poco_current_index_ > 0) {
        const IRCode& confirmed = poco_candidates_[poco_current_index_ - 1];
        ESP_LOGI(TAG, "Código que funcionó: %s", confirmed.name.c_str());

        // TODO: Guardar como "favorito" o asociarlo al dispositivo
    }

    stopPocoMode();
    return true;
}

bool IRManager::pocoReject() {
    ESP_LOGI(TAG, "POCO: Código rechazado, probando siguiente...");
    return pocoTryNext();
}

void IRManager::stopPocoMode() {
    ESP_LOGI(TAG, "Deteniendo modo POCO");
    mode_ = IRMode::DATABASE;
    poco_candidates_.clear();
    poco_current_index_ = 0;
}

bool IRManager::startLearningMode(const std::string& name, const std::string& brand) {
    ESP_LOGI(TAG, "Iniciando modo Learning - Name: %s, Brand: %s",
             name.c_str(), brand.c_str());

    mode_ = IRMode::LEARNING;
    state_ = IRState::LEARNING_MODE;

    return startCapture();
}

bool IRManager::saveCapturedCode(const std::string& name, const std::string& brand,
                                 const std::string& device_type) {
    if (!captured_signal_.is_valid()) {
        ESP_LOGE(TAG, "No hay señal capturada válida");
        return false;
    }

    IRCode code;
    code.id = brand + "_" + name + "_" + std::to_string(xTaskGetTickCount());
    code.name = name;
    code.brand = brand;
    code.device_type = device_type;
    code.protocol = detectProtocol(captured_signal_);
    code.raw_signal = captured_signal_;

    codes_.push_back(code);
    saveDatabase();

    ESP_LOGI(TAG, "Código guardado: %s (%s)", code.name.c_str(),
             getProtocolName(code.protocol).c_str());

    return true;
}

bool IRManager::loadDatabase() {
    auto* fm = files::FileManager::getInstance();
    if (!fm->isMounted()) {
        ESP_LOGW(TAG, "SD no montada, usando BD vacía");
        return false;
    }

    // Cargar desde archivo JSON
    std::string content = fm->readFile(db_path_);

    if (content.empty()) {
        ESP_LOGW(TAG, "BD vacía o no existe");
        return false;
    }

    // TODO: Parsear JSON
    ESP_LOGI(TAG, "Cargando BD desde %s", db_path_.c_str());

    return true;
}

bool IRManager::saveDatabase() {
    auto* fm = files::FileManager::getInstance();
    if (!fm->isMounted()) {
        return false;
    }

    // TODO: Guardar como JSON
    ESP_LOGI(TAG, "Guardando BD (%d códigos)", codes_.size());

    return true;
}

std::vector<IRCode> IRManager::getCodesByBrand(const std::string& brand) {
    std::vector<IRCode> result;

    for (const auto& code : codes_) {
        if (code.brand == brand) {
            result.push_back(code);
        }
    }

    return result;
}

std::vector<IRCode> IRManager::getCodesByDevice(const std::string& device_type) {
    std::vector<IRCode> result;

    for (const auto& code : codes_) {
        if (code.device_type == device_type) {
            result.push_back(code);
        }
    }

    return result;
}

bool IRManager::addCode(const IRCode& code) {
    if (!code.is_valid()) return false;

    codes_.push_back(code);
    return saveDatabase();
}

bool IRManager::removeCode(const std::string& id) {
    auto it = std::remove_if(codes_.begin(), codes_.end(),
        [&id](const IRCode& c) { return c.id == id; });

    if (it != codes_.end()) {
        codes_.erase(it, codes_.end());
        return saveDatabase();
    }

    return false;
}

const ir::IRCode* IRManager::findCode(const std::string& id) {
    for (const auto& code : codes_) {
        if (code.id == id) {
            return &code;
        }
    }
    return nullptr;
}

void IRManager::update() {
    // Check timeout de captura
    if (state_ == IRState::CAPTURING || state_ == IRState::LEARNING_MODE) {
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (now - capture_start_time_ > CAPTURE_TIMEOUT_MS) {
            ESP_LOGW(TAG, "Timeout de captura");
            stopCapture();
        }
    }
}

void IRManager::processCapturedData() {
    IRProtocol protocol = detectProtocol(captured_signal_);

    ESP_LOGI(TAG, "Señal capturada - Protocolo: %s, Timings: %d",
             getProtocolName(protocol).c_str(),
             captured_signal_.timings.size());

    // Publicar evento con datos
    core::EventData event(core::EventType::IR_CODE_CAPTURED);
    // TODO: Incluir datos de la señal
}

} // namespace ir
