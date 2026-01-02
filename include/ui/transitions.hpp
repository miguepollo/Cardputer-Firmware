/*
 * Cardputer ADV - Transitions Manager
 * Animaciones de transición entre pantallas
 */

#ifndef TRANSITIONS_HPP
#define TRANSITIONS_HPP

#include <functional>
#include "display_driver.hpp"

namespace ui {

// Tipos de transición
enum class TransitionType : uint8_t {
    NONE,       // Corte instantáneo
    SLIDE_LEFT,
    SLIDE_RIGHT,
    SLIDE_UP,
    SLIDE_DOWN,
    FADE,
    ZOOM_IN,
    ZOOM_OUT
};

// Estados de la transición
enum class TransitionState : uint8_t {
    IDLE,
    RUNNING,
    COMPLETED
};

// Configuración de transición
struct TransitionConfig {
    TransitionType type = TransitionType::NONE;
    uint32_t duration_ms = 300;
    uint16_t color = colors::BACKGROUND;  // Para fade
    bool auto_reverse = false;
};

// Clase Transition Manager
class TransitionManager {
public:
    static TransitionManager& getInstance() {
        static TransitionManager instance;
        return instance;
    }

    // No copiable
    TransitionManager(const TransitionManager&) = delete;
    TransitionManager& operator=(const TransitionManager&) = delete;

    // Iniciar transición
    bool start(const TransitionConfig& config,
               std::function<void()> on_complete = nullptr);

    // Actualizar animación
    void update();

    // Estado
    bool isRunning() const { return state_ == TransitionState::RUNNING; }
    TransitionState getState() const { return state_; }
    float getProgress() const { return progress_; }  // 0.0 - 1.0

    // Configuración global
    void setDefaultType(TransitionType type) { default_type_ = type; }
    void setDefaultDuration(uint32_t ms) { default_duration_ms_ = ms; }

    // Transiciones predefinidas
    static void slideLeft(DisplayDriver& display, uint32_t ms = 300);
    static void slideRight(DisplayDriver& display, uint32_t ms = 300);
    static void fade(DisplayDriver& display, uint32_t ms = 300);
    static void none(DisplayDriver& display);

private:
    TransitionManager() = default;
    ~TransitionManager() = default;

    void renderSlide(float progress);
    void renderFade(float progress);
    void renderZoom(float progress);

    TransitionState state_ = TransitionState::IDLE;
    TransitionConfig config_;
    float progress_ = 0.0f;
    uint32_t start_time_ = 0;

    TransitionType default_type_ = TransitionType::SLIDE_LEFT;
    uint32_t default_duration_ms_ = 300;

    std::function<void()> on_complete_;

    // Buffer para transiciones (si hay suficiente RAM)
    static constexpr size_t BUFFER_SIZE = 240 * 135 * 2;  // RGB565
    uint16_t* buffer_ = nullptr;
};

// Helper class para transiciones de pantalla
class ScreenTransition {
public:
    // Transición con buffer guardado
    static bool captureScreen(uint16_t* buffer, size_t size);
    static bool restoreScreen(uint16_t* buffer, size_t size);

    // Transición sin buffer (directo)
    static void wipe(DisplayDriver& display, TransitionType type,
                     uint32_t ms, uint16_t color);

    // Transición entre dos widgets
    static void swapWidgets(DisplayDriver& display,
                           int x1, int y1, int w1, int h1,
                           int x2, int y2, int w2, int h2,
                           uint32_t ms);

private:
    static void renderWipe(DisplayDriver& display, float progress,
                          TransitionType type, uint16_t color);
};

} // namespace ui

#endif // TRANSITIONS_HPP
