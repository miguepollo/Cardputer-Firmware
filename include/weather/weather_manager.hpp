/*
 * Cardputer ADV - Weather Manager
 * Cliente OpenWeatherMap API con cache RAM
 */

#ifndef WEATHER_MANAGER_HPP
#define WEATHER_MANAGER_HPP

#include <string>
#include <vector>
#include <map>
#include "core/event_bus.hpp"

namespace weather {

// Información del clima actual
struct WeatherData {
    std::string location_name;
    std::string description;
    float temperature;      // Celsius
    float feels_like;       // Celsius
    float humidity;         // %
    float wind_speed;       // m/s
    int weather_code;       // Código OWM
    uint64_t timestamp;     // Unix timestamp

    bool is_valid() const { return timestamp > 0; }
};

// Pronóstico para una ubicación
struct ForecastData {
    std::vector<WeatherData> hourly;   // Próximas 24h
    std::vector<WeatherData> daily;    // Próximos 7 días
};

// Configuración de ubicación
struct LocationConfig {
    std::string name;          // Nombre para mostrar
    float latitude;
    float longitude;
    std::string api_key;       // OWM API key
};

// Estados del Weather Manager
enum class WeatherState : uint8_t {
    IDLE,
    FETCHING,
    UPDATED,
    ERROR,
    OFFLINE
};

// Singleton Weather Manager
class WeatherManager {
public:
    static WeatherManager& getInstance() {
        static WeatherManager instance;
        return instance;
    }

    // No copiable
    WeatherManager(const WeatherManager&) = delete;
    WeatherManager& operator=(const WeatherManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Gestión de ubicaciones
    bool addLocation(const std::string& name, float lat, float lon);
    bool removeLocation(const std::string& name);
    const std::vector<LocationConfig>& getLocations() const { return locations_; }
    size_t getLocationCount() const { return locations_.size(); }
    LocationConfig* getLocation(const std::string& name);

    // API Key
    void setApiKey(const std::string& key) { api_key_ = key; }
    const std::string& getApiKey() const { return api_key_; }

    // Fetch de datos
    bool fetchCurrentWeather(const std::string& location_name);
    bool fetchAllLocations();
    void refresh();

    // Datos actuales (cache RAM)
    const WeatherData* getCurrentWeather(const std::string& location_name);
    const WeatherData* getCurrentWeather(size_t index);
    const ForecastData* getForecast(const std::string& location_name);

    // Estado
    WeatherState getState() const { return state_; }
    bool isFetching() const { return state_ == WeatherState::FETCHING; }
    const char* getLastError() const { return last_error_; }

    // Configuración
    void setAutoRefresh(bool enabled) { auto_refresh_ = enabled; }
    bool getAutoRefresh() const { return auto_refresh_; }
    void setRefreshInterval(uint32_t seconds) { refresh_interval_ = seconds; }

    // Update loop
    void update();

private:
    WeatherManager() = default;
    ~WeatherManager() = default;

    // HTTP requests
    bool fetchFromAPI(const LocationConfig& location, WeatherData& data);
    std::string buildCurrentWeatherURL(const LocationConfig& loc);
    std::string buildForecastURL(const LocationConfig& loc);

    // Cache
    void updateCache(const std::string& name, const WeatherData& data);
    bool isCacheValid(const std::string& name) const;

    // Configuración
    bool loadConfig();
    bool saveConfig();

    // Estado
    WeatherState state_ = WeatherState::IDLE;
    char last_error_[128] = {0};
    bool initialized_ = false;

    // API
    std::string api_key_;
    constexpr static char DEFAULT_BASE_URL[] = "api.openweathermap.org";
    constexpr static char CURRENT_ENDPOINT[] = "/data/2.5/weather";
    constexpr static char FORECAST_ENDPOINT[] = "/data/2.5/forecast";

    // Ubicaciones y cache
    std::vector<LocationConfig> locations_;
    std::map<std::string, WeatherData> weather_cache_;
    std::map<std::string, ForecastData> forecast_cache_;
    std::map<std::string, uint64_t> cache_timestamps_;

    // Auto-refresh
    bool auto_refresh_ = true;
    uint32_t refresh_interval_ = 600;  // 10 minutos
    uint32_t last_refresh_ = 0;
};

} // namespace weather

#endif // WEATHER_MANAGER_HPP
