/*
 * Cardputer ADV - UI Manager Implementation
 * Renderizado visual con TFT_eSPI
 */

#include "ui/ui_manager.hpp"
#include "wifi/wifi_manager.hpp"
#include "dashboard/dashboard_manager.hpp"
#include "esp_log.h"
#include <cstring>

static const char* TAG = "UIManager";

// Forward declarations de menús principales
extern void createMainMenu(ui::MenuBuilder& builder);
extern void createWifiMenu(ui::MenuBuilder& builder);
extern void createDashboardMenu(ui::MenuBuilder& builder);
extern void createFilesMenu(ui::MenuBuilder& builder);
extern void createIRMenu(ui::MenuBuilder& builder);
extern void createSecurityMenu(ui::MenuBuilder& builder);
extern void createSettingsMenu(ui::MenuBuilder& builder);

namespace ui {

// Iconos 1-bit (16x16)
static const uint8_t icon_wifi[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x00, 0x80, 0x00, 0x80, 0x00, 0x80, 0x00, 0x80, 0x00, 0x80, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x00, 0x80, 0x01, 0x00, 0x01, 0x00, 0x01, 0x80, 0x01, 0xC0, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xC0, 0x00, 0x20, 0x00, 0x20, 0x00, 0x20, 0x00, 0x20, 0x00, 0xE0, 0x00, 0x00, 0x00,
};

static const uint8_t icon_weather[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0xE0, 0x00, 0x70, 0x00, 0x38, 0x00, 0x1C, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x00, 0x00,
};

static const uint8_t icon_youtube[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0x00, 0x00,
    0x00, 0x00, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0x00, 0x00,
    0x00, 0x00, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0xFC, 0x1F, 0x00, 0x00,
};

static const uint8_t icon_dashboard[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0x00, 0x00,
    0x00, 0x00, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0x00, 0x00,
    0x00, 0x00, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0xF0, 0x0F, 0x00, 0x00,
};

static const uint8_t icon_files[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xFE, 0x00, 0xFE, 0x00, 0x02, 0x00, 0x02, 0x00, 0x02, 0x00, 0xFE, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xFE, 0x00, 0x02, 0x00, 0x02, 0x00, 0x02, 0x00, 0x02, 0x00, 0xFE, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xFE, 0x00, 0x02, 0x00, 0x02, 0x00, 0x02, 0x00, 0x02, 0x00, 0xFE, 0x00, 0x00, 0x00,
};

static const uint8_t icon_settings[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0xE0, 0x00, 0x60, 0x00, 0xE0, 0x00, 0x80, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static const uint8_t icon_chevron_right[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x07, 0xC0, 0x03, 0xE0, 0x01, 0x80, 0x07, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

void UIManager::init() {
    ESP_LOGI(TAG, "Iniciando UI Manager...");

    initDisplay();
    initInput();
    registerEventCallbacks();

    // Crear menú principal
    static MenuBuilder main_builder;
    createMainMenu(main_builder);
    size_t main_count;
    static auto main_items = main_builder.build(main_count);
    pushMenu(main_items, main_count, "Cardputer");

    ESP_LOGI(TAG, "UI Manager iniciado");
}

void UIManager::initDisplay() {
    display_driver_ = &DisplayDriver::getInstance();
    display_driver_->init();
    display_driver_->clear(colors::BACKGROUND);
}

void UIManager::initInput() {
    ESP_LOGI(TAG, "Input: inicializando teclado...");

    // TODO: Configurar interrupciones GPIO para botones
    // Por ahora, el input se maneja vía serial para testing
}

void UIManager::registerEventCallbacks() {
    // Suscribirse a eventos WiFi
    wifi_event_sub_ = core::EventBus::getInstance().subscribe(
        core::EventType::WIFI_CONNECTED,
        [this](const core::EventData& e) {
            setSystemStatus(SystemStatus::ONLINE);
        }
    );

    wifi_event_sub_ = core::EventBus::getInstance().subscribe(
        core::EventType::WIFI_DISCONNECTED,
        [this](const core::EventData& e) {
            setSystemStatus(SystemStatus::OFFLINE);
        }
    );

    // Suscribirse a eventos de batería
    battery_event_sub_ = core::EventBus::getInstance().subscribe(
        core::EventType::BATTERY_LEVEL_CHANGED,
        [this](const core::EventData& e) {
            if (auto data = e.getDataAs<core::events::BatteryEventData>()) {
                battery_level_ = data->percentage;
                battery_charging_ = data->voltage > 4.0f;
                if (battery_level_ < 20.0f) {
                    setSystemStatus(SystemStatus::BATTERY_LOW);
                }
            }
        }
    );

    // Suscribirse a errores del sistema
    error_event_sub_ = core::EventBus::getInstance().subscribe(
        core::EventType::SYSTEM_ERROR,
        [this](const core::EventData& e) {
            setSystemStatus(SystemStatus::ERROR);
        }
    );
}

void UIManager::update() {
    // Limitar a TARGET_FPS
    uint32_t now = millis();
    if (now - last_frame_time_ < FRAME_TIME_MS) {
        return;
    }
    last_frame_time_ = now;

    // Procesar eventos del Event Bus
    core::EventBus::getInstance().processEvents();

    // Renderizar frame actual
    render();

    // Check message timeout
    if (showing_message_ && millis() > message_timeout_) {
        clearMessage();
    }
}

void UIManager::deinit() {
    if (display_driver_) {
        display_driver_->off();
    }
}

void UIManager::showScreen(Screen screen) {
    current_screen_ = screen;

    // Limpiar pantalla al cambiar
    display_driver_->clear(colors::BACKGROUND);
}

void UIManager::pushMenu(MenuItem* items, size_t count, const char* title) {
    MenuState state;
    state.items = items;
    state.count = count;
    state.selected_index = 0;
    state.scroll_offset = 0;
    if (title) state.title = title;

    menu_stack_.push_back(state);
    current_menu_ = &menu_stack_.back();
    current_screen_ = Screen::MENU;
}

void UIManager::popMenu() {
    if (menu_stack_.size() > 1) {
        menu_stack_.pop_back();
        current_menu_ = &menu_stack_.back();
    } else {
        ESP_LOGD(TAG, "Intentando pop del menú root");
    }
}

void UIManager::navigateUp() {
    if (!current_menu_) return;

    if (current_menu_->selected_index > 0) {
        current_menu_->selected_index--;
        if (current_menu_->selected_index < current_menu_->scroll_offset) {
            current_menu_->scroll_offset = current_menu_->selected_index;
        }
    }
}

void UIManager::navigateDown() {
    if (!current_menu_) return;

    if (current_menu_->selected_index < current_menu_->count - 1) {
        current_menu_->selected_index++;
        constexpr int visible_items = VISIBLE_ITEMS;
        if (current_menu_->selected_index >= current_menu_->scroll_offset + visible_items) {
            current_menu_->scroll_offset = current_menu_->selected_index - visible_items + 1;
        }
    }
}

void UIManager::selectCurrent() {
    if (!current_menu_) return;

    auto& item = current_menu_->items[current_menu_->selected_index];
    if (item.enabled && item.action) {
        item.action();
    }
}

void UIManager::back() {
    if (showing_message_) {
        clearMessage();
        return;
    }

    if (current_screen_ == Screen::MENU && menu_stack_.size() > 1) {
        popMenu();
    } else if (current_screen_ != Screen::MENU) {
        showScreen(Screen::MENU);
    }
}

void UIManager::handleKeyPress(int key) {
    switch (key) {
        case 0: // UP
            navigateUp();
            break;
        case 1: // DOWN
            navigateDown();
            break;
        case 2: // OK
            selectCurrent();
            break;
        case 3: // BACK
            back();
            break;
    }
}

void UIManager::handleKeyRelease(int key) {
    // Para hold/long-press si es necesario
}

void UIManager::render() {
    if (!display_driver_) return;

    switch (current_screen_) {
        case Screen::MENU:
            renderMenu();
            break;
        case Screen::DASHBOARD:
            renderDashboard();
            break;
        case Screen::MESSAGE_BOX:
            renderMessageBox(message_title_, message_text_, message_is_error_);
            break;
        default:
            break;
    }

    // Siempre renderizar indicadores de estado
    renderStatusIndicators();
}

void UIManager::renderStatusIndicators() {
    auto& d = *display_driver_;

    // Barra de estado superior
    d.fillRect(0, 0, d.width(), STATUS_HEIGHT, colors::DARK_GRAY);

    // Status dot (arriba a la derecha)
    bool online = (system_status_ == SystemStatus::ONLINE);
    bool error = (system_status_ == SystemStatus::ERROR);
    d.drawStatusDot(d.width() - 8, 6, online, error);

    // Battery (arriba a la izquierda)
    d.drawBattery(4, 1, battery_level_, battery_charging_);

    // Title en el centro
    d.setFont(FontSize::SMALL);
    d.setTextColor(colors::WHITE);
    if (current_menu_) {
        d.drawCentreString(current_menu_->title.c_str(), d.width() / 2, 2);
    }
}

void UIManager::renderMenu() {
    auto& d = *display_driver_;

    int y = STATUS_HEIGHT + 2;
    const int item_h = MENU_ITEM_HEIGHT;

    for (size_t i = current_menu_->scroll_offset;
         i < current_menu_->count && i < current_menu_->scroll_offset + VISIBLE_ITEMS;
         i++) {

        const auto& item = current_menu_->items[i];
        bool selected = (i == current_menu_->selected_index);

        // Background del item
        if (selected) {
            d.fillRect(0, y, d.width(), item_h, colors::SELECTED);
        }

        // Icono
        int icon_x = 4;
        int icon_y = y + (item_h - 12) / 2;
        drawIcon(item.icon, icon_x, icon_y, 12, selected);

        // Texto
        d.setFont(FontSize::SMALL);
        d.setTextColor(selected ? colors::BACKGROUND : colors::TEXT);
        d.drawString(item.label.c_str(), 20, y + 2);

        // Chevron si tiene submenu
        if (item.submenu) {
            d.drawIcon1Bit(icon_chevron_right, d.width() - 14, y + (item_h - 8) / 2,
                           8, selected ? colors::BACKGROUND : colors::TEXT_DIM);
        }

        y += item_h;
    }

    // Scroll indicator si hay más items
    if (current_menu_->count > VISIBLE_ITEMS) {
        int scroll_h = (VISIBLE_ITEMS * item_h * VISIBLE_ITEMS) / current_menu_->count;
        int scroll_y = STATUS_HEIGHT + 2 +
            (current_menu_->scroll_offset * (VISIBLE_ITEMS * item_h - scroll_h)) /
            (current_menu_->count - VISIBLE_ITEMS);
        d.fillRect(d.width() - 3, scroll_y, 2, scroll_h, colors::ACCENT);
    }
}

void UIManager::renderDashboard() {
    auto* dash = dashboard::DashboardManager::getInstance();
    dash->render();
}

void UIManager::renderMessageBox(const char* title, const char* message, bool error) {
    auto& d = *display_driver_;

    // Semi-transparent overlay
    // (TFT_eSPI no soporta alpha directo, usar color sólido)
    d.fillRect(0, 0, d.width(), d.height(), colors::BACKGROUND);

    // Box
    const int box_w = d.width() - 20;
    const int box_h = d.height() / 2;
    const int box_x = 10;
    const int box_y = (d.height() - box_h) / 2;

    d.fillRoundRect(box_x, box_y, box_w, box_h, 8,
                    error ? colors::RED : colors::PRIMARY);
    d.drawRoundRect(box_x, box_y, box_w, box_h, 8, colors::WHITE);

    // Title
    d.setFont(FontSize::MEDIUM);
    d.setTextColor(colors::WHITE);
    d.drawCentreString(title, d.width() / 2, box_y + 10);

    // Message
    d.setFont(FontSize::SMALL);
    d.drawCentreString(message, d.width() / 2, box_y + 40);

    // OK prompt
    d.setTextColor(colors::TEXT_DIM);
    d.drawCentreString("Press OK", d.width() / 2, box_y + box_h - 20);
}

void UIManager::setSystemStatus(SystemStatus status, const char* error_msg) {
    system_status_ = status;
    if (error_msg) {
        strncpy(error_message_, error_msg, sizeof(error_message_) - 1);
    }
}

void UIManager::showMessage(const char* title, const char* message, bool error) {
    showing_message_ = true;
    strncpy(message_title_, title, sizeof(message_title_) - 1);
    strncpy(message_text_, message, sizeof(message_text_) - 1);
    message_is_error_ = error;
    message_timeout_ = millis() + 3000; // 3 segundos
}

void UIManager::clearMessage() {
    showing_message_ = false;
    message_title_[0] = '\0';
    message_text_[0] = '\0';
}

void UIManager::drawIcon(IconType type, int x, int y, int size, bool inverted) {
    const uint8_t* bitmap = nullptr;
    uint16_t fg = inverted ? colors::BACKGROUND : colors::TEXT;
    uint16_t bg = inverted ? colors::TEXT : colors::BACKGROUND;

    switch (type) {
        case IconType::WIFI:
        case IconType::WIFI_CONNECTED:
            bitmap = icon_wifi;
            if (type == IconType::WIFI_CONNECTED) fg = colors::PRIMARY;
            break;
        case IconType::WIFI_OFFLINE:
            bitmap = icon_wifi;
            fg = colors::RED;
            break;
        case IconType::WEATHER:
            bitmap = icon_weather;
            fg = colors::CYAN;
            break;
        case IconType::YOUTUBE:
            bitmap = icon_youtube;
            fg = colors::RED;
            break;
        case IconType::DASHBOARD:
            bitmap = icon_dashboard;
            break;
        case IconType::FILES:
            bitmap = icon_files;
            break;
        case IconType::SETTINGS:
            bitmap = icon_settings;
            break;
        case IconType::CHEVRON_RIGHT:
            bitmap = icon_chevron_right;
            break;
        default:
            // Si no hay bitmap definido, dibujar un placeholder
            display_driver_->fillRect(x, y, size, size, inverted ? colors::TEXT : colors::BACKGROUND);
            return;
    }

    if (bitmap) {
        display_driver_->drawIcon1Bit(bitmap, x, y, 16, 16, fg, bg);
    }
}

} // namespace ui

// MenuBuilder implementation
ui::MenuBuilder& ui::MenuBuilder::addItem(const char* label, IconType icon, std::function<void()> action) {
    items_.emplace_back(label, icon, action);
    return *this;
}

ui::MenuBuilder& ui::MenuBuilder::addSubmenu(const char* label, IconType icon, MenuBuilder& submenu) {
    size_t count;
    auto* sub_items = submenu.build(count);
    items_.emplace_back(label, icon, [this, sub_items, count]() {
        ui::UIManager::getInstance().pushMenu(sub_items, count, label);
    });
    items_.back().submenu = sub_items;
    items_.back().submenu_size = count;
    return *this;
}

ui::MenuItem* ui::MenuBuilder::build(size_t& count) {
    count = items_.size();
    auto* arr = new MenuItem[count];
    std::copy(items_.begin(), items_.end(), arr);
    return arr;
}
