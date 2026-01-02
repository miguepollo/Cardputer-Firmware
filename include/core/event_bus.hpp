/*
 * Cardputer ADV - Event Bus
 * Sistema pub/sub para comunicación entre tareas
 */

#ifndef EVENT_BUS_HPP
#define EVENT_BUS_HPP

#include <functional>
#include <vector>
#include <map>
#include <mutex>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace core {

// Tipos de eventos
enum class EventType : uint32_t {
    // System
    SYSTEM_BOOT = 0,
    SYSTEM_SHUTDOWN,
    SYSTEM_ERROR,

    // WiFi
    WIFI_SCAN_STARTED,
    WIFI_SCAN_COMPLETE,
    WIFI_CONNECTING,
    WIFI_CONNECTED,
    WIFI_DISCONNECTED,
    WIFI_CONNECTION_FAILED,

    // Network/API
    API_REQUEST_START,
    API_REQUEST_SUCCESS,
    API_REQUEST_FAILED,

    // Weather
    WEATHER_UPDATED,
    WEATHER_ERROR,

    // YouTube
    YOUTUBE_UPDATED,
    YOUTUBE_ERROR,

    // Dashboard
    DASHBOARD_CHANGED,
    WIDGET_ACTION,

    // Power
    BATTERY_LEVEL_CHANGED,
    BATTERY_LOW,
    ENTERING_SLEEP,
    WAKE_FROM_SLEEP,

    // IR
    IR_CODE_CAPTURED,
    IR_CODE_TRANSMITTED,
    IR_LEARNING_MODE,

    // Input
    KEY_PRESS,
    KEY_RELEASE,
    ENCODER_ROTATE,
};

// Datos del evento (variant-like)
struct EventData {
    EventType type;
    void* data;
    size_t data_size;

    EventData() : type(EventType::SYSTEM_BOOT), data(nullptr), data_size(0) {}

    template<typename T>
    EventData(EventType t, const T& d) : type(t), data(new T(d)), data_size(sizeof(T)) {}

    ~EventData() {
        if (data) {
            delete[] static_cast<uint8_t*>(data);
        }
    }

    // No copiable
    EventData(const EventData&) = delete;
    EventData& operator=(const EventData&) = delete;

    // Movable
    EventData(EventData&& other) noexcept
        : type(other.type), data(other.data), data_size(other.data_size) {
        other.data = nullptr;
    }

    EventData& operator=(EventData&& other) noexcept {
        if (this != &other) {
            if (data) delete[] static_cast<uint8_t*>(data);
            type = other.type;
            data = other.data;
            data_size = other.data_size;
            other.data = nullptr;
        }
        return *this;
    }

    template<typename T>
    const T* getDataAs() const {
        if (data && data_size >= sizeof(T)) {
            return static_cast<const T*>(data);
        }
        return nullptr;
    }
};

// Callback para suscriptores
using EventCallback = std::function<void(const EventData&)>;

// Estructura de suscriptor
struct Subscriber {
    size_t id;
    EventCallback callback;
};

// Singleton Event Bus
class EventBus {
public:
    static EventBus& getInstance() {
        static EventBus instance;
        return instance;
    }

    // No copiable/movable
    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;
    EventBus(EventBus&&) = delete;
    EventBus& operator=(EventBus&&) = delete;

    bool init();
    void deinit();

    // Publicar evento (desde ISR o task)
    void publish(EventType type, void* data = nullptr, size_t data_size = 0);
    void publishFromISR(EventType type, void* data = nullptr, size_t data_size = 0);

    // Suscribirse a un tipo de evento
    size_t subscribe(EventType type, EventCallback callback);
    void unsubscribe(EventType type, size_t subscriber_id);

    // Procesar eventos (llamar desde la tarea de UI)
    void processEvents();

private:
    EventBus() = default;
    ~EventBus() = default;

    QueueHandle_t event_queue_;
    bool initialized_ = false;

    // Mapa de suscriptores (protected by mutex en el futuro)
    std::map<EventType, std::vector<Subscriber>> subscribers_;
    size_t next_subscriber_id_ = 1;
};

// Helper functions para eventos comunes
namespace events {

struct WiFiEventData {
    char ssid[33];
    int8_t rssi;
    uint8_t channel;
    bool secured;
};

struct ApiEventData {
    char url[256];
    int http_code;
};

struct BatteryEventData {
    float percentage;
    float voltage;
};

struct KeyEventData {
    int key;
    bool pressed;
};

struct DashboardEventData {
    uint8_t dashboard_index;
    uint8_t widget_index;
};

} // namespace events

} // namespace core

#endif // EVENT_BUS_HPP
