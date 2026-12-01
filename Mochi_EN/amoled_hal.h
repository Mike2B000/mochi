#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Arduino_GFX_Library.h>
#include <SensorQMI8658.hpp>
#include <Preferences.h>
#include <driver/i2s.h>
#include <SD_MMC.h>
#include <time.h>

// --- Waveshare ESP32-S3-Touch-AMOLED-1.8 Pinout ---
#define LCD_CS    12
#define LCD_SCK   11
#define LCD_D0    4
#define LCD_D1    5
#define LCD_D2    6
#define LCD_D3    7
#define LCD_RST   -1

#define I2C_SDA   15
#define I2C_SCL   14
#define TP_INT    21
#define FT3168_ADDR 0x38
#define TCA9554_ADDR 0x20
#define AXP2101_ADDR 0x34
#define ES8311_ADDR  0x18

// I2S Audio Pins (ES8311 Codec + Mic)
#define I2S_MCLK  16
#define I2S_BCLK  9
#define I2S_LRCK  45
#define I2S_DOUT  8
#define I2S_DIN   10

// SDMMC Pins
#define SD_CLK    2
#define SD_CMD    1
#define SD_D0     3

#define PIN_TOUCH 21
#define PIN_BAT   4
#define SCALE_2G  0
#define ODR_50    0

static Arduino_DataBus *amoled_bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
static Arduino_GFX *gfx = new Arduino_SH8601(amoled_bus, LCD_RST, 0, false, 368, 448);

static SensorQMI8658 qmi;
static IMUdata accData;
static Preferences mochiPrefs;

static uint16_t mochiColor = 0x07FF;
static String mochiHexColor = "#00ffff";
static const uint16_t bgColor = 0x0000;
static uint8_t amoledBrightness = 220;
static bool autoReactiveTheme = true;
static bool sdCardReady = false;

// Modes & Gestures
static bool clockModeActive = false;
static bool pomodoroRunning = false;
static unsigned long pomodoroStartMs = 0;
static const unsigned long POMODORO_DURATION_MS = 25UL * 60UL * 1000UL;

static bool voiceVoxEnabled = false;
static bool voiceListeningNow = false;
static volatile int swipeEvent = 0; // -1 = prev face, +1 = next face

// Tailscale / VPS Config
static String tsVpsIp = "";
static uint16_t tsVpsPort = 4210;

// Line buffer for 448px wide DMA transfer
static uint16_t lineBuf[448];

// AI Avatar Lip-Sync
static volatile int aiMouthLevel = 0;
static volatile unsigned long lastTalkMs = 0;

static void setAiMouthLevel(int lvl) {
    aiMouthLevel = constrain(lvl, 0, 100);
    lastTalkMs = millis();
}

static uint16_t dimRgb565(uint16_t c, uint8_t shift) {
    uint16_t r = ((c >> 11) & 0x1F) >> shift;
    uint16_t g = ((c >> 5)  & 0x3F) >> shift;
    uint16_t b = (c & 0x1F) >> shift;
    return (r << 11) | (g << 5) | b;
}

static uint16_t hexToRgb565(String hex) {
    if (hex.startsWith("#")) hex.remove(0, 1);
    if (hex.length() != 6) return 0x07FF;
    uint32_t rgb = strtoul(hex.c_str(), nullptr, 16);
    uint8_t r = (rgb >> 16) & 0xFF;
    uint8_t g = (rgb >> 8) & 0xFF;
    uint8_t b = rgb & 0xFF;
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static uint16_t hsvToRgb565(uint8_t h) {
    uint8_t region = h / 43;
    uint8_t rem = (h - (region * 43)) * 6;
    uint8_t q = (255 * (255 - rem)) >> 8;
    uint8_t t = (255 * rem) >> 8;
    uint8_t r = 0, g = 0, b = 0;
    switch (region) {
        case 0: r = 255; g = t;   b = 0;   break;
        case 1: r = q;   g = 255; b = 0;   break;
        case 2: r = 0;   g = 255; b = t;   break;
        case 3: r = 0;   g = q;   b = 255; break;
        case 4: r = t;   g = 0;   b = 255; break;
        default:r = 255; g = 0;   b = q;   break;
    }
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static void setMochiColorHex(String hex) {
    if (!hex.startsWith("#")) hex = "#" + hex;
    mochiHexColor = hex;
    mochiColor = hexToRgb565(hex);
    autoReactiveTheme = false;
    mochiPrefs.begin("mochi_ui", false);
    mochiPrefs.putString("color", mochiHexColor);
    mochiPrefs.putBool("auto", false);
    mochiPrefs.end();
}

static void loadMochiColor() {
    mochiPrefs.begin("mochi_ui", true);
    mochiHexColor = mochiPrefs.getString("color", "#00ffff");
    autoReactiveTheme = mochiPrefs.getBool("auto", true);
    mochiPrefs.end();
    mochiColor = hexToRgb565(mochiHexColor);
}

static void loadTailscaleConfig() {
    mochiPrefs.begin("mochi_ts", true);
    tsVpsIp = mochiPrefs.getString("vps_ip", "");
    tsVpsPort = mochiPrefs.getUShort("vps_port", 4210);
    mochiPrefs.end();
}

static void saveTailscaleConfig(String ip, uint16_t port) {
    ip.trim();
    tsVpsIp = ip;
    tsVpsPort = (port > 0) ? port : 4210;
    mochiPrefs.begin("mochi_ts", false);
    mochiPrefs.putString("vps_ip", tsVpsIp);
    mochiPrefs.putUShort("vps_port", tsVpsPort);
    mochiPrefs.end();
}

// --- AXP2101 PMU Battery & Charging Reader ---
static int getAxpBatteryPercent() {
    Wire.beginTransmission(AXP2101_ADDR);
    Wire.write(0xA4); // Battery percentage register
    if (Wire.endTransmission(false) != 0) return -1;
    Wire.requestFrom(AXP2101_ADDR, 1);
    if (Wire.available()) return constrain(Wire.read() & 0x7F, 0, 100);
    return -1;
}

static bool isAxpCharging() {
    Wire.beginTransmission(AXP2101_ADDR);
    Wire.write(0x01); // PMU status2 register
    if (Wire.endTransmission(false) != 0) return false;
    Wire.requestFrom(AXP2101_ADDR, 1);
    if (Wire.available()) {
        uint8_t st = Wire.read();
        return ((st >> 5) & 0x03) == 1; // Charging state
    }
    return false;
}

// --- TCA9554 Expander & ES8311 Audio Init ---
static void initAudioHardware() {
    // Enable speaker amp via TCA9554 I2C expander
    Wire.beginTransmission(TCA9554_ADDR);
    Wire.write(0x03); // Configuration register
    Wire.write(0x00); // All outputs
    Wire.endTransmission();

    Wire.beginTransmission(TCA9554_ADDR);
    Wire.write(0x01); // Output port register
    Wire.write(0xFF); // Enable PA & peripherals
    Wire.endTransmission();

    // Basic ES8311 I2C wake & ADC/DAC setup (16kHz 16-bit)
    auto writeEs = [](uint8_t reg, uint8_t val) {
        Wire.beginTransmission(ES8311_ADDR);
        Wire.write(reg);
        Wire.write(val);
        Wire.endTransmission();
    };
    writeEs(0x00, 0x80); // Power up
    writeEs(0x01, 0xB5); // Clock enable
    writeEs(0x0D, 0x01); // System power up
    writeEs(0x0E, 0x02); // Analog PGA/ADC enable
    writeEs(0x12, 0x00); // DAC enable
    writeEs(0x14, 0x1A); // Mic PGA gain
    writeEs(0x32, 0xBF); // Speaker DAC volume

    i2s_config_t i2s_cfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 6,
        .dma_buf_len = 256,
        .use_apll = true,
        .tx_desc_auto_clear = true
    };
    i2s_pin_config_t pin_cfg = {
        .mck_io_num = I2S_MCLK,
        .bck_io_num = I2S_BCLK,
        .ws_io_num = I2S_LRCK,
        .data_out_num = I2S_DOUT,
        .data_in_num = I2S_DIN
    };
    i2s_driver_install(I2S_NUM_0, &i2s_cfg, 0, NULL);
    i2s_set_pin(I2S_NUM_0, &pin_cfg);
}

// --- Auto-Reactive Color Updater ---
static uint16_t getActiveThemeColor() {
    if (!autoReactiveTheme) return mochiColor;
    if (voiceListeningNow) return 0xF81F; // Neon Magenta while listening to your voice
    if (isAxpCharging()) {
        // Breathing emerald green while charging
        uint8_t pulse = 16 + ((millis() / 20) % 47);
        return (pulse << 5);
    }
    int bat = getAxpBatteryPercent();
    if (bat >= 0 && bat < 20) return 0xFD20; // Warm Amber low-battery warning
    // Smooth slow RGB breathing cycle
    return hsvToRgb565((millis() / 60) & 0xFF);
}

// --- Rounded Glowing Mouth + Listening Overlay ---
static void drawAiAvatarOverlay(uint16_t activeColor) {
    if (voiceListeningNow) {
        gfx->drawRoundRect(14, 14, 420, 340, 28, 0xF81F);
        gfx->drawRoundRect(16, 16, 416, 336, 26, 0xF81F);
    }
    if (aiMouthLevel <= 2 || (millis() - lastTalkMs > 450)) return;

    gfx->fillRect(100, 210, 248, 130, bgColor);
    int mouthW = 68 + (aiMouthLevel * 116) / 100;
    int mouthH = 14 + (aiMouthLevel * 76) / 100;
    int mx = (448 - mouthW) / 2;
    int my = 275 - (mouthH / 2);
    int rad = mouthH / 2;

    gfx->fillRoundRect(mx - 8, my - 8, mouthW + 16, mouthH + 16, rad + 8, dimRgb565(activeColor, 2));
    gfx->fillRoundRect(mx - 4, my - 4, mouthW + 8,  mouthH + 8,  rad + 4, dimRgb565(activeColor, 1));
    gfx->fillRoundRect(mx, my, mouthW, mouthH, rad, activeColor);

    if (mouthH > 24 && mouthW > 32) {
        int innerH = mouthH - 16;
        gfx->fillRoundRect(mx + 8, my + 8, mouthW - 16, innerH, innerH / 2, bgColor);
    }
}

// --- Desk Clock & Pomodoro Mode Renderer ---
static void drawDeskClockAndPomodoro(uint16_t activeColor) {
    gfx->fillScreen(bgColor);
    struct tm timeinfo;
    char timeStr[16] = "12:00";
    char dateStr[24] = "MOCHI DESK";
    if (getLocalTime(&timeinfo, 10)) {
        strftime(timeStr, sizeof(timeStr), "%I:%M", &timeinfo);
        strftime(dateStr, sizeof(dateStr), "%a, %b %d", &timeinfo);
    }

    gfx->setTextColor(activeColor);
    gfx->setTextSize(7);
    gfx->setCursor(65, 65);
    gfx->print(timeStr);

    gfx->setTextSize(2);
    gfx->setCursor(135, 145);
    gfx->print(dateStr);

    // Battery badge
    int bat = getAxpBatteryPercent();
    if (bat >= 0) {
        gfx->setCursor(350, 20);
        gfx->printf("%d%%", bat);
    }

    // Pomodoro 25-min Focus Bar
    gfx->drawRoundRect(54, 215, 340, 44, 14, activeColor);
    unsigned long elapsed = pomodoroRunning ? (millis() - pomodoroStartMs) : 0;
    if (elapsed >= POMODORO_DURATION_MS) {
        pomodoroRunning = false;
        elapsed = POMODORO_DURATION_MS;
    }
    int fillW = pomodoroRunning ? (int)((332ULL * elapsed) / POMODORO_DURATION_MS) : 0;
    if (fillW > 6) gfx->fillRoundRect(58, 219, fillW, 36, 10, dimRgb565(activeColor, 1));

    gfx->setTextSize(2);
void setDataRate(int r) {}
bool available() { return qmi.getDataReady(); }
void read() {
if (qmi.getAccelerometer(accData.x, accData.y, accData.z)) {
cx = accData.x;
cy = accData.y;
cz = accData.z;
}
}
};
// --- Multi-Touch Gesture Reader (Swipes, Double-Tap Clock, 2-Finger Voice Toggle) ---
static inline int wsReadTouchAnalog() {
static bool wasTouching = false;
static int startX = 0, startY = 0, lastX = 0, lastY = 0;
static uint8_t maxFingers = 0;
static unsigned long lastTapReleaseMs = 0;
Wire.beginTransmission(FT3168_ADDR);
Wire.write(0x02);
if (Wire.endTransmission(false) != 0) return 0;
Wire.requestFrom(FT3168_ADDR, 5);
if (Wire.available() < 5) return 0;
uint8_t fingers = Wire.read() & 0x0F;
uint8_t xh = Wire.read(), xl = Wire.read();
uint8_t yh = Wire.read(), yl = Wire.read();
int tx = ((xh & 0x0F) << 8) | xl;
int ty = ((yh & 0x0F) << 8) | yl;
if (fingers > 0) {
if (!wasTouching) {
wasTouching = true;
startX = lastX = tx;
startY = lastY = ty;
maxFingers = fingers;
} else {
lastX = tx;
lastY = ty;
if (fingers > maxFingers) maxFingers = fingers;
}
return 4095;
} else if (wasTouching) {
wasTouching = false;
int dx = lastX - startX;
int dy = lastY - startY;
if (maxFingers >= 2) {
// Two-finger tap toggles hands-free voice listening (VOX)
voiceVoxEnabled = !voiceVoxEnabled;
voiceListeningNow = voiceVoxEnabled;
} else if (abs(dx) > 65 && abs(dx) > abs(dy)) {
// Horizontal swipe cycles faces
swipeEvent = (dx > 0) ? 1 : -1;
} else if (abs(dy) > 65 && abs(dy) > abs(dx)) {
// Vertical swipe adjusts brightness
amoledBrightness = constrain((int)amoledBrightness + (dy < 0 ? 45 : -45), 30, 255);
// Send SH8601 brightness DCS command 0x51
amoled_bus->beginWrite();
amoled_bus->writeCommand(0x51);
amoled_bus->write(amoledBrightness);
amoled_bus->endWrite();
} else {
// Tap / Double-Tap
unsigned long now = millis();
if (now - lastTapReleaseMs < 320) {
clockModeActive = !clockModeActive;
gfx->fillScreen(bgColor);
lastTapReleaseMs = 0;
} else {
lastTapReleaseMs = now;
if (clockModeActive) {
pomodoroRunning = !pomodoroRunning;
if (pomodoroRunning) pomodoroStartMs = now;
}
}
}
}
return 0;
}
