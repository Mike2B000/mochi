#include <math.h>
#include <HTTPClient.h>
#pragma once
#include <WiFi.h>
#include <LittleFS.h>
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Arduino_GFX_Library.h>
#include <SensorQMI8658.hpp>
#include <Preferences.h>
#include <ESP_I2S.h>
#include <SD_MMC.h>
#include <time.h>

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

#define I2S_MCLK  16
#define I2S_BCLK  9
#define I2S_LRCK  45
#define I2S_DOUT  8
#define I2S_DIN   10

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
static I2SClass audioI2s;

static uint16_t mochiColor = 0x07FF;
static String mochiHexColor = "#00ffff";
static uint16_t bgColor = 0x0000;
static String mochiBgHex = "#000000";
static uint16_t *wallpaperBuf = nullptr;
static bool wallpaperActive = false;
static uint8_t amoledBrightness = 220;
static bool autoReactiveTheme = true;
static bool sdCardReady = false;

static bool soundMuted = false;
static String cachedWeatherText = "";
static unsigned long lastWeatherFetchMs = 0;


static bool clockModeActive = false;

static bool oracleModeActive = false;
static String oracleAnswer = "SHAKE ME";
static unsigned long lastInteractionMs = 0;
static bool screenSleeping = false;
static unsigned long lastUserSpeechMs = 0;
static bool pendingOfflineReply = false;

static bool pomodoroRunning = false;
static unsigned long pomodoroStartMs = 0;
static const unsigned long POMODORO_DURATION_MS = 25UL * 60UL * 1000UL;

static bool voiceVoxEnabled = false;
static bool voiceListeningNow = false;
static volatile int swipeEvent = 0;

static String tsVpsIp = "";
static uint16_t tsVpsPort = 4210;
static uint16_t lineBuf[448];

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


static void setMochiBgHex(String hex) {
    if (!hex.startsWith("#")) hex = "#" + hex;
    mochiBgHex = hex;
    bgColor = hexToRgb565(hex);
    wallpaperActive = false;
    mochiPrefs.begin("mochi_ui", false);
    mochiPrefs.putString("bgcolor", mochiBgHex);
    mochiPrefs.putBool("wp_on", false);
    mochiPrefs.end();
    if (gfx) gfx->fillScreen(bgColor);
}

static bool loadWallpaperFromFile() {
    const size_t wpBytes = 448UL * 368UL * 2UL;
    if (!wallpaperBuf) {
        wallpaperBuf = (uint16_t *)ps_malloc(wpBytes);
    }
    if (!wallpaperBuf) return false;

    File f;
    if (sdCardReady && SD_MMC.exists("/bg.rgb565")) {
        f = SD_MMC.open("/bg.rgb565", FILE_READ);
    } else if (LittleFS.exists("/bg.rgb565")) {
        f = LittleFS.open("/bg.rgb565", FILE_READ);
    }
    if (!f || f.size() < wpBytes) {
        if (f) f.close();
        wallpaperActive = false;
        return false;
    }
    size_t readBytes = f.read((uint8_t *)wallpaperBuf, wpBytes);
    f.close();
    wallpaperActive = (readBytes == wpBytes);
    return wallpaperActive;
}

static void loadMochiBg() {
    mochiPrefs.begin("mochi_ui", true);
    mochiBgHex = mochiPrefs.getString("bgcolor", "#000000");
    bool wpWanted = mochiPrefs.getBool("wp_on", false);
    mochiPrefs.end();
    bgColor = hexToRgb565(mochiBgHex);
    if (wpWanted) {
        loadWallpaperFromFile();
    }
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

static int getAxpBatteryPercent() {
    Wire.beginTransmission(AXP2101_ADDR);
    Wire.write(0xA4);
    if (Wire.endTransmission(false) != 0) return -1;
    Wire.requestFrom(AXP2101_ADDR, 1);
    if (Wire.available()) return constrain(Wire.read() & 0x7F, 0, 100);
    return -1;
}

static bool isAxpCharging() {
    Wire.beginTransmission(AXP2101_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) != 0) return false;
    Wire.requestFrom(AXP2101_ADDR, 1);
    if (Wire.available()) return ((Wire.read() >> 5) & 0x03) == 1;
    return false;
}

static void initAudioHardware() {
    Wire.beginTransmission(TCA9554_ADDR);
    Wire.write(0x03);
    Wire.write(0x00);
    Wire.endTransmission();

    Wire.beginTransmission(TCA9554_ADDR);
    Wire.write(0x01);
    Wire.write(0xFF);
    Wire.endTransmission();

    auto writeEs = [](uint8_t reg, uint8_t val) {
        Wire.beginTransmission(ES8311_ADDR);
        Wire.write(reg);
        Wire.write(val);
        Wire.endTransmission();
    };
    writeEs(0x00, 0x80);
    writeEs(0x01, 0xB5);
    writeEs(0x0D, 0x01);
    writeEs(0x0E, 0x02);
    writeEs(0x12, 0x00);
    writeEs(0x14, 0x1A);
    writeEs(0x32, 0xBF);

    audioI2s.setPins(I2S_BCLK, I2S_LRCK, I2S_DOUT, I2S_DIN, I2S_MCLK);
    audioI2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
}


static void playMochiChirp(int f1, int f2, int msEach = 55) {
    if (soundMuted) return;
    int freqs[2] = {f1, f2};
    const int sr = 16000;
    int samples = (sr * msEach) / 1000;
    int16_t buf[256];
    for (int t = 0; t < 2; t++) {
        if (freqs[t] <= 0) continue;
        int period = sr / freqs[t];
        int rem = samples;
        while (rem > 0) {
            int chunk = min(rem, 256);
            for (int i = 0; i < chunk; i++) {
                int pos = (samples - rem + i) % period;
                buf[i] = (pos < period / 2) ? 4500 : -4500;
            }
            audioI2s.write((uint8_t *)buf, chunk * 2);
            rem -= chunk;
        }
    }
}

static uint16_t getActiveThemeColor() {
    if (!autoReactiveTheme) return mochiColor;
    if (voiceListeningNow) return 0xF81F;
    if (isAxpCharging()) {
        uint8_t pulse = 16 + ((millis() / 20) % 47);
        return (pulse << 5);
    }
    int bat = getAxpBatteryPercent();
    if (bat >= 0 && bat < 20) return 0xFD20;
    return hsvToRgb565((millis() / 60) & 0xFF);
}

static void drawAiAvatarOverlay(uint16_t activeColor) {
    if (voiceListeningNow) {
        gfx->drawRoundRect(14, 14, 420, 340, 28, 0xF81F);
        gfx->drawRoundRect(16, 16, 416, 336, 26, 0xF81F);
    }
    if (aiMouthLevel <= 2 || (millis() - lastTalkMs > 450)) return;

    if (wallpaperActive && wallpaperBuf) {
        for (int myRow = 210; myRow < 340; myRow++) {
            gfx->draw16bitRGBBitmap(100, myRow, wallpaperBuf + (myRow * 448) + 100, 248, 1);
        }
    } else {
        gfx->fillRect(100, 210, 248, 130, bgColor);
    }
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


static void updateDeskWeather() {
    if (WiFi.status() != WL_CONNECTED) {
        if (cachedWeatherText.length() == 0) cachedWeatherText = "OFFLINE DESK";
        return;
    }
    if (lastWeatherFetchMs != 0 && (millis() - lastWeatherFetchMs < 900000UL)) return;
    lastWeatherFetchMs = millis();

    HTTPClient http;
    http.setTimeout(2500);
    if (http.begin("http://open-meteo.com")) {
        int code = http.GET();
        if (code == 200) {
            String payload = http.getString();
            int tIdx = payload.indexOf("\"temperature\":");
            int wIdx = payload.indexOf("\"weathercode\":");
            if (tIdx > 0 && wIdx > 0) {
                float tempF = payload.substring(tIdx + 14).toFloat();
                int wCode = payload.substring(wIdx + 14).toInt();
                const char *cond = (wCode == 0) ? "CLEAR" : (wCode <= 3) ? "CLOUDY" : (wCode < 70) ? "RAIN" : (wCode < 80) ? "SNOW" : "STORM";
                char wBuf[32];
                snprintf(wBuf, sizeof(wBuf), "%.0fF %s", tempF, cond);
                cachedWeatherText = String(wBuf);
            }
        }
        http.end();
    }
}


static void playR2D2ReplySequence() {
    int notes[][2] = {{980, 1420}, {1650, 1120}, {760, 1340}, {1520, 1880}};
    for (int i = 0; i < 4; i++) {
        setAiMouthLevel(55 + (i % 2) * 35);
        drawAiAvatarOverlay(getActiveThemeColor());
        playMochiChirp(notes[i][0], notes[i][1], 55);
        delay(25);
    }
    setAiMouthLevel(0);
}

static void triggerOracleShake() {
    const char *answers[] = {
        "YES!", "NO WAY", "100%", "ASK LATER",
        "DEFINITELY", "DOUBT IT", "MAYBE", "GO FOR IT"
    };
    oracleAnswer = answers[random(0, 8)];
    playMochiChirp(740, 1480, 75);
    lastInteractionMs = millis();
}

static void drawOracleScreen(uint16_t activeColor) {
    gfx->fillScreen(bgColor);
    gfx->drawRoundRect(20, 20, 408, 328, 28, activeColor);
    gfx->drawRoundRect(24, 24, 400, 320, 24, dimRgb565(activeColor, 1));

    gfx->setTextColor(dimRgb565(activeColor, 1));
    gfx->setTextSize(2);
    gfx->setCursor(135, 65);
    gfx->print("MOCHI ORACLE");

    gfx->setTextColor(activeColor);
    gfx->setTextSize(5);
    int tx = max(36, 224 - ((int)oracleAnswer.length() * 15));
    gfx->setCursor(tx, 165);
    gfx->print(oracleAnswer);

    gfx->setTextColor(dimRgb565(activeColor, 1));
    gfx->setTextSize(2);
    gfx->setCursor(110, 275);
    gfx->print("SHAKE FOR ANSWER");
}


static bool ultraNightMode = false;
static bool ultraNightManual = false;
static bool ultraSirenActive = false;
static uint32_t mochiXp = 0;
static uint16_t mochiLevel = 1;

static void addMochiXp(uint16_t pts) {
    mochiXp += pts;
    uint16_t newLvl = 1 + (mochiXp / 100);
    if (newLvl > mochiLevel) {
        mochiLevel = newLvl;
        playMochiChirp(1046, 1568, 70);
    }
    mochiPrefs.begin("mochi_stats", false);
    mochiPrefs.putUInt("xp", mochiXp);
    mochiPrefs.end();
}

static void drawDeskClockAndPomodoro(uint16_t activeColor) {
    updateDeskWeather();
    gfx->fillScreen(0x0000);

    struct tm timeinfo;
    char timeStr[16] = "12:00";
    char secStr[8]  = ":00";
    char dateStr[24] = "THU DEC 03";
    int sc = 0, shiftX = 0, shiftY = 0;

    time_t nowSec = time(nullptr);
    if (localtime_r(&nowSec, &timeinfo)) {
        strftime(timeStr, sizeof(timeStr), "%I:%M", &timeinfo);
        strftime(secStr, sizeof(secStr), ":%S", &timeinfo);
        strftime(dateStr, sizeof(dateStr), "%a %b %d", &timeinfo);
        sc = timeinfo.tm_sec;

        shiftX = (timeinfo.tm_min % 5) - 2;
        shiftY = ((timeinfo.tm_min / 2) % 5) - 2;

        if (!ultraNightManual) {
            ultraNightMode = (timeinfo.tm_hour >= 23 || timeinfo.tm_hour < 7);
        }
    }

    const uint16_t ULTRA_ORANGE = ultraNightMode ? 0xF800 : 0xFA60;
    const uint16_t ULTRA_DIM    = ultraNightMode ? 0x4000 : 0x4120;
    const uint16_t ULTRA_TEXT   = ultraNightMode ? 0xF800 : 0xFFFF;
    const uint16_t ULTRA_CARD   = 0x1082;

    gfx->drawRoundRect(4 + shiftX, 4 + shiftY, 440, 360, 34, ULTRA_ORANGE);
    gfx->drawRoundRect(8 + shiftX, 8 + shiftY, 432, 352, 30, ULTRA_DIM);

    for (int x = 36; x <= 412; x += 16) {
        bool major = ((x - 36) % 64 == 0);
        gfx->drawFastVLine(x + shiftX, 10 + shiftY, major ? 7 : 4, major ? ULTRA_ORANGE : ULTRA_DIM);
        gfx->drawFastVLine(x + shiftX, 351 + shiftY - (major ? 3 : 0), major ? 7 : 4, major ? ULTRA_ORANGE : ULTRA_DIM);
    }

    int topY = 24 + shiftY;
    gfx->fillRoundRect(20 + shiftX, topY, 152, 64, 14, ULTRA_CARD);
    gfx->drawRoundRect(20 + shiftX, topY, 152, 64, 14, ULTRA_DIM);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(32 + shiftX, topY + 10);
    gfx->print(dateStr);
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setCursor(32 + shiftX, topY + 36);
    gfx->print(cachedWeatherText.length() > 0 ? cachedWeatherText.substring(0, 10) : "OFFLINE");

    gfx->fillRoundRect(180 + shiftX, topY, 116, 64, 14, ULTRA_CARD);
    gfx->drawRoundRect(180 + shiftX, topY, 116, 64, 14, ULTRA_ORANGE);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(1);
    gfx->setCursor(204 + shiftX, topY + 10);
    gfx->print("MOCHI LVL");
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(3);
    gfx->setCursor(206 + shiftX, topY + 28);
    gfx->printf("%u", mochiLevel);

    int bat = getAxpBatteryPercent();
    int dispBat = (bat >= 0) ? bat : 100;
    uint16_t batCol = isAxpCharging() ? (ultraNightMode ? 0xF800 : 0x07E0) : (dispBat < 20 ? 0xF800 : ULTRA_ORANGE);
    gfx->fillRoundRect(304 + shiftX, topY, 124, 64, 14, ULTRA_CARD);
    gfx->drawRoundRect(304 + shiftX, topY, 124, 64, 14, batCol);
    gfx->setTextColor(batCol);
    gfx->setTextSize(1);
    gfx->setCursor(326 + shiftX, topY + 10);
    gfx->print(isAxpCharging() ? "CHARGING" : "BATTERY");
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(3);
    gfx->setCursor(326 + shiftX, topY + 28);
    gfx->printf("%d%%", dispBat);

    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(9);
    gfx->setCursor(38 + shiftX, 112 + shiftY);
    gfx->print(timeStr);

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(3);
    gfx->setCursor(356 + shiftX, 152 + shiftY);
    gfx->print(secStr);

    gfx->drawRoundRect(24 + shiftX, 196 + shiftY, 400, 12, 6, ULTRA_DIM);
    int secFill = max(6, (396 * sc) / 59);
    gfx->fillRoundRect(26 + shiftX, 198 + shiftY, secFill, 8, 4, ULTRA_ORANGE);

    int botY = 222 + shiftY;
    gfx->fillRoundRect(20 + shiftX, botY, 408, 112, 18, ULTRA_CARD);
    gfx->drawRoundRect(20 + shiftX, botY, 408, 112, 18, pomodoroRunning ? ULTRA_ORANGE : ULTRA_DIM);

    unsigned long elapsed = pomodoroRunning ? (millis() - pomodoroStartMs) : 0;
    if (elapsed >= POMODORO_DURATION_MS) {
        pomodoroRunning = false;
        elapsed = POMODORO_DURATION_MS;
        playMochiChirp(1046, 1568, 90);
        addMochiXp(50);
    }

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(38 + shiftX, botY + 14);
    if (pomodoroRunning) {
        unsigned long remSec = (POMODORO_DURATION_MS - elapsed) / 1000;
        gfx->printf("FOCUS CHRONOGRAPH   %02lu:%02lu", remSec / 60, remSec % 60);
    } else {
        gfx->print("25M FOCUS TIMER  •  TAP TO START");
    }

    gfx->drawRoundRect(38 + shiftX, botY + 48, 372, 42, 12, ULTRA_ORANGE);
    int fillW = pomodoroRunning ? (int)((364ULL * elapsed) / POMODORO_DURATION_MS) : 0;
    if (fillW > 8) {
        gfx->fillRoundRect(42 + shiftX, botY + 52, fillW, 34, 9, ULTRA_ORANGE);
    }
}




static bool flashlightActive = false;
static bool sosBeaconActive = false;
static bool pongModeActive = false;

enum MochiAppMode {
    APP_AVATAR = 0,
    APP_MENU = 1,
    APP_CLOCK = 2,
    APP_ORACLE = 3,
    APP_PONG = 4,
    APP_MATRIX = 5,
    APP_LEVEL = 6,
    APP_BREATHE = 7,
    APP_PIANO = 8
};
static MochiAppMode activeAppMode = APP_AVATAR;

static void pollPhysicalSideButtons();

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
        loadMochiBg();
        loadTailscaleConfig();
        Wire.begin(I2C_SDA, I2C_SCL);
        gfx->begin();
        gfx->setRotation(1);
        gfx->fillScreen(bgColor);
        pinMode(TP_INT, INPUT_PULLUP);
        pinMode(0, INPUT_PULLUP);
        initAudioHardware();

        SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
        if (SD_MMC.begin("/sdcard", true)) {
            sdCardReady = true;
        }
        configTime(-6 * 3600, 3600, "pool.ntp.org", "time.nist.gov");
        U8G2::begin();
        playMochiChirp(880, 1320, 65);
    }

    void sendBuffer() {
        pollPhysicalSideButtons();
        if (lastInteractionMs == 0) lastInteractionMs = millis();
        // Auto-sleep after 5 min idle on battery (never sleeps while charging)
        if (!screenSleeping && !isAxpCharging() && (millis() - lastInteractionMs > 300000UL)) {
            screenSleeping = true;
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(0);
            amoled_bus->endWrite();
            gfx->fillScreen(0x0000);
            return;
        }
        if (screenSleeping) return;

        uint16_t activeColor = getActiveThemeColor();
        if (oracleModeActive) {
            static unsigned long lastOracleDraw = 0;
            if (millis() - lastOracleDraw > 250) {
                lastOracleDraw = millis();
                drawOracleScreen(activeColor);
            }
            return;
        }
        if (clockModeActive) {
            static unsigned long lastClockDraw = 0;
            if (millis() - lastClockDraw > 500) {
                lastClockDraw = millis();
                drawDeskClockAndPomodoro(activeColor);
            }
            return;
        }

        const int offsetY = 8;
        for (int y = 0; y < 64; y++) {
            uint8_t page = y >> 3;
            uint8_t bitMask = 1 << (y & 7);
            int dstX = 0;
            for (int x = 0; x < 128; x++) {
                bool on = (tileBuf[(page * 128) + x] & bitMask) != 0;
                uint16_t c = on ? activeColor : bgColor;
                int w = (x & 1) ? 4 : 3;
                for (int i = 0; i < w; i++) lineBuf[dstX++] = c;
            }
            int h = (y & 1) ? 6 : 5;
            int yPos = offsetY + (y * 5) + (y >> 1);
            for (int row = 0; row < h; row++) {
                int screenY = yPos + row;
                if (wallpaperActive && wallpaperBuf) {
                    uint16_t *wpRow = wallpaperBuf + (screenY * 448);
                    static uint16_t compRow[448];
                    for (int px = 0; px < 448; px++) {
                        compRow[px] = (lineBuf[px] != bgColor) ? lineBuf[px] : wpRow[px];
                    }
                    gfx->draw16bitRGBBitmap(0, screenY, compRow, 448, 1);
                } else {
                    gfx->draw16bitRGBBitmap(0, screenY, lineBuf, 448, 1);
                }
            }
        }
        if (wallpaperActive && wallpaperBuf) {
            gfx->draw16bitRGBBitmap(0, 0, wallpaperBuf, 448, 8);
            gfx->draw16bitRGBBitmap(0, 360, wallpaperBuf + (360 * 448), 448, 8);
        }
        drawAiAvatarOverlay(activeColor);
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
            float dx = fabs(accData.x - cx);
            float dy = fabs(accData.y - cy);
            cx = accData.x;
            cy = accData.y;
            cz = accData.z;
            if (dx + dy > 0.45f) {
                if (screenSleeping) {
                    screenSleeping = false;
                    amoled_bus->beginWrite();
                    amoled_bus->writeCommand(0x51);
                    amoled_bus->write(amoledBrightness);
                    amoled_bus->endWrite();
                }
                lastInteractionMs = millis();
            }
            if (dx + dy > 1.35f) {
                static unsigned long lastShakeReact = 0;
                if (millis() - lastShakeReact > 1200) {
                    lastShakeReact = millis();
                    if (oracleModeActive) {
                        triggerOracleShake();
                    } else {
                        playMochiChirp(1480, 620, 65);
                    }
                }
            }
        }
    }
};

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
        lastInteractionMs = millis();
        if (screenSleeping) {
            screenSleeping = false;
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(amoledBrightness);
            amoled_bus->endWrite();
        }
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
            voiceVoxEnabled = !voiceVoxEnabled;
            voiceListeningNow = voiceVoxEnabled;
            playMochiChirp(voiceVoxEnabled ? 980 : 520, voiceVoxEnabled ? 1320 : 380, 45);
        } else if (abs(dx) > 65 && abs(dx) > abs(dy)) {
            swipeEvent = (dx > 0) ? 1 : -1;
            playMochiChirp(660, 880, 35);
        } else if (abs(dy) > 65 && abs(dy) > abs(dx)) {
            amoledBrightness = constrain((int)amoledBrightness + (dy < 0 ? 45 : -45), 30, 255);
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(amoledBrightness);
            amoled_bus->endWrite();
        } else {
            static uint8_t tapStreak = 0;
            unsigned long now = millis();
            if (now - lastTapReleaseMs < 340) {
                tapStreak++;
            } else {
                tapStreak = 1;
            }
            lastTapReleaseMs = now;

            if (tapStreak == 2) {
                clockModeActive = !clockModeActive;
                oracleModeActive = false;
                gfx->fillScreen(bgColor);
            } else if (tapStreak >= 3) {
                oracleModeActive = !oracleModeActive;
                clockModeActive = false;
                oracleAnswer = "SHAKE ME";
                gfx->fillScreen(bgColor);
                playMochiChirp(880, 1320, 45);
                tapStreak = 0;
            } else if (clockModeActive) {
                pomodoroRunning = !pomodoroRunning;
                if (pomodoroRunning) pomodoroStartMs = now;
            }
        }
    }
    return 0;
}

// --- Physical Side Buttons: BOOT (GPIO 0) -> Main Menu, PWR (AXP2101) -> Voice VOX ---
static void pollPhysicalSideButtons() {
    static bool lastBootState = HIGH;
    static unsigned long lastBtnMs = 0;
    unsigned long now = millis();
    if (now - lastBtnMs < 220) return;

    // 1. BOOT button on GPIO 0 (Active LOW) -> Toggle Main Menu
    bool curBoot = digitalRead(0);
    if (lastBootState == HIGH && curBoot == LOW) {
        lastBtnMs = now;
        lastInteractionMs = now;
        if (screenSleeping) {
            screenSleeping = false;
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(amoledBrightness);
            amoled_bus->endWrite();
            gfx->fillScreen(bgColor);
            lastBootState = curBoot;
            return;
        }
        if (flashlightActive) {
            flashlightActive = false;
            sosBeaconActive = false;
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(amoledBrightness);
            amoled_bus->endWrite();
        }
        activeAppMode = (activeAppMode == APP_MENU) ? APP_AVATAR : APP_MENU;
        clockModeActive = false;
        oracleModeActive = false;
        pongModeActive = false;
        gfx->fillScreen(bgColor);
        playMochiChirp(880, 1250, 35);
    }
    lastBootState = curBoot;

    // 2. PWR button short-press via AXP2101 IRQ status register 0x49 (bit 3 = POK short press)
    Wire.beginTransmission(AXP2101_ADDR);
    Wire.write(0x49);
    if (Wire.endTransmission(false) == 0) {
        Wire.requestFrom(AXP2101_ADDR, 1);
        if (Wire.available()) {
            uint8_t irq = Wire.read();
            if (irq & 0x08) {
                // Clear AXP2101 IRQ flag
                Wire.beginTransmission(AXP2101_ADDR);
                Wire.write(0x49);
                Wire.write(0x08);
                Wire.endTransmission();

                lastBtnMs = now;
                lastInteractionMs = now;
                if (screenSleeping) {
                    screenSleeping = false;
                    amoled_bus->beginWrite();
                    amoled_bus->writeCommand(0x51);
                    amoled_bus->write(amoledBrightness);
                    amoled_bus->endWrite();
                } else {
                    voiceVoxEnabled = !voiceVoxEnabled;
                    voiceListeningNow = voiceVoxEnabled;
                    playMochiChirp(voiceVoxEnabled ? 980 : 520, voiceVoxEnabled ? 1320 : 380, 45);
                }
            }
        }
    }
}

inline MochiAMOLED u8g2;
inline WaveshareAccelShim accel;
