// User_Setup.h - TFT_eSPI configuración para M5Stack Cardputer ADV v1.0
// ESP32-S3FN8 + ST7789V2 240x135

// ST7789 240 x 135 display
#define ST7789_DRIVER

#define TFT_WIDTH  240
#define TFT_HEIGHT 135

#define TFT_RGB_ORDER TFT_BGR  // Color order for ST7789

// Fuentes
#define LOAD_GLCD   // Font 1
#define LOAD_FONT2  // Font 2
#define LOAD_FONT4  // Font 4
#define LOAD_FONT6  // Font 6
#define LOAD_FONT7  // Font 7
#define LOAD_FONT8  // Font 8
#define LOAD_GFXFF  // FreeFonts

#define SMOOTH_FONT

// SPI frequency
#define SPI_FREQUENCY  27000000
#define SPI_READ_FREQUENCY  20000000

// Pines según schematic oficial Sch_M5CardputerAdv_v1.0
#define TFT_MISO -1     // No conectado (solo escritura)
#define TFT_MOSI 35
#define TFT_SCLK 36
#define TFT_CS   37
#define TFT_DC   38
#define TFT_RST  40
#define TFT_BL   41

#define USE_HSPI_PORT

// ============================================================================
// M5Stack Cardputer ADV v1.0
// ESP32-S3FN8, ST7789V2 240x135
// ============================================================================
