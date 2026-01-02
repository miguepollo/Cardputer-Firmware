/*
 * Cardputer ADV - Transitions Manager Implementation
 */

#include "ui/transitions.hpp"
#include "esp_log.h"
#include <cstring>

static const char* TAG = "TransitionManager";

namespace ui {

bool TransitionManager::start(const TransitionConfig& config,
                              std::function<void()> on_complete) {
    if (state_ == TransitionState::RUNNING) {
        ESP_LOGW(TAG, "Transición ya en curso");
        return false;
    }

    config_ = config;
    on_complete_ = on_complete;
    progress_ = 0.0f;
    start_time_ = millis();
    state_ = TransitionState::RUNNING;

    ESP_LOGD(TAG, "Transición iniciada: tipo %d, duración %dms",
             static_cast<int>(config_.type), config_.duration_ms);

    return true;
}

void TransitionManager::update() {
    if (state_ != TransitionState::RUNNING) return;

    uint32_t now = millis();
    uint32_t elapsed = now - start_time_;

    if (elapsed >= config_.duration_ms) {
        // Completar transición
        progress_ = 1.0f;

        switch (config_.type) {
            case TransitionType::SLIDE_LEFT:
            case TransitionType::SLIDE_RIGHT:
            case TransitionType::SLIDE_UP:
            case TransitionType::SLIDE_DOWN:
                renderSlide(1.0f);
                break;
            case TransitionType::FADE:
                renderFade(1.0f);
                break;
            case TransitionType::ZOOM_IN:
            case TransitionType::ZOOM_OUT:
                renderZoom(1.0f);
                break;
            default:
                break;
        }

        state_ = TransitionState::COMPLETED;

        if (on_complete_) {
            on_complete_();
        }

        ESP_LOGD(TAG, "Transición completada");
        return;
    }

    // Actualizar progreso
    progress_ = static_cast<float>(elapsed) / config_.duration_ms;

    // Easing function (ease-out cubic)
    float eased = 1.0f - powf(1.0f - progress_, 3);
    progress_ = eased;

    // Renderizar frame actual
    switch (config_.type) {
        case TransitionType::SLIDE_LEFT:
        case TransitionType::SLIDE_RIGHT:
        case TransitionType::SLIDE_UP:
        case TransitionType::SLIDE_DOWN:
            renderSlide(progress_);
            break;
        case TransitionType::FADE:
            renderFade(progress_);
            break;
        case TransitionType::ZOOM_IN:
        case TransitionType::ZOOM_OUT:
            renderZoom(progress_);
            break;
        default:
            break;
    }
}

void TransitionManager::renderSlide(float progress) {
    // Placeholder - implementar slide real con doble buffer
    // Por ahora, solo log
    ESP_LOGD(TAG, "Slide progress: %.2f", progress);
}

void TransitionManager::renderFade(float progress) {
    // Placeholder - implementar fade real
    // Por ahora, solo log
    ESP_LOGD(TAG, "Fade progress: %.2f", progress);
}

void TransitionManager::renderZoom(float progress) {
    // Placeholder - implementar zoom real
    // Por ahora, solo log
    ESP_LOGD(TAG, "Zoom progress: %.2f", progress);
}

// Transiciones estáticas (implementaciones simples)

void TransitionManager::slideLeft(DisplayDriver& display, uint32_t ms) {
    TransitionConfig config;
    config.type = TransitionType::SLIDE_LEFT;
    config.duration_ms = ms;
    getInstance().start(config);

    // Esperar a que complete (blocking)
    while (getInstance().isRunning()) {
        getInstance().update();
        delay(10);
    }
}

void TransitionManager::slideRight(DisplayDriver& display, uint32_t ms) {
    TransitionConfig config;
    config.type = TransitionType::SLIDE_RIGHT;
    config.duration_ms = ms;
    getInstance().start(config);

    while (getInstance().isRunning()) {
        getInstance().update();
        delay(10);
    }
}

void TransitionManager::fade(DisplayDriver& display, uint32_t ms) {
    TransitionConfig config;
    config.type = TransitionType::FADE;
    config.duration_ms = ms;
    getInstance().start(config);

    while (getInstance().isRunning()) {
        getInstance().update();
        delay(10);
    }
}

void TransitionManager::none(DisplayDriver& display) {
    // No transition, instantáneo
}

// ScreenTransition implementation

bool ScreenTransition::captureScreen(uint16_t* buffer, size_t size) {
    if (!buffer) return false;

    // TODO: Capturar pantalla actual al buffer
    // display.readPixels(0, 0, width, height, buffer);

    return true;
}

bool ScreenTransition::restoreScreen(uint16_t* buffer, size_t size) {
    if (!buffer) return false;

    // TODO: Restaurar pantalla desde buffer
    // display.pushPixels(0, 0, width, height, buffer);

    return true;
}

void ScreenTransition::wipe(DisplayDriver& display, TransitionType type,
                            uint32_t ms, uint16_t color) {
    const int steps = 20;
    const int delay_ms = ms / steps;

    for (int i = 0; i <= steps; i++) {
        float progress = static_cast<float>(i) / steps;
        renderWipe(display, progress, type, color);
        delay(delay_ms);
    }
}

void ScreenTransition::renderWipe(DisplayDriver& display, float progress,
                                  TransitionType type, uint16_t color) {
    int w = display.width();
    int h = display.height();

    switch (type) {
        case TransitionType::SLIDE_LEFT:
            // Wipe de izquierda a derecha
            display.fillRect(0, 0, w * progress, h, color);
            break;

        case TransitionType::SLIDE_RIGHT:
            // Wipe de derecha a izquierda
            display.fillRect(w * (1 - progress), 0, w * progress, h, color);
            break;

        case TransitionType::SLIDE_UP:
            // Wipe de arriba a abajo
            display.fillRect(0, 0, w, h * progress, color);
            break;

        case TransitionType::SLIDE_DOWN:
            // Wipe de abajo a arriba
            display.fillRect(0, h * (1 - progress), w, h * progress, color);
            break;

        case TransitionType::FADE:
            // Fade con cuadros más oscuros
            {
                uint8_t alpha = progress * 255;
                uint16_t fade_color = display.color565(alpha, alpha, alpha);
                display.fillRect(0, 0, w, h, fade_color);
            }
            break;

        default:
            break;
    }
}

void ScreenTransition::swapWidgets(DisplayDriver& display,
                                   int x1, int y1, int w1, int h1,
                                   int x2, int y2, int w2, int h2,
                                   uint32_t ms) {
    // Animación de intercambio de widgets
    const int steps = 15;
    const int delay_ms = ms / steps;

    // Calcular distancias
    int dx1 = x2 - x1;
    int dy1 = y2 - y1;
    int dx2 = x1 - x2;
    int dy2 = y1 - y2;

    for (int i = 0; i <= steps; i++) {
        float t = static_cast<float>(i) / steps;

        // Easing ease-out
        t = 1.0f - powf(1.0f - t, 2);

        int curr_x1 = x1 + dx1 * t;
        int curr_y1 = y1 + dy1 * t;
        int curr_x2 = x2 + dx2 * t;
        int curr_y2 = y2 + dy2 * t;

        // TODO: Renderizar widgets en posiciones intermedias
        // Por ahora, solo delay

        delay(delay_ms);
    }
}

} // namespace ui
