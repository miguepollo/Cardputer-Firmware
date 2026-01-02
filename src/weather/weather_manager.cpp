/*
 * Cardputer ADV - Weather Manager Implementation
 */

#include "weather/weather_manager.hpp"
#include "esp_log.h"
#include "esp_http_client.h"
#include "cJSON.h"
#include <cstring>
#include <cstdio>

static const char* TAG = "WeatherManager";

namespace weather {

bool WeatherManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "Weather Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando Weather Manager...");

    // Cargar configuración
    loadConfig();

    initialized_ = true;
    ESP_LOGI(TAG, "Weather Manager iniciado - %d ubicaciones cargadas",
             locations_.size());

    return true;
}

void WeatherManager::deinit() {
    // Limpiar cache
    weather_cache_.clear();
    forecast_cache_.clear();
    cache_timestamps_.clear();

    initialized_ = false;
}

bool WeatherManager::addLocation(const std::string& name, float lat, float lon) {
    LocationConfig loc;
    loc.name = name;
    loc.latitude = lat;
    loc.longitude = lon;
    loc.api_key = api_key_;

    locations_.push_back(loc);

    ESP_LOGI(TAG, "Ubicación agregada: %s (%.4f, %.4f)", name.c_str(), lat, lon);

    saveConfig();
    return true;
}

bool WeatherManager::removeLocation(const std::string& name) {
    auto it = std::remove_if(locations_.begin(), locations_.end(),
        [&name](const LocationConfig& loc) { return loc.name == name; });

    if (it != locations_.end()) {
        locations_.erase(it, locations_.end());

        // Limpiar cache
        weather_cache_.erase(name);
        forecast_cache_.erase(name);
        cache_timestamps_.erase(name);

        saveConfig();
        return true;
    }

    return false;
}

weather::LocationConfig* WeatherManager::getLocation(const std::string& name) {
    for (auto& loc : locations_) {
        if (loc.name == name) {
            return &loc;
        }
    }
    return nullptr;
}

bool WeatherManager::fetchCurrentWeather(const std::string& location_name) {
    if (!initialized_) {
        ESP_LOGE(TAG, "Weather Manager no inicializado");
        return false;
    }

    LocationConfig* loc = getLocation(location_name);
    if (!loc) {
        snprintf(last_error_, sizeof(last_error_), "Ubicación no encontrada: %s",
                 location_name.c_str());
        ESP_LOGE(TAG, "%s", last_error_);
        return false;
    }

    if (loc->api_key.empty() && api_key_.empty()) {
        snprintf(last_error_, sizeof(last_error_), "API key no configurada");
        ESP_LOGE(TAG, "%s", last_error_);
        state_ = WeatherState::ERROR;
        return false;
    }

    // Usar API key de la ubicación o la global
    if (!loc->api_key.empty()) {
        return fetchFromAPI(*loc, weather_cache_[location_name]);
    } else {
        LocationConfig temp = *loc;
        temp.api_key = api_key_;
        return fetchFromAPI(temp, weather_cache_[location_name]);
    }
}

bool WeatherManager::fetchAllLocations() {
    if (locations_.empty()) {
        ESP_LOGW(TAG, "No hay ubicaciones configuradas");
        return false;
    }

    bool all_success = true;
    for (const auto& loc : locations_) {
        if (!fetchCurrentWeather(loc.name)) {
            all_success = false;
        }
    }

    return all_success;
}

void WeatherManager::refresh() {
    if (auto_refresh_) {
        fetchAllLocations();
    }
}

const weather::WeatherData* WeatherManager::getCurrentWeather(const std::string& location_name) {
    auto it = weather_cache_.find(location_name);
    if (it != weather_cache_.end() && isCacheValid(location_name)) {
        return &it->second;
    }

    // Cache expirado o no existe, intentar fetch
    if (initialized_) {
        fetchCurrentWeather(location_name);
        auto it2 = weather_cache_.find(location_name);
        if (it2 != weather_cache_.end()) {
            return &it2->second;
        }
    }

    return nullptr;
}

const weather::WeatherData* WeatherManager::getCurrentWeather(size_t index) {
    if (index >= locations_.size()) return nullptr;
    return getCurrentWeather(locations_[index].name);
}

const weather::ForecastData* WeatherManager::getForecast(const std::string& location_name) {
    auto it = forecast_cache_.find(location_name);
    if (it != forecast_cache_.end()) {
        return &it->second;
    }
    return nullptr;
}

void WeatherManager::update() {
    if (!initialized_) return;

    uint32_t now = xTaskGetTickCount() / 1000;  // Segundos

    if (auto_refresh_ && (now - last_refresh_ >= refresh_interval_)) {
        last_refresh_ = now;
        refresh();
    }
}

std::string WeatherManager::buildCurrentWeatherURL(const LocationConfig& loc) {
    char url[256];
    snprintf(url, sizeof(url),
        "https://%s%s?lat=%.4f&lon=%.4f&appid=%s&units=metric&lang=es",
        DEFAULT_BASE_URL, CURRENT_ENDPOINT,
        loc.latitude, loc.longitude,
        loc.api_key.c_str());
    return std::string(url);
}

std::string WeatherManager::buildForecastURL(const LocationConfig& loc) {
    char url[256];
    snprintf(url, sizeof(url),
        "https://%s%s?lat=%.4f&lon=%.4f&appid=%s&units=metric&lang=es",
        DEFAULT_BASE_URL, FORECAST_ENDPOINT,
        loc.latitude, loc.longitude,
        loc.api_key.c_str());
    return std::string(url);
}

// HTTP response handler
struct http_response_t {
    std::string data;
    int status_code;
};

static esp_err_t http_event_handler(esp_http_client_event_t *evt) {
    auto* response = static_cast<http_response_t*>(evt->user_data);

    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (evt->data_len > 0) {
                response->data.append(static_cast<char*>(evt->data), evt->data_len);
            }
            break;

        case HTTP_EVENT_ON_STATUS:
            response->status_code = evt->status_code;
            break;

        default:
            break;
    }

    return ESP_OK;
}

bool WeatherManager::fetchFromAPI(const LocationConfig& location, WeatherData& data) {
    std::string url = buildCurrentWeatherURL(location);

    ESP_LOGI(TAG, "Fetch: %s", location.name.c_str());
    ESP_LOGD(TAG, "URL: %s", url.c_str());

    state_ = WeatherState::FETCHING;
    core::EventBus::getInstance().publish(core::EventType::API_REQUEST_START);

    http_response_t response{};
    response.status_code = 0;

    esp_http_client_config_t config = {};
    config.url = url.c_str();
    config.event_handler = http_event_handler;
    config.user_data = &response;
    config.timeout_ms = 10000;
    config.buffer_size = 4096;
    config.method = HTTP_METHOD_GET;

    esp_http_client_handle_t client = esp_http_client_init(&config);

    esp_err_t err = esp_http_client_perform(client);
    esp_http_client_cleanup(client);

    if (err != ESP_OK) {
        snprintf(last_error_, sizeof(last_error_), "HTTP error: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "%s", last_error_);
        state_ = WeatherState::ERROR;
        core::EventBus::getInstance().publish(core::EventType::API_REQUEST_FAILED);
        return false;
    }

    if (response.status_code != 200) {
        snprintf(last_error_, sizeof(last_error_), "HTTP %d", response.status_code);
        ESP_LOGE(TAG, "Error HTTP %d", response.status_code);
        state_ = WeatherState::ERROR;
        core::EventBus::getInstance().publish(core::EventType::API_REQUEST_FAILED);
        return false;
    }

    // Parse JSON
    cJSON* root = cJSON_Parse(response.data.c_str());
    if (!root) {
        snprintf(last_error_, sizeof(last_error_), "JSON parse error");
        ESP_LOGE(TAG, "Error parseando JSON");
        state_ = WeatherState::ERROR;
        return false;
    }

    // Extraer datos
    cJSON* weather = cJSON_GetObjectItem(root, "weather");
    cJSON* main = cJSON_GetObjectItem(root, "main");
    cJSON* wind = cJSON_GetObjectItem(root, "wind");
    cJSON* sys = cJSON_GetObjectItem(root, "sys");
    cJSON* name = cJSON_GetObjectItem(root, "name");

    if (weather && cJSON_GetArrayItem(weather, 0)) {
        cJSON* weather_item = cJSON_GetArrayItem(weather, 0);
        cJSON* desc = cJSON_GetObjectItem(weather_item, "description");
        cJSON* code = cJSON_GetObjectItem(weather_item, "id");

        if (desc) data.description = desc->valuestring;
        if (code) data.weather_code = code->valueint;
    }

    if (name) {
        data.location_name = name->valuestring;
    } else {
        data.location_name = location.name;
    }

    if (main) {
        cJSON* temp = cJSON_GetObjectItem(main, "temp");
        cJSON* feels = cJSON_GetObjectItem(main, "feels_like");
        cJSON* humid = cJSON_GetObjectItem(main, "humidity");

        if (temp) data.temperature = temp->valuedouble;
        if (feels) data.feels_like = feels->valuedouble;
        if (humid) data.humidity = humid->valuedouble;
    }

    if (wind) {
        cJSON* speed = cJSON_GetObjectItem(wind, "speed");
        if (speed) data.wind_speed = speed->valuedouble;
    }

    data.timestamp = xTaskGetTickCount() / 1000;

    cJSON_Delete(root);

    // Actualizar cache
    updateCache(location.name, data);

    state_ = WeatherState::UPDATED;
    last_error_[0] = '\0';

    core::EventBus::getInstance().publish(core::EventType::WEATHER_UPDATED);

    ESP_LOGI(TAG, "Weather actualizado: %s - %.1f°C, %s",
             data.location_name.c_str(), data.temperature, data.description.c_str());

    return true;
}

void WeatherManager::updateCache(const std::string& name, const WeatherData& data) {
    weather_cache_[name] = data;
    cache_timestamps_[name] = xTaskGetTickCount() / 1000;
}

bool WeatherManager::isCacheValid(const std::string& name) const {
    auto it = cache_timestamps_.find(name);
    if (it == cache_timestamps_.end()) return false;

    uint32_t now = xTaskGetTickCount() / 1000;
    return (now - it->second) < refresh_interval_;
}

bool WeatherManager::loadConfig() {
    // TODO: Cargar desde SD /sd/cardputer/config/weather.json
    ESP_LOGI(TAG, "Cargando config weather desde SD...");

    // Placeholder - agregar algunas ubicaciones por defecto para testing
    if (locations_.empty()) {
        // Madrid (ejemplo)
        addLocation("Madrid", 40.4168f, -3.7038f);
    }

    return true;
}

bool WeatherManager::saveConfig() {
    // TODO: Guardar en SD /sd/cardputer/config/weather.json
    ESP_LOGI(TAG, "Guardando config weather en SD...");
    return true;
}

} // namespace weather
