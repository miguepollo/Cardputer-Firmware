/*
 * Cardputer ADV - UI Manager
 * Sistema de renderizado y manejo de menús con TFT_eSPI
 */

#ifndef UI_MANAGER_HPP
#define UI_MANAGER_HPP

#include <vector>
#include <string>
#include <functional>
#include "core/event_bus.hpp"
#include "cardputer_config.hpp"
#include "display_driver.hpp"

namespace ui {

// Tipos de iconos (fallback 1-bit)
enum class IconType : uint8_t {
    NONE = 0,
    WIFI,
    WIFI_CONNECTED,
    WIFI_OFFLINE,
    WEATHER,
    YOUTUBE,
    DASHBOARD,
    FILES,
    IR_REMOTE,
    FLASHLIGHT,
    SETTINGS,
    SECURITY,
    BATTERY,
    ERROR,
    SUCCESS,
    CLOCK,
    CHEVRON_RIGHT,
    CHEVRON_LEFT,
    BACK,
    OK,
    INFO,
    MAX
};

// Estados del sistema para indicadores
enum class SystemStatus : uint8_t {
    ONLINE,
    OFFLINE,
    ERROR,
    BATTERY_LOW
};

// Item de menú
struct MenuItem {
    std::string label;
    IconType icon;
    std::function<void()> action;
    bool enabled = true;
    MenuItem* submenu = nullptr;
    size_t submenu_size = 0;

    MenuItem(const char* l, IconType i, std::function<void()> a)
        : label(l), icon(i), action(a), enabled(true), submenu(nullptr), submenu_size= 0) {}
};

// Pantallas de la aplicación
enum class Screen : uint8_t {
    MENU,
    DASHBOARD,
    WIFI_SCAN,
    WIFI_CONNECTING,
    FILE_BROWSER,
    IR_MODES,
    SETTINGS,
    MESSAGE_BOX
};

// Clase UI Manager (Singleton)
class UIManager {
public:
    static UIManager& getInstance() {
        static UIManager instance;
        return instance;
    }

    // No copiable
    UIManager(const UIManager&) = delete;
    UIManager& operator=(const UIManager&) = delete;

    void init();
    void update();
    void deinit();

    // Navegación de menús
    void showScreen(Screen screen);
    void pushMenu(MenuItem* items, size_t count, const char* title = nullptr);
    void popMenu();
    void navigateUp();
    void navigateDown();
    void selectCurrent();
    void back();

    // Renderizado
    void render();
    void renderStatusIndicators();
    void renderMenu();
    void renderDashboard();
    void renderMessageBox(const char* title, const char* message, bool error = false);

    // Input handling
    void handleKeyPress(int key);
    void handleKeyRelease(int key);

    // Estado del sistema
    void setSystemStatus(SystemStatus status, const char* error_msg = nullptr);

    // Mensajes
    void showMessage(const char* title, const char* message, bool error = false);
    void clearMessage();

    // Display driver access
    DisplayDriver& display() { return *display_driver_; }

private:
    UIManager() = default;
    ~UIManager() = default;

    void initDisplay();
    void initInput();
    void registerEventCallbacks();

    // Iconos 1-bit fallback (procedurales)
    void drawIcon(IconType type, int x, int y, int size, bool inverted = false);
    void drawBitmapIcon(const uint8_t* bitmap, int x, int y, int w, int h);

    // Layout constants
    constexpr static int STATUS_HEIGHT = 12;
    constexpr static int MENU_ITEM_HEIGHT = 20;
    constexpr static int VISIBLE_ITEMS = 5;

    // Menú actual
    struct MenuState {
        MenuItem* items;
        size_t count;
        size_t selected_index;
        size_t scroll_offset;
        std::string title;
    };
    std::vector<MenuState> menu_stack_;
    MenuState* current_menu_ = nullptr;

    // Pantalla actual
    Screen current_screen_ = Screen::MENU;

    // Estado del sistema
    SystemStatus system_status_ = SystemStatus::ONLINE;
    char error_message_[128] = {0};

    // Message box
    bool showing_message_ = false;
    char message_title_[64] = {0};
    char message_text_[128] = {0};
    bool message_is_error_ = false;
    uint32_t message_timeout_ = 0;

    // Status indicators
    float battery_level_ = 100.0f;
    bool battery_charging_ = false;

    // Display driver
    DisplayDriver* display_driver_ = nullptr;

    // Event subscriptions
    size_t wifi_event_sub_ = 0;
    size_t battery_event_sub_ = 0;
    size_t error_event_sub_ = 0;

    // Frame timing
    uint32_t last_frame_time_ = 0;
    constexpr static uint32_t TARGET_FPS = 30;
    constexpr static uint32_t FRAME_TIME_MS = 1000 / TARGET_FPS;
};

// Helper para crear menús
class MenuBuilder {
public:
    MenuBuilder& addItem(const char* label, IconType icon, std::function<void()> action);
    MenuBuilder& addSubmenu(const char* label, IconType icon, MenuBuilder& submenu);
    MenuItem* build(size_t& count);

private:
    std::vector<MenuItem> items_;
};

} // namespace ui

#endif // UI_MANAGER_HPP
