/*
 * Cardputer ADV - YouTube Manager
 * Cliente YouTube Data API v3 con cache RAM
 */

#ifndef YOUTUBE_MANAGER_HPP
#define YOUTUBE_MANAGER_HPP

#include <string>
#include <vector>
#include <map>
#include "core/event_bus.hpp"

namespace youtube {

// Información de un canal
struct ChannelData {
    std::string channel_id;
    std::string title;
    std::string custom_url;
    std::string thumbnail_url;

    // Estadísticas
    int64_t subscriber_count;
    int64_t video_count;
    int64_t view_count;

    // Último vídeo
    std::string latest_video_id;
    std::string latest_video_title;
    std::string latest_video_thumbnail;
    int64_t latest_video_views;
    uint64_t latest_video_published;  // Unix timestamp

    bool is_valid() const { return !channel_id.empty(); }
};

// Configuración de canal para seguimiento
struct TrackedChannel {
    std::string channel_id;      // ID del canal (UC...)
    std::string display_name;    // Nombre personalizado o del canal
};

// Estados del YouTube Manager
enum class YoutubeState : uint8_t {
    IDLE,
    FETCHING,
    UPDATED,
    ERROR,
    OFFLINE
};

// Singleton YouTube Manager
class YoutubeManager {
public:
    static YoutubeManager& getInstance() {
        static YoutubeManager instance;
        return instance;
    }

    // No copiable
    YoutubeManager(const YoutubeManager&) = delete;
    YoutubeManager& operator=(const YoutubeManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Gestión de canales
    bool addChannel(const std::string& channel_id, const std::string& display_name = "");
    bool addChannelByURL(const std::string& url, const std::string& display_name = "");
    bool removeChannel(const std::string& channel_id);
    const std::vector<TrackedChannel>& getTrackedChannels() const { return channels_; }
    size_t getChannelCount() const { return channels_.size(); }

    // API Key
    void setApiKey(const std::string& key) { api_key_ = key; }
    const std::string& getApiKey() const { return api_key_; }

    // Fetch de datos
    bool fetchChannel(const std::string& channel_id);
    bool fetchAllChannels();
    void refresh();

    // Datos actuales (cache RAM)
    const ChannelData* getChannelData(const std::string& channel_id);
    const ChannelData* getChannelData(size_t index);

    // Estado
    YoutubeState getState() const { return state_; }
    bool isFetching() const { return state_ == YoutubeState::FETCHING; }
    const char* getLastError() const { return last_error_; }

    // Configuración
    void setAutoRefresh(bool enabled) { auto_refresh_ = enabled; }
    bool getAutoRefresh() const { return auto_refresh_; }
    void setRefreshInterval(uint32_t seconds) { refresh_interval_ = seconds; }

    // Update loop
    void update();

private:
    YoutubeManager() = default;
    ~YoutubeManager() = default;

    // HTTP requests
    bool fetchFromAPI(const TrackedChannel& channel, ChannelData& data);
    std::string buildChannelStatsURL(const std::string& channel_id);
    std::string buildSearchURL(const std::string& query);

    // Parsear channel ID de URL
    std::string extractChannelIdFromURL(const std::string& url);

    // Cache
    void updateCache(const std::string& id, const ChannelData& data);
    bool isCacheValid(const std::string& id) const;

    // Configuración
    bool loadConfig();
    bool saveConfig();

    // Estado
    YoutubeState state_ = YoutubeState::IDLE;
    char last_error_[128] = {0};
    bool initialized_ = false;

    // API
    std::string api_key_;
    constexpr static char YOUTUBE_API_HOST[] = "www.googleapis.com";
    constexpr static char CHANNELS_ENDPOINT[] = "/youtube/v3/channels";
    constexpr static char SEARCH_ENDPOINT[] = "/youtube/v3/search";

    // Canales y cache
    std::vector<TrackedChannel> channels_;
    std::map<std::string, ChannelData> channel_cache_;
    std::map<std::string, uint64_t> cache_timestamps_;

    // Auto-refresh
    bool auto_refresh_ = true;
    uint32_t refresh_interval_ = 1800;  // 30 minutos
    uint32_t last_refresh_ = 0;
};

} // namespace youtube

#endif // YOUTUBE_MANAGER_HPP
