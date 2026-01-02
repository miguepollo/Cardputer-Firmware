# Planificación del Proyecto

## Descripción
Código para la Cardputer ADV

## Funcionalidades Principales

### 1. Configuración WiFi
Guardar contraseña WiFi en micro-SD, intentar buscar WiFi guardada y si no, mostrar configuración (Scan o no WiFi)

### 2. Visualización del Tiempo
Mostrar tiempo con API de OpenWeatherMap

### 3. Búsqueda y Descarga de IR
Funciones como POCO (tener varios de una marca y probar cuál funciona)

### 4. Gestor de Archivos
Crear, ver y borrar archivos

### 5. Datos de YouTube
Mostrar suscriptores, vistas y último vídeo

### 6. Menú con Interfaz Mejorada
Menú bonito con iconos para cada cosa

### 7. Funciones Adicionales
- Beacon Spamming
- Intentar adivinar contraseñas de WiFi
- Linterna
- Borrar o formatear micro-SD

### 8. Dashboard Configurable
Dashboard configurable con datos del tiempo y YouTube. Todo configurable.

## Funcionalidades Extra

### Mejoras del Tiempo (Punto 2)
Poder poner varias ubicaciones del tiempo para poder ver el tiempo en varios sitios

### Mejoras del Dashboard (Punto 8)

#### Extra 1
Hacer varios dashboards que se desplazan manualmente o cada X segundos

#### Extra 2
Poder clicar con las flechitas en los elementos del dashboard para ver más info

#### Extra 3
Que en el dashboard, cuando pongas una tarjeta/elemento del tiempo, puedas seleccionar la ubicación

---

# Especificación Técnica Detallada

## Contexto de Uso
- **Testing de seguridad**: Redes propias y CTF/competiciones
- **Investigación/Educación**: Aprendizaje de protocolos WiFi e IR
- **Hardware**: Cardputer ADV (ESP32-based)

---

## 1. Arquitectura del Sistema

### 1.1 Patrón Arquitectónico
- **Multitarea RTOS**: FreeRTOS para gestión de tareas independientes
- **Feature-based structure**: `/wifi`, `/ir`, `/weather`, `/youtube`, `/ui`, `/files`

### 1.2 Comunicación Entre Tareas
- **Event Bus**: Sistema pub/sub para comunicación UI ↔ Tareas de red
- La UI permanece responsiva incluso durante operaciones bloqueantes (API calls)

### 1.3 Build System
- **PlatformIO** con VSCode
- Framework: ESP-IDF (no Arduino puro por acceso a hardware)

---

## 2. Stack Tecnológico por Capa

### 2.1 UI / Renderizado
- **Híbrido**: Framework gráfico para menús + Drawing manual para dashboard custom
- **Transiciones**: Configurables (slide, fade, cut) por usuario
- **Iconos**:
  - Primer boot: 1-bit bitmap fallback (integrado en firmware)
  - Con internet: Descarga iconos HD a SD y caché

### 2.2 Input de Texto
- **SSID**: Selección desde scan inicial (no escritura manual)
- **Otros campos**: Modal input con máscara para passwords

### 2.3 Persistencia
- **Formato**: JSON por módulo (`wifi.json`, `weather.json`, `youtube.json`, etc.)
- **Credenciales WiFi**: Texto plano en SD (proyecto personal/educativo)

---

## 3. Módulos Específicos

### 3.1 Módulo WiFi
```
/wifi
├── wifi_scanner.cpp      # Escaneo y selección de red
├── wifi_manager.cpp      # Gestión de conexión
├── wifi_config.json      # SSID, password guardados
└── wifi_events.cpp       # Event Bus integration
```

**Flujo**:
1. Boot: leer `wifi_config.json`
2. Si existe: intentar conectar
3. Si falla/no existe: mostrar scan de redes
4. Usuario selecciona → guardar → reconectar

### 3.2 Módulo Weather (OpenWeatherMap)
```
/weather
├── weather_api.cpp       # Cliente HTTP API
├── weather_cache.cpp     # RAM cache (no persistente)
├── weather_config.json   # Ubicaciones configuradas
└── weather_widget.cpp    # UI widget
```

- **Múltiples ubicaciones**: Configurables en `weather_config.json`
- **Cache**: Solo RAM (se pierde al apagar)
- **Offline mode**: Usar última data cacheada + indicador rojo

### 3.3 Módulo YouTube
```
/youtube
├── youtube_api.cpp       # YouTube Data API v3
├── youtube_cache.cpp     # RAM cache
├── youtube_config.json   # Canales configurados
└── youtube_widget.cpp    # UI widget
```

- **API oficial**: YouTube Data API v3 con API key
- **Datos**: Suscriptores, vistas, último vídeo
- **Cache**: Solo RAM

### 3.4 Módulo IR
```
/ir
├── ir_capture.cpp        # Captura de señales
├── ir_decode.cpp         # Decodificador (fallback a raw)
├── ir_database.cpp       # Gestión de códigos en SD
├── ir_transmit.cpp       # Emisión
└── ir_modes/
    ├── poco_mode.cpp     # Prueba secuencial con confirmación manual
    └── learning_mode.cpp # Learning desde mando original
```

- **Storage**: Raw signals (timings) para máxima flexibilidad
- **Modos**:
  - POCO: Probar códigos secuencialmente, usuario confirma "Sí" cuando funciona
  - Learning: Capturar desde mando original
  - Usuario elige el modo

### 3.5 Módulo Security (Testing Autorizado)
```
/security
├── beacon_spam.cpp       # Beacon frames
├── wifi_bruteforce.cpp   # Prueba de passwords
└── wordlists/
    ├── rockyou.txt       # Wordlist estándar (opcional)
    └── defaults.txt      # Contraseñas por defecto de routers
```

**Beacon Spamming**:
- Híbrido: Lista fija + Random generation + Replay de redes escaneadas

**Password Testing**:
- Wordlists: rockyou.txt + router defaults (ambas)
- Solo en redes propias o con permiso explícito

### 3.6 Módulo Dashboard
```
/dashboard
├── dashboard_manager.cpp # Gestión de múltiples dashboards
├── dashboard_config.json # Layouts configurados
├── widgets/
│   ├── weather_widget.cpp
│   ├── youtube_widget.cpp
│   ├── clock_widget.cpp
│   └── custom_widget.cpp
└── transitions/
    ├── slide.cpp
    ├── fade.cpp
    └── cut.cpp
```

- **Widgets**: Weather, YouTube, Clock, Custom
- **Sistema de componentes**: Widgets reutilizables tipo LEGO
- **Desplazamiento**: Manual (flechas) o automático cada X segundos
- **Interacción**: Click en widget para ver más info
- **Weather widget**: Seleccionable por ubicación

### 3.7 Módulo Archivos
```
/files
├── file_manager.cpp      # Explorador visual
├── file_operations.cpp   # CRUD de archivos
└── icons/
    └── file_types.bmp    # Iconos por tipo
```

- **Explorador visual** con iconos por tipo de archivo
- **Operaciones**: Crear, ver, borrar

### 3.8 Módulo Power Management
```
/power
├── battery_monitor.cpp   # Lectura de batería
├── sleep_manager.cpp     # Gestión de sleep modes
└── wakeup.cpp            # Gestión de wake-up (GPIO0)
```

| Nivel Batería | Modo Sleep |
|---------------|------------|
| < 20%         | Deep sleep (despertar con botón GPIO0) |
| 20% - 60%     | Light sleep |
| > 60%         | Normal (sin sleep) |

### 3.9 Módulo Utils
```
/utils
├── flashlight.cpp        # LED integrado
├── sd_formatter.cpp      # Format + verify
└── ota_updater.cpp       # OTA desde webserver local
```

- **Linterna**: LED integrado del ESP32
- **Format SD**: Format + verify (integridad)
- **OTA**: Webserver local para subir .bin + PlatformIO

---

## 4. Sistema de Error Handling

### 4.1 Estrategia
- **Graceful degradation**: Modo offline automático
- **Indicador de estado**: Puntito rojo arriba a la derecha
- **Detalle de error**: Tecla dedicada muestra log de errores

### 4.2 Logging
- **Serial output only**: Requiere USB para debug
- **Niveles**: ERROR siempre, INFO en dev, DEBUG con flag de compile

---

## 5. Actualización de Firmware

| Método | Descripción |
|--------|-------------|
| USB | PlatformIO flash |
| Webserver | Subir .bin vía webserver local (HTTP OTA simple) |

---

## 6. Estructura de Archivos en SD

```
/cardputer
├── config/
│   ├── wifi.json
│   ├── weather.json
│   ├── youtube.json
│   └── dashboard.json
├── icons/
│   ├── weather/
│   ├── youtube/
│   └── ui/
├── ir/
│   ├── samsung/
│   ├── lg/
│   └── ...
├── wordlists/
│   ├── rockyou.txt
│   └── defaults.txt
└── logs/ (opcional)
```

---

## 7. Estado del Sistema

| Estado | Indicador | Comportamiento |
|--------|-----------|----------------|
| Online | Sin indicador | Todas las funcionalidades activas |
| Offline | Punto rojo ↗ | Modo offline con última data cacheada |
| Error | Punto rojo parpadeando | Detalle disponible vía tecla |
| Battery baja | Indicador % en amarillo/rojo | Sleep mode activado |

---

## 8. Prioridades de Implementación

### Fase 1 - Core
1. Estructura base + RTOS setup
2. Event Bus implementation
3. UI framework básico + menú
4. Módulo WiFi

### Fase 2 - Funcionalidades Principales
5. Módulo Weather
6. Módulo YouTube
7. Dashboard básico
8. Gestor de archivos

### Fase 3 - Funcionalidades Extra
9. Módulo IR (POCO + Learning)
10. Security modules (Beacon Spam + Bruteforce)
11. Power management
12. Utils (Flashlight, Format, OTA)

### Fase 4 - Polish
13. Múltiples dashboards
14. Transiciones configurables
15. Iconos HD download
16. Optimizaciones y bugfixes