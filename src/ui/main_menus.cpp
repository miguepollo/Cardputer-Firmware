/*
 * Cardputer ADV - Main Menus Definition
 * Define la estructura de menús de la aplicación
 */

#include "ui/ui_manager.hpp"
#include "wifi/wifi_manager.hpp"
#include <cstring>

// Forward declarations de submenús
static void createWifiSettingsMenu(ui::MenuBuilder& builder);
static void createWeatherSettingsMenu(ui::MenuBuilder& builder);
static void createYouTubeSettingsMenu(ui::MenuBuilder& builder);
static void createDashboardSettingsMenu(ui::MenuBuilder& builder);

// ========== MENÚ PRINCIPAL ==========
void createMainMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Dashboard", ui::IconType::DASHBOARD, []() {
            ui::UIManager::getInstance().showScreen(ui::Screen::DASHBOARD);
        })
        .addItem("WiFi", ui::IconType::WIFI, []() {
            ui::MenuBuilder submenu;
            createWifiMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "WiFi");
        })
        .addItem("Tiempo", ui::IconType::WEATHER, []() {
            ui::MenuBuilder submenu;
            createWeatherSettingsMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Tiempo");
        })
        .addItem("YouTube", ui::IconType::YOUTUBE, []() {
            ui::MenuBuilder submenu;
            createYouTubeSettingsMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "YouTube");
        })
        .addItem("Control IR", ui::IconType::IR_REMOTE, []() {
            ui::MenuBuilder submenu;
            createIRMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Control IR");
        })
        .addItem("Archivos", ui::IconType::FILES, []() {
            ui::UIManager::getInstance().showScreen(ui::Screen::FILE_BROWSER);
        })
        .addItem("Seguridad", ui::IconType::SECURITY, []() {
            ui::MenuBuilder submenu;
            createSecurityMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Seguridad");
        })
        .addItem("Utilidades", ui::IconType::FLASHLIGHT, []() {
            ui::MenuBuilder submenu;
            submenu
                .addItem("Linterna", ui::IconType::FLASHLIGHT, []() {
                    // TODO: Toggle linterna
                    ui::UIManager::getInstance().showMessage("Info", "Linterna toggled");
                })
                .addItem("Format SD", ui::IconType::SETTINGS, []() {
                    // TODO: Confirmar y formatear
                    ui::UIManager::getInstance().showMessage("Info", "Formato SD (TODO)");
                });
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Utilidades");
        })
        .addItem("Ajustes", ui::IconType::SETTINGS, []() {
            ui::MenuBuilder submenu;
            createSettingsMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Ajustes");
        });
}

// ========== MENÚ WIFI ==========
void createWifiMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Escanear redes", ui::IconType::WIFI, []() {
            auto* wifi = wifi::WifiManager::getInstance();
            wifi->startScan();
            ui::UIManager::getInstance().showScreen(ui::Screen::WIFI_SCAN);
        })
        .addItem("Conectar a...", ui::IconType::WIFI_CONNECTED, []() {
            // TODO: Mostrar lista de redes guardadas
            ui::UIManager::getInstance().showMessage("Info", "Redes guardadas (TODO)");
        })
        .addItem("Estado conexión", ui::IconType::WIFI, []() {
            auto* wifi = wifi::WifiManager::getInstance();
            if (wifi->isConnected()) {
                char msg[64];
                snprintf(msg, sizeof(msg), "Conectado a %s", wifi->getSSID());
                ui::UIManager::getInstance().showMessage("WiFi", msg);
            } else {
                ui::UIManager::getInstance().showMessage("WiFi", "No conectado", true);
            }
        })
        .addItem("Olvidar red actual", ui::IconType::WIFI_OFFLINE, []() {
            auto* wifi = wifi::WifiManager::getInstance();
            wifi->disconnect();
            wifi->clearSavedNetwork();
            ui::UIManager::getInstance().showMessage("WiFi", "Red olvidada");
        });
}

// ========== MENÚ TIEMPO ==========
void createWeatherSettingsMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Agregar ubicación", ui::IconType::WEATHER, []() {
            ui::UIManager::getInstance().showMessage("Tiempo", "Agregar ubicación (TODO)");
        })
        .addItem("Ver ubicaciones", ui::IconType::WEATHER, []() {
            ui::UIManager::getInstance().showMessage("Tiempo", "Ubicaciones (TODO)");
        })
        .addItem("Actualizar ahora", ui::IconType::WEATHER, []() {
            // TODO: Forzar refresh
            ui::UIManager::getInstance().showMessage("Tiempo", "Actualizando...");
        })
        .addItem("Configurar API Key", ui::IconType::SETTINGS, []() {
            ui::UIManager::getInstance().showMessage("Tiempo", "API Key (TODO)");
        });
}

// ========== MENÚ YOUTUBE ==========
void createYouTubeSettingsMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Agregar canal", ui::IconType::YOUTUBE, []() {
            ui::UIManager::getInstance().showMessage("YouTube", "Agregar canal (TODO)");
        })
        .addItem("Ver canales", ui::IconType::YOUTUBE, []() {
            ui::UIManager::getInstance().showMessage("YouTube", "Canales (TODO)");
        })
        .addItem("Actualizar ahora", ui::IconType::YOUTUBE, []() {
            ui::UIManager::getInstance().showMessage("YouTube", "Actualizando...");
        })
        .addItem("Configurar API Key", ui::IconType::SETTINGS, []() {
            ui::UIManager::getInstance().showMessage("YouTube", "API Key (TODO)");
        });
}

// ========== MENÚ DASHBOARD ==========
void createDashboardMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Ver Dashboard", ui::IconType::DASHBOARD, []() {
            ui::UIManager::getInstance().showScreen(ui::Screen::DASHBOARD);
        })
        .addItem("Editar widgets", ui::IconType::SETTINGS, []() {
            ui::UIManager::getInstance().showMessage("Dashboard", "Editar (TODO)");
        })
        .addItem("Agregar dashboard", ui::IconType::DASHBOARD, []() {
            ui::UIManager::getInstance().showMessage("Dashboard", "Nuevo (TODO)");
        })
        .addItem("Configurar transiciones", ui::IconType::SETTINGS, []() {
            ui::MenuBuilder submenu;
            submenu
                .addItem("Slide", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Transición", "Slide activado");
                })
                .addItem("Fade", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Transición", "Fade activado");
                })
                .addItem("Cut", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Transición", "Cut activado");
                });
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Transiciones");
        });
}

// ========== MENÚ ARCHIVOS ==========
void createFilesMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Navegar archivos", ui::IconType::FILES, []() {
            ui::UIManager::getInstance().showScreen(ui::Screen::FILE_BROWSER);
        })
        .addItem("Nuevo archivo", ui::IconType::FILES, []() {
            ui::UIManager::getInstance().showMessage("Archivos", "Nuevo (TODO)");
        })
        .addItem("Nuevo directorio", ui::IconType::FILES, []() {
            ui::UIManager::getInstance().showMessage("Archivos", "Nuevo dir (TODO)");
        });
}

// ========== MENÚ IR ==========
void createIRMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Modo POCO", ui::IconType::IR_REMOTE, []() {
            ui::UIManager::getInstance().showMessage("IR", "POCO mode (TODO)");
        })
        .addItem("Learning mode", ui::IconType::IR_REMOTE, []() {
            ui::UIManager::getInstance().showMessage("IR", "Learning mode (TODO)");
        })
        .addItem("Capturar código", ui::IconType::IR_REMOTE, []() {
            ui::UIManager::getInstance().showMessage("IR", "Capturar (TODO)");
        })
        .addItem("Ver códigos guardados", ui::IconType::IR_REMOTE, []() {
            ui::UIManager::getInstance().showMessage("IR", "Códigos (TODO)");
        });
}

// ========== MENÚ SEGURIDAD ==========
void createSecurityMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Beacon Spam", ui::IconType::SECURITY, []() {
            ui::UIManager::getInstance().showMessage("Seguridad", "Beacon Spam (TODO)");
        })
        .addItem("Prueba contraseñas", ui::IconType::SECURITY, []() {
            ui::UIManager::getInstance().showMessage("Seguridad", "Password test (TODO)");
        })
        .addItem("Ver wordlists", ui::IconType::SECURITY, []() {
            ui::UIManager::getInstance().showMessage("Seguridad", "Wordlists (TODO)");
        })
        .addItem("Info legal", ui::IconType::INFO, []() {
            ui::UIManager::getInstance().showMessage("Legal",
                "Uso solo en redes propias o con permiso. CTF/educación.", false);
        });
}

// ========== MENÚ AJUSTES ==========
void createSettingsMenu(ui::MenuBuilder& builder) {
    builder
        .addItem("Dashboard", ui::IconType::DASHBOARD, []() {
            ui::MenuBuilder submenu;
            createDashboardSettingsMenu(submenu);
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Dashboard");
        })
        .addItem("Pantalla", ui::IconType::SETTINGS, []() {
            ui::MenuBuilder submenu;
            submenu
                .addItem("Brillo", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Pantalla", "Brillo (TODO)");
                })
                .addItem("Timeout", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Pantalla", "Timeout (TODO)");
                })
                .addItem("Orientación", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Pantalla", "Orientación (TODO)");
                });
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Pantalla");
        })
        .addItem("Energía", ui::IconType::BATTERY, []() {
            ui::MenuBuilder submenu;
            submenu
                .addItem("Nivel batería", ui::IconType::BATTERY, []() {
                    // TODO: Mostrar nivel real
                    ui::UIManager::getInstance().showMessage("Batería", "Nivel (TODO)");
                })
                .addItem("Sleep settings", ui::IconType::SETTINGS, []() {
                    ui::UIManager::getInstance().showMessage("Energía", "Sleep (TODO)");
                });
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Energía");
        })
        .addItem("Sistema", ui::IconType::SETTINGS, []() {
            ui::MenuBuilder submenu;
            submenu
                .addItem("Info sistema", ui::IconType::INFO, []() {
                    ui::UIManager::getInstance().showMessage("Sistema",
                        "Cardputer ADV Firmware v1.0");
                })
                .addItem("Restart", ui::IconType::SETTINGS, []() {
                    esp_restart();
                })
                .addItem("Factory reset", ui::IconType::ERROR, []() {
                    ui::UIManager::getInstance().showMessage("Ajustes",
                        "Factory reset (TODO)", true);
                });
            size_t count;
            auto* items = submenu.build(count);
            ui::UIManager::getInstance().pushMenu(items, count, "Sistema");
        })
        .addItem("Actualizar firmware", ui::IconType::SETTINGS, []() {
            ui::UIManager::getInstance().showMessage("Ajustes",
                "OTA: Sube .bin vía webserver", false);
        });
}

// ========== WIFI SETTINGS SUBMENU ==========
static void createWifiSettingsMenu(ui::MenuBuilder& builder) {
    createWifiMenu(builder);
}

static void createWeatherSettingsMenu(ui::MenuBuilder& builder) {
    createWeatherSettingsMenu(builder);
}

static void createYouTubeSettingsMenu(ui::MenuBuilder& builder) {
    createYouTubeSettingsMenu(builder);
}

static void createDashboardSettingsMenu(ui::MenuBuilder& builder) {
    createDashboardMenu(builder);
}
