/*
 * Cardputer ADV - Dashboard Manager Implementation
 */

#include "dashboard/dashboard_manager.hpp"
#include "weather/weather_manager.hpp"
#include "youtube/youtube_manager.hpp"
#include "esp_log.h"
#include <ctime>
#include <cstring>

static const char* TAG = "DashboardManager";

namespace dashboard {

// ========== WEATHER WIDGET ==========

WeatherWidget::WeatherWidget(const WidgetConfig& config)
    : Widget(WidgetType::WEATHER, config) {
    location_name_ = config.data_source;
}

void WeatherWidget::update() {
    auto* weather_mgr = weather::WeatherManager::getInstance();
    const weather::WeatherData* data = weather_mgr->getCurrentWeather(location_name_);

    if (data && data->is_valid()) {
        data_.title = data->location_name;
        data_.value = std::to_string(static_cast<int>(data->temperature)) + "°C";
        data_.subtitle = data->description;
        data_.extra = "H: " + std::to_string(static_cast<int>(data->humidity)) + "%";
        data_.last_update = xTaskGetTickCount() / 1000;
    } else {
        data_.title = location_name_;
        data_.value = "--°C";
        data_.subtitle = "Sin datos";
        data_.extra = "";
    }
}

void WeatherWidget::render(int x, int y, int width, int height) {
    // TODO: Renderizar en display real
    ESP_LOGD(TAG, "WeatherWidget: %s - %s", data_.title.c_str(), data_.value.c_str());
}

// ========== YOUTUBE WIDGET ==========

YouTubeWidget::YouTubeWidget(const WidgetConfig& config)
    : Widget(WidgetType::YOUTUBE, config) {
    channel_id_ = config.data_source;
}

void YouTubeWidget::update() {
    auto* yt_mgr = youtube::YoutubeManager::getInstance();
    const youtube::ChannelData* data = yt_mgr->getChannelData(channel_id_);

    if (data && data->is_valid()) {
        data_.title = data->title;
        data_.value = formatSubscribers(data->subscriber_count);
        data_.subtitle = std::to_string(data->video_count) + " vídeos";
        data_.extra = formatViews(data->view_count) + " vistas";
        data_.last_update = xTaskGetTickCount() / 1000;
    } else {
        data_.title = channel_id_;
        data_.value = "-- subs";
        data_.subtitle = "Sin datos";
        data_.extra = "";
    }
}

void YouTubeWidget::render(int x, int y, int width, int height) {
    // TODO: Renderizar en display real
    ESP_LOGD(TAG, "YouTubeWidget: %s - %s", data_.title.c_str(), data_.value.c_str());
}

std::string YouTubeWidget::formatSubscribers(int64_t count) {
    if (count >= 1000000) {
        return std::to_string(count / 1000000) + "M";
    } else if (count >= 1000) {
        return std::to_string(count / 1000) + "K";
    }
    return std::to_string(count);
}

std::string YouTubeWidget::formatViews(int64_t count) {
    if (count >= 1000000) {
        return std::to_string(count / 1000000) + "M";
    } else if (count >= 1000) {
        return std::to_string(count / 1000) + "K";
    }
    return std::to_string(count);
}

// ========== CLOCK WIDGET ==========

ClockWidget::ClockWidget(const WidgetConfig& config)
    : Widget(WidgetType::CLOCK, config) {
}

void ClockWidget::update() {
    time_t now;
    time(&now);
    struct tm* timeinfo = localtime(&now);

    char time_str[32];
    if (format_24h_) {
        if (show_seconds_) {
            strftime(time_str, sizeof(time_str), "%H:%M:%S", timeinfo);
        } else {
            strftime(time_str, sizeof(time_str), "%H:%M", timeinfo);
        }
    } else {
        if (show_seconds_) {
            strftime(time_str, sizeof(time_str), "%I:%M:%S %p", timeinfo);
        } else {
            strftime(time_str, sizeof(time_str), "%I:%M %p", timeinfo);
        }
    }

    data_.value = time_str;

    char date_str[32];
    strftime(date_str, sizeof(date_str), "%d/%m/%Y", timeinfo);
    data_.subtitle = date_str;

    data_.title = "Reloj";
    data_.last_update = xTaskGetTickCount() / 1000;
}

void ClockWidget::render(int x, int y, int width, int height) {
    // TODO: Renderizar en display real
    ESP_LOGD(TAG, "ClockWidget: %s", data_.value.c_str());
}

// ========== CUSTOM WIDGET ==========

CustomWidget::CustomWidget(const WidgetConfig& config)
    : Widget(WidgetType::CUSTOM, config) {
    data_.title = config_.data_source;
}

void CustomWidget::render(int x, int y, int width, int height) {
    // TODO: Renderizar en display real
    ESP_LOGD(TAG, "CustomWidget: %s - %s", data_.title.c_str(), data_.value.c_str());
}

// ========== DASHBOARD MANAGER ==========

void DashboardManager::init() {
    ESP_LOGI(TAG, "Iniciando Dashboard Manager...");

    // Cargar configuración
    loadConfig();

    // Si no hay dashboards, crear uno por defecto
    if (dashboards_.empty()) {
        DashboardConfig default_dashboard;
        default_dashboard.name = "Principal";
        default_dashboard.auto_rotate_interval_ms = 0;
        default_dashboard.transition = TransitionType::SLIDE;

        // Widget de reloj
        WidgetConfig clock_config;
        clock_config.type = WidgetType::CLOCK;
        clock_config.geometry = WidgetGeometry(0, 0, 120, 67);
        clock_config.enabled = true;
        default_dashboard.widgets.push_back(clock_config);

        // Widget de weather (si hay ubicaciones)
        auto* weather_mgr = weather::WeatherManager::getInstance();
        if (weather_mgr->getLocationCount() > 0) {
            WidgetConfig weather_config;
            weather_config.type = WidgetType::WEATHER;
            weather_config.geometry = WidgetGeometry(120, 0, 120, 67);
            weather_config.data_source = weather_mgr->getLocations()[0].name;
            weather_config.enabled = true;
            default_dashboard.widgets.push_back(weather_config);
        }

        dashboards_.push_back(default_dashboard);

        ESP_LOGI(TAG, "Dashboard por defecto creado");
    }

    // Crear widgets para todos los dashboards
    widgets_.resize(dashboards_.size());
    for (size_t i = 0; i < dashboards_.size(); i++) {
        createWidgetsForDashboard(i);
    }

    initialized_ = true;
    ESP_LOGI(TAG, "Dashboard Manager iniciado - %d dashboards",
             dashboards_.size());
}

void DashboardManager::deinit() {
    widgets_.clear();
    dashboards_.clear();
    initialized_ = false;
}

bool DashboardManager::addDashboard(const DashboardConfig& config) {
    dashboards_.push_back(config);

    size_t idx = dashboards_.size() - 1;
    widgets_.resize(dashboards_.size());
    createWidgetsForDashboard(idx);

    ESP_LOGI(TAG, "Dashboard agregado: %s", config.name.c_str());

    saveConfig();
    return true;
}

bool DashboardManager::removeDashboard(size_t index) {
    if (index >= dashboards_.size()) return false;

    auto it = dashboards_.begin() + index;
    ESP_LOGI(TAG, "Dashboard eliminado: %s", it->name.c_str());

    dashboards_.erase(it);
    widgets_.erase(widgets_.begin() + index);

    if (current_dashboard_ >= dashboards_.size()) {
        current_dashboard_ = dashboards_.size() > 0 ? dashboards_.size() - 1 : 0;
    }

    saveConfig();
    return true;
}

void DashboardManager::nextDashboard() {
    if (dashboards_.size() <= 1) return;

    previous_dashboard_ = current_dashboard_;
    current_dashboard_ = (current_dashboard_ + 1) % dashboards_.size();

    transitionStart();
}

void DashboardManager::prevDashboard() {
    if (dashboards_.size() <= 1) return;

    previous_dashboard_ = current_dashboard_;
    current_dashboard_ = (current_dashboard_ == 0)
        ? dashboards_.size() - 1
        : current_dashboard_ - 1;

    transitionStart();
}

void DashboardManager::setDashboard(size_t index) {
    if (index >= dashboards_.size()) return;

    previous_dashboard_ = current_dashboard_;
    current_dashboard_ = index;

    transitionStart();
}

const dashboard::DashboardConfig* DashboardManager::getCurrentDashboard() const {
    if (current_dashboard_ >= dashboards_.size()) return nullptr;
    return &dashboards_[current_dashboard_];
}

size_t DashboardManager::getWidgetCount() const {
    if (current_dashboard_ >= widgets_.size()) return 0;
    return widgets_[current_dashboard_].size();
}

dashboard::Widget* DashboardManager::getWidget(size_t index) {
    if (current_dashboard_ >= widgets_.size()) return nullptr;
    if (index >= widgets_[current_dashboard_].size()) return nullptr;
    return widgets_[current_dashboard_][index].get();
}

void DashboardManager::render() {
    if (in_transition_) {
        renderTransition();
        return;
    }

    auto* dashboard = getCurrentDashboard();
    if (!dashboard) return;

    // Renderizar cada widget
    for (size_t i = 0; i < dashboard->widgets.size(); i++) {
        const auto& config = dashboard->widgets[i];
        if (!config.enabled) continue;

        auto* widget = getWidget(i);
        if (widget) {
            widget->render(config.geometry.x, config.geometry.y,
                          config.geometry.width, config.geometry.height);
        }
    }
}

void DashboardManager::renderTransition() {
    transitionUpdate();

    // TODO: Implementar animación de transición
    // Por ahora, cortar
    if (!in_transition_) {
        render();
    }
}

bool DashboardManager::onWidgetClick(int x, int y) {
    auto* dashboard = getCurrentDashboard();
    if (!dashboard) return false;

    for (size_t i = 0; i < dashboard->widgets.size(); i++) {
        const auto& config = dashboard->widgets[i];
        if (!config.enabled) continue;

        // Check si click está dentro del widget
        if (x >= config.geometry.x &&
            x < config.geometry.x + config.geometry.width &&
            y >= config.geometry.y &&
            y < config.geometry.y + config.geometry.height) {

            showWidgetDetail(i);
            return true;
        }
    }

    return false;
}

void DashboardManager::showWidgetDetail(size_t widget_index) {
    auto* widget = getWidget(widget_index);
    if (!widget) return;

    // TODO: Mostrar pantalla de detalle del widget
    ESP_LOGI(TAG, "Detalle del widget %d", widget_index);

    WidgetData data = widget->getData();
    ESP_LOGI(TAG, "  %s: %s", data.title.c_str(), data.value.c_str());
    ESP_LOGI(TAG, "  %s", data.subtitle.c_str());
}

void DashboardManager::update() {
    // Actualizar todos los widgets del dashboard actual
    for (size_t i = 0; i < getWidgetCount(); i++) {
        auto* widget = getWidget(i);
        if (widget && widget->isEnabled()) {
            widget->update();
        }
    }

    // Auto-rotación
    if (auto_rotate_ && dashboards_.size() > 1) {
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (now - last_rotate_ >= rotate_interval_) {
            last_rotate_ = now;
            nextDashboard();
        }
    }
}

void DashboardManager::createWidgetsForDashboard(size_t dashboard_index) {
    if (dashboard_index >= dashboards_.size()) return;

    const auto& dashboard = dashboards_[dashboard_index];
    widgets_[dashboard_index].clear();

    for (const auto& config : dashboard.widgets) {
        std::unique_ptr<Widget> widget;

        switch (config.type) {
            case WidgetType::WEATHER:
                widget = std::make_unique<WeatherWidget>(config);
                break;

            case WidgetType::YOUTUBE:
                widget = std::make_unique<YouTubeWidget>(config);
                break;

            case WidgetType::CLOCK:
                widget = std::make_unique<ClockWidget>(config);
                break;

            case WidgetType::CUSTOM:
                widget = std::make_unique<CustomWidget>(config);
                break;

            default:
                continue;
        }

        widgets_[dashboard_index].push_back(std::move(widget));
    }
}

void DashboardManager::transitionStart() {
    in_transition_ = true;
    transition_start_ = xTaskGetTickCount() * portTICK_PERIOD_MS;
}

void DashboardManager::transitionUpdate() {
    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
    if (now - transition_start_ >= TRANSITION_DURATION_MS) {
        in_transition_ = false;
    }
}

bool DashboardManager::loadConfig() {
    // TODO: Cargar desde SD /sd/cardputer/config/dashboard.json
    ESP_LOGI(TAG, "Cargando config dashboard desde SD...");
    return true;
}

bool DashboardManager::saveConfig() {
    // TODO: Guardar en SD /sd/cardputer/config/dashboard.json
    ESP_LOGI(TAG, "Guardando config dashboard en SD...");
    return true;
}

} // namespace dashboard
