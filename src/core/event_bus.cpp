/*
 * Cardputer ADV - Event Bus Implementation
 */

#include "core/event_bus.hpp"
#include "esp_log.h"
#include <cstring>

static const char* TAG = "EventBus";

bool core::EventBus::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "Event Bus ya inicializado");
        return true;
    }

    // Crear queue para eventos
    event_queue_ = xQueueCreate(cardputer::system::EVENT_QUEUE_SIZE, sizeof(EventData*));
    if (event_queue_ == nullptr) {
        ESP_LOGE(TAG, "Error al crear event queue");
        return false;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "Event Bus inicializado (queue size: %d)",
             cardputer::system::EVENT_QUEUE_SIZE);
    return true;
}

void core::EventBus::deinit() {
    if (event_queue_) {
        vQueueDelete(event_queue_);
        event_queue_ = nullptr;
    }
    subscribers_.clear();
    initialized_ = false;
}

void core::EventBus::publish(EventType type, void* data, size_t data_size) {
    if (!initialized_) {
        ESP_LOGW(TAG, "Event Bus no inicializado");
        return;
    }

    // Crear EventData en el heap
    EventData* event = new EventData();
    event->type = type;

    if (data && data_size > 0) {
        event->data = malloc(data_size);
        if (event->data) {
            memcpy(event->data, data, data_size);
            event->data_size = data_size;
        }
    }

    // Enviar a la queue (con timeout)
    if (xQueueSend(event_queue_, &event, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Event queue llena, descartando evento tipo %d", static_cast<int>(type));
        delete event;
    }
}

void core::EventBus::publishFromISR(EventType type, void* data, size_t data_size) {
    if (!initialized_) return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    EventData* event = new EventData();
    event->type = type;

    if (data && data_size > 0) {
        event->data = malloc(data_size);
        if (event->data) {
            memcpy(event->data, data, data_size);
            event->data_size = data_size;
        }
    }

    if (xQueueSendFromISR(event_queue_, &event, &xHigherPriorityTaskWoken) != pdTRUE) {
        delete event;
    }

    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

size_t core::EventBus::subscribe(EventType type, EventCallback callback) {
    if (!callback) {
        ESP_LOGW(TAG, "Callback nulo para evento tipo %d", static_cast<int>(type));
        return 0;
    }

    Subscriber sub;
    sub.id = next_subscriber_id_++;
    sub.callback = callback;

    subscribers_[type].push_back(sub);

    ESP_LOGD(TAG, "Suscrito id=%zu a evento tipo %d", sub.id, static_cast<int>(type));
    return sub.id;
}

void core::EventBus::unsubscribe(EventType type, size_t subscriber_id) {
    auto it = subscribers_.find(type);
    if (it == subscribers_.end()) return;

    auto& subs = it->second;
    subs.erase(
        std::remove_if(subs.begin(), subs.end(),
            [subscriber_id](const Subscriber& s) { return s.id == subscriber_id; }),
        subs.end()
    );
}

void core::EventBus::processEvents() {
    if (!initialized_) return;

    EventData* event;
    while (xQueueReceive(event_queue_, &event, 0) == pdTRUE) {
        // Notificar a todos los suscriptores de este tipo
        auto it = subscribers_.find(event->type);
        if (it != subscribers_.end()) {
            for (const auto& sub : it->second) {
                if (sub.callback) {
                    sub.callback(*event);
                }
            }
        }

        // Liberar memoria del evento
        if (event->data) {
            free(event->data);
        }
        delete event;
    }
}
