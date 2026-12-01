#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Arduino_GFX_Library.h>
#include <SensorQMI8658.hpp>
#include <Preferences.h>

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

static uint16_t lineBuf[448];

static uint16_t hexToRgb565(String hex) {
    if (hex.startsWith("#")) hex.remove(0, 1);
    if (hex.length() != 6) return 0x07FF;
    uint32_t rgb = strtoul(hex.c_str(), nullptr, 16);
    uint8_t r = (rgb >> 16) & 0xFF;
    uint8_t g = (rgb >> 8) & 0xFF;
    uint8_t b = rgb & 0xFF;
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static void setMochiColorHex(String hex) {
    if (!hex.startsWith("#")) hex = "#" + hex;
    mochiHexColor = hex;
    mochiColor = hexToRgb565(hex);
    mochiPrefs.begin("mochi_ui", false);
    mochiPrefs.putString("color", mochiHexColor);
    mochiPrefs.end();
}

static void loadMochiColor() {
    mochiPrefs.begin("mochi_ui", true);
    mochiHexColor = mochiPrefs.getString("color", "#00ffff");
    mochiPrefs.end();
    mochiColor = hexToRgb565(mochiHexColor);
}

class MochiAMOLED : public U8G2_NULL {
  private:
    uint8_t tileBuf[1024];
  public:
    MochiAMOLED() : U8G2_NULL(U8G2_R0) {
        u8g2_Setup_null(&u8g2, U8G2_R0, u8x8_byte_empty, u8x8_dummy_cb);
        u8g2.tile_buf_ptr = tileBuf;
        u8g2.tile_buf_height = 8;
        u8g2.width = 128;
        u8g2.height = 64;
    }

    void begin() {
        loadMochiColor();
        Wire.begin(I2C_SDA, I2C_SCL);
        gfx->begin();
        gfx->setRotation(1);
        gfx->fillScreen(bgColor);
        pinMode(TP_INT, INPUT_PULLUP);
        U8G2::begin();
    }

    
// --- AI Avatar Rounded Glowing Mouth State ---
static volatile int aiMouthLevel = 0;       // 0 = closed, 1..100 = open amplitude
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

static void drawAiAvatarOverlay() {
    if (aiMouthLevel <= 2 || (millis() - lastTalkMs > 450)) return;

    // Clear lower mouth region on 448x368 screen while keeping animated eyes above
    gfx->fillRect(100, 210, 248, 130, bgColor);

    // Smooth rounded mouth dimensions scaled to speech volume (1..100)
    int mouthW = 68 + (aiMouthLevel * 116) / 100;   // 68px to 184px wide
    int mouthH = 14 + (aiMouthLevel * 76) / 100;    // 14px to 90px tall
    int mx = (448 - mouthW) / 2;
    int my = 275 - (mouthH / 2);
    int rad = mouthH / 2;

    // 1. Soft outer neon aura halo
    uint16_t outerGlow = dimRgb565(mochiColor, 2);
    uint16_t midGlow   = dimRgb565(mochiColor, 1);
    gfx->fillRoundRect(mx - 8, my - 8, mouthW + 16, mouthH + 16, rad + 8, outerGlow);
    gfx->fillRoundRect(mx - 4, my - 4, mouthW + 8,  mouthH + 8,  rad + 4, midGlow);

    // 2. Bright core rounded glowing lip ring
    gfx->fillRoundRect(mx, my, mouthW, mouthH, rad, mochiColor);

    // 3. Dark inner mouth cavity when open
    if (mouthH > 24 && mouthW > 32) {
        int innerH = mouthH - 16;
        gfx->fillRoundRect(mx + 8, my + 8, mouthW - 16, innerH, innerH / 2, bgColor);
    }
}

    void sendBuffer() {
        const int offsetY = 8;
        for (int y = 0; y < 64; y++) {
            uint8_t page = y >> 3;
            uint8_t bitMask = 1 << (y & 7);
            int dstX = 0;
            for (int x = 0; x < 128; x++) {
                bool on = (tileBuf[(page * 128) + x] & bitMask) != 0;
                uint16_t c = on ? mochiColor : bgColor;
                int w = (x & 1) ? 4 : 3;
                for (int i = 0; i < w; i++) lineBuf[dstX++] = c;
            }
            int h = (y & 1) ? 6 : 5;
            int yPos = offsetY + (y * 5) + (y >> 1);
            for (int row = 0; row < h; row++) {
                gfx->draw16bitRGBBitmap(0, yPos + row, lineBuf, 448, 1);
            }
        }
        drawAiAvatarOverlay();
    }
};

class WaveshareAccelShim {
  public:
    float cx = 0.0f, cy = 0.0f, cz = 1.0f;
    bool begin(TwoWire &wirePort = Wire, uint8_t addr = 0x6B) {
        if (!qmi.begin(wirePort, QMI8658_L_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) {
            if (!qmi.begin(wirePort, QMI8658_H_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) return false;
        }
        qmi.configAccelerometer(SensorQMI8658::ACC_RANGE_4G, SensorQMI8658::ACC_ODR_125Hz, SensorQMI8658::LPF_MODE_0);
        qmi.enableAccelerometer();
        return true;
    }
    void setScale(int s) {}
    void setDataRate(int r) {}
    bool available() { return qmi.getDataReady(); }
    void read() {
        if (qmi.getAccelerometer(accData.x, accData.y, accData.z)) {
            cx = accData.x;
            cy = accData.y;
            cz = accData.z;
        }
        drawAiAvatarOverlay();
    }
};

static inline int wsReadTouchAnalog() {
    Wire.beginTransmission(FT3168_ADDR);
    Wire.write(0x02);
    if (Wire.endTransmission(false) != 0) return 0;
    Wire.requestFrom(FT3168_ADDR, 1);
    if (Wire.available() && ((Wire.read() & 0x0F) > 0)) {
        return 4095;
    }
    return 0;
}
