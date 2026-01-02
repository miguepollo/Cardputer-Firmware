/*
 * Cardputer ADV - YouTube Manager Implementation
 */

#include "youtube/youtube_manager.hpp"
#include "esp_log.h"
#include "esp_http_client.h"
#include "cJSON.h"
#include <cstring>
#include <cstdio>
#include <regex>

static const char* TAG = "YoutubeManager";

namespace youtube {

bool YoutubeManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "YouTube Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando YouTube Manager...");

    // Cargar configuración
    loadConfig();

    initialized_ = true;
    ESP_LOGI(TAG, "YouTube Manager iniciado - %d canales cargados",
             channels_.size());

    return true;
}

void YoutubeManager::deinit() {
    channel_cache_.clear();
    cache_timestamps_.clear();
    initialized_ = false;
}

bool YoutubeManager::addChannel(const std::string& channel_id, const std::string& display_name) {
    TrackedChannel ch;
    ch.channel_id = channel_id;
    ch.display_name = display_name.empty() ? channel_id : display_name;

    channels_.push_back(ch);

    ESP_LOGI(TAG, "Canal agregado: %s (%s)", ch.display_name.c_str(), ch.channel_id.c_str());

    saveConfig();
    return true;
}

bool YoutubeManager::addChannelByURL(const std::string& url, const std::string& display_name) {
    std::string channel_id = extractChannelIdFromURL(url);
    if (channel_id.empty()) {
        snprintf(last_error_, sizeof(last_error_), "URL inválida: %s", url.c_str());
        ESP_LOGE(TAG, "%s", last_error_);
        return false;
    }

    return addChannel(channel_id, display_name);
}

bool YoutubeManager::removeChannel(const std::string& channel_id) {
    auto it = std::remove_if(channels_.begin(), channels_.end(),
        [&channel_id](const TrackedChannel& ch) { return ch.channel_id == channel_id; });

    if (it != channels_.end()) {
        channels_.erase(it, channels_.end());
        channel_cache_.erase(channel_id);
        cache_timestamps_.erase(channel_id);

        saveConfig();
        return true;
    }

    return false;
}

bool YoutubeManager::fetchChannel(const std::string& channel_id) {
    if (!initialized_) {
        ESP_LOGE(TAG, "YouTube Manager no inicializado");
        return false;
    }

    if (api_key_.empty()) {
        snprintf(last_error_, sizeof(last_error_), "API key no configurada");
        ESP_LOGE(TAG, "%s", last_error_);
        state_ = YoutubeState::ERROR;
        return false;
    }

    // Encontrar el canal
    TrackedChannel* channel = nullptr;
    for (auto& ch : channels_) {
        if (ch.channel_id == channel_id) {
            channel = &ch;
            break;
        }
    }

    if (!channel) {
        snprintf(last_error_, sizeof(last_error_), "Canal no encontrado: %s", channel_id.c_str());
        return false;
    }

    return fetchFromAPI(*channel, channel_cache_[channel_id]);
}

bool YoutubeManager::fetchAllChannels() {
    if (channels_.empty()) {
        ESP_LOGW(TAG, "No hay canales configurados");
        return false;
    }

    bool all_success = true;
    for (const auto& ch : channels_) {
        if (!fetchChannel(ch.channel_id)) {
            all_success = false;
        }
    }

    return all_success;
}

void YoutubeManager::refresh() {
    if (auto_refresh_) {
        fetchAllChannels();
    }
}

const youtube::ChannelData* YoutubeManager::getChannelData(const std::string& channel_id) {
    auto it = channel_cache_.find(channel_id);
    if (it != channel_cache_.end() && isCacheValid(channel_id)) {
        return &it->second;
    }

    // Cache expirado o no existe, intentar fetch
    if (initialized_) {
        fetchChannel(channel_id);
        auto it2 = channel_cache_.find(channel_id);
        if (it2 != channel_cache_.end()) {
            return &it2->second;
        }
    }

    return nullptr;
}

const youtube::ChannelData* YoutubeManager::getChannelData(size_t index) {
    if (index >= channels_.size()) return nullptr;
    return getChannelData(channels_[index].channel_id);
}

void YoutubeManager::update() {
    if (!initialized_) return;

    uint32_t now = xTaskGetTickCount() / 1000;

    if (auto_refresh_ && (now - last_refresh_ >= refresh_interval_)) {
        last_refresh_ = now;
        refresh();
    }
}

std::string YoutubeManager::buildChannelStatsURL(const std::string& channel_id) {
    char url[512];
    snprintf(url, sizeof(url),
        "https://%s%s?part=statistics,snippet,contentDetails&id=%s&key=%s",
        YOUTUBE_API_HOST, CHANNELS_ENDPOINT, channel_id.c_str(), api_key_.c_str());
    return std::string(url);
}

std::string YoutubeManager::extractChannelIdFromURL(const std::string& url) {
    // Soporta varios formatos:
    // - youtube.com/channel/UC...
    // - youtube.com/c/username
    // - youtube.com/@username
    // - youtube.com/watch?v=... (extraer del vídeo)

    // Para URLs de canal directo
    size_t pos = url.find("/channel/");
    if (pos != std::string::npos) {
        size_t start = pos + 9;
        size_t end = url.find_first_of("?&", start);
        if (end == std::string::npos) end = url.length();
        return url.substr(start, end - start);
    }

    // Para handle (@username o /c/username) se necesita búsqueda
    // TODO: Implementar búsqueda por handle si es necesario

    return "";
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

bool YoutubeManager::fetchFromAPI(const TrackedChannel& channel, ChannelData& data) {
    std::string url = buildChannelStatsURL(channel.channel_id);

    ESP_LOGI(TAG, "Fetch: %s", channel.display_name.c_str());
    ESP_LOGD(TAG, "URL: %s", url.c_str());

    state_ = YoutubeState::FETCHING;
    core::EventBus::getInstance().publish(core::EventType::API_REQUEST_START);

    http_response_t response{};
    response.status_code = 0;

    esp_http_client_config_t config = {};
    config.url = url.c_str();
    config.event_handler = http_event_handler;
    config.user_data = &response;
    config.timeout_ms = 15000;
    config.buffer_size = 4096;
    config.method = HTTP_METHOD_GET;

    esp_http_client_handle_t client = esp_http_client_init(&config);

    esp_err_t err = esp_http_client_perform(client);
    esp_http_client_cleanup(client);

    if (err != ESP_OK) {
        snprintf(last_error_, sizeof(last_error_), "HTTP error: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "%s", last_error_);
        state_ = YoutubeState::ERROR;
        core::EventBus::getInstance().publish(core::EventType::API_REQUEST_FAILED);
        return false;
    }

    if (response.status_code != 200) {
        snprintf(last_error_, sizeof(last_error_), "HTTP %d", response.status_code);
        ESP_LOGE(TAG, "Error HTTP %d: %s", response.status_code, response.data.c_str());
        state_ = YoutubeState::ERROR;
        core::EventBus::getInstance().publish(core::EventType::API_REQUEST_FAILED);
        return false;
    }

    // Parse JSON
    cJSON* root = cJSON_Parse(response.data.c_str());
    if (!root) {
        snprintf(last_error_, sizeof(last_error_), "JSON parse error");
        ESP_LOGE(TAG, "Error parseando JSON");
        state_ = YoutubeState::ERROR;
        return false;
    }

    // Check for API errors
    cJSON* error = cJSON_GetObjectItem(root, "error");
    if (error) {
        cJSON* message = cJSON_GetObjectItem(error, "message");
        if (message) {
            snprintf(last_error_, sizeof(last_error_), "API Error: %s", message->valuestring);
        } else {
            snprintf(last_error_, sizeof(last_error_), "API Error");
        }
        ESP_LOGE(TAG, "%s", last_error_);
        cJSON_Delete(root);
        state_ = YoutubeState::ERROR;
        return false;
    }

    // Extraer datos del canal
    cJSON* items = cJSON_GetObjectItem(root, "items");
    if (items && cJSON_GetArraySize(items) > 0) {
        cJSON* item = cJSON_GetArrayItem(items, 0);

        // Snippet
        cJSON* snippet = cJSON_GetObjectItem(item, "snippet");
        if (snippet) {
            cJSON* title = cJSON_GetObjectItem(snippet, "title");
            cJSON* custom_url = cJSON_GetObjectItem(snippet, "customUrl");
            cJSON* thumb = cJSON_GetObjectItem(snippet, "thumbnails");

            if (title) data.title = title->valuestring;
            if (custom_url) data.custom_url = custom_url->valuestring;

            // Thumbnail (usar medium)
            if (thumb) {
                cJSON* medium = cJSON_GetObjectItem(thumb, "medium");
                if (medium) {
                    cJSON* url_obj = cJSON_GetObjectItem(medium, "url");
                    if (url_obj) data.thumbnail_url = url_obj->valuestring;
                }
            }
        }

        // Statistics
        cJSON* stats = cJSON_GetObjectItem(item, "statistics");
        if (stats) {
            cJSON* subs = cJSON_GetObjectItem(stats, "subscriberCount");
            cJSON* views = cJSON_GetObjectItem(stats, "viewCount");
            cJSON* videos = cJSON_GetObjectItem(stats, "videoCount");

            if (subs) data.subscriber_count = strtoll(subs->valuestring, nullptr, 10);
            if (views) data.view_count = strtoll(views->valuestring, nullptr, 10);
            if (videos) data.video_count = strtoll(videos->valuestring, nullptr, 10);
        }

        // Channel ID
        cJSON* id = cJSON_GetObjectItem(item, "id");
        if (id) data.channel_id = id->valuestring;
    }

    data.timestamp = xTaskGetTickCount() / 1000;

    cJSON_Delete(root);

    // Actualizar cache
    updateCache(channel.channel_id, data);

    state_ = YoutubeState::UPDATED;
    last_error_[0] = '\0';

    core::EventBus::getInstance().publish(core::EventType::YOUTUBE_UPDATED);

    ESP_LOGI(TAG, "YouTube actualizado: %s - %lld subs",
             data.title.c_str(), data.subscriber_count);

    return true;
}

void YoutubeManager::updateCache(const std::string& id, const ChannelData& data) {
    channel_cache_[id] = data;
    cache_timestamps_[id] = xTaskGetTickCount() / 1000;
}

bool YoutubeManager::isCacheValid(const std::string& id) const {
    auto it = cache_timestamps_.find(id);
    if (it == cache_timestamps_.end()) return false;

    uint32_t now = xTaskGetTickCount() / 1000;
    return (now - it->second) < refresh_interval_;
}

bool YoutubeManager::loadConfig() {
    // TODO: Cargar desde SD /sd/cardputer/config/youtube.json
    ESP_LOGI(TAG, "Cargando config YouTube desde SD...");

    // Placeholder - canal de ejemplo para testing
    if (channels_.empty()) {
        // Ejemplo: canal genérico (requiere API key válida)
    }

    return true;
}

bool YoutubeManager::saveConfig() {
    // TODO: Guardar en SD /sd/cardputer/config/youtube.json
    ESP_LOGI(TAG, "Guardando config YouTube en SD...");
    return true;
}

} // namespace youtube
