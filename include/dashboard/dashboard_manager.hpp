/*
 * Cardputer ADV - Dashboard Manager
 * Sistema de dashboards configurables con widgets
 */

#ifndef DASHBOARD_MANAGER_HPP
#define DASHBOARD_MANAGER_HPP

#include <string>
#include <vector>
#include <memory>
#include "core/event_bus.hpp"
#include "cardputer_config.hpp"

namespace dashboard {

// Tipos de widgets
enum class WidgetType : uint8_t {
    WEATHER,
    YOUTUBE,
    CLOCK,
    CUSTOM,
    NONE
};

// Tipos de transición
enum class TransitionType : uint8_t {
    NONE,   // Cut instantáneo
    SLIDE,
    FADE
};

// Posición y tamaño de widget
struct WidgetGeometry {
    int x;
    int y;
    int width;
    int height;

    WidgetGeometry() : x(0), y(0), width(0), height(0) {}
    WidgetGeometry(int ix, int iy, int w, int h)
        : x(ix), y(iy), width(w), height(h) {}
};

// Datos del widget (variant-like)
struct WidgetData {
    WidgetType type;
    std::string title;
    std::string subtitle;
    std::string value;
    std::string extra;      // Info adicional
    uint32_t last_update;

    bool is_valid() const { return !title.empty() || !value.empty(); }
};

// Configuración de un widget en el dashboard
struct WidgetConfig {
    WidgetType type;
    WidgetGeometry geometry;
    std::string data_source;  // ID de ubicación weather, canal YouTube, etc.
    bool enabled = true;
    uint8_t dashboard_index = 0;
};

// Configuración de un dashboard
struct DashboardConfig {
    std::string name;
    std::vector<WidgetConfig> widgets;
    uint32_t auto_rotate_interval_ms = 0;  // 0 = manual
    TransitionType transition = TransitionType::SLIDE;
};

// Clase base de Widget
class Widget {
public:
    Widget(WidgetType type, const WidgetConfig& config)
        : type_(type), config_(config) {}

    virtual ~Widget() = default;

    virtual void update() = 0;
    virtual void render(int x, int y, int width, int height) = 0;
    virtual WidgetData getData() const = 0;

    WidgetType getType() const { return type_; }
    const WidgetConfig& getConfig() const { return config_; }
    bool isEnabled() const { return config_.enabled; }

protected:
    WidgetType type_;
    WidgetConfig config_;
};

// Widget de Weather
class WeatherWidget : public Widget {
public:
    WeatherWidget(const WidgetConfig& config);

    void update() override;
    void render(int x, int y, int width, int height) override;
    WidgetData getData() const override { return data_; }

private:
    WidgetData data_;
    std::string location_name_;
};

// Widget de YouTube
class YouTubeWidget : public Widget {
public:
    YouTubeWidget(const WidgetConfig& config);

    void update() override;
    void render(int x, int y, int width, int height) override;
    WidgetData getData() const override { return data_; }

private:
    WidgetData data_;
    std::string channel_id_;

    static std::string formatSubscribers(int64_t count);
    static std::string formatViews(int64_t count);
};

// Widget de Reloj
class ClockWidget : public Widget {
public:
    ClockWidget(const WidgetConfig& config);

    void update() override;
    void render(int x, int y, int width, int height) override;
    WidgetData getData() const override { return data_; }

    void setFormat24h(bool format_24h) { format_24h_ = format_24h; }
    void setShowSeconds(bool show_seconds) { show_seconds_ = show_seconds; }

private:
    WidgetData data_;
    bool format_24h_ = true;
    bool show_seconds_ = false;
};

// Widget Custom (texto/valor arbitrario)
class CustomWidget : public Widget {
public:
    CustomWidget(const WidgetConfig& config);

    void update() override { /* Los datos vienen de config */ }
    void render(int x, int y, int width, int height) override;
    WidgetData getData() const override { return data_; }

    void setTitle(const std::string& title) { data_.title = title; }
    void setValue(const std::string& value) { data_.value = value; }

private:
    WidgetData data_;
};

// Singleton Dashboard Manager
class DashboardManager {
public:
    static DashboardManager& getInstance() {
        static DashboardManager instance;
        return instance;
    }

    // No copiable
    DashboardManager(const DashboardManager&) = delete;
    DashboardManager& operator=(const DashboardManager&) = delete;

    void init();
    void deinit();

    // Gestión de dashboards
    bool addDashboard(const DashboardConfig& config);
    bool removeDashboard(size_t index);
    const std::vector<DashboardConfig>& getDashboards() const { return dashboards_; }
    size_t getDashboardCount() const { return dashboards_.size(); }

    // Navegación
    void nextDashboard();
    void prevDashboard();
    void setDashboard(size_t index);
    size_t getCurrentDashboardIndex() const { return current_dashboard_; }
    const DashboardConfig* getCurrentDashboard() const;

    // Auto-rotación
    void setAutoRotate(bool enabled) { auto_rotate_ = enabled; }
    bool getAutoRotate() const { return auto_rotate_; }
    void setRotateInterval(uint32_t ms) { rotate_interval_ = ms; }

    // Widgets
    size_t getWidgetCount() const;
    Widget* getWidget(size_t index);

    // Renderizado
    void render();
    void renderTransition();

    // Interacción
    bool onWidgetClick(int x, int y);
    void showWidgetDetail(size_t widget_index);

    // Update loop
    void update();

    // Configuración
    bool loadConfig();
    bool saveConfig();

private:
    DashboardManager() = default;
    ~DashboardManager() = default;

    void createWidgetsForDashboard(size_t dashboard_index);
    void transitionStart();
    void transitionUpdate();

    std::vector<DashboardConfig> dashboards_;
    std::vector<std::vector<std::unique_ptr<Widget>>> widgets_;  // [dashboard][widget]

    size_t current_dashboard_ = 0;
    size_t previous_dashboard_ = 0;

    // Auto-rotación
    bool auto_rotate_ = false;
    uint32_t rotate_interval_ = 10000;  // 10 segundos
    uint32_t last_rotate_ = 0;

    // Transición
    bool in_transition_ = false;
    uint32_t transition_start_ = 0;
    constexpr static uint32_t TRANSITION_DURATION_MS = 500;

    bool initialized_ = false;
};

} // namespace dashboard

#endif // DASHBOARD_MANAGER_HPP
