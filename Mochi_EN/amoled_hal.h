#pragma once
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <sys/time.h>
#include <math.h>
#include <HTTPClient.h>
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Arduino_GFX_Library.h>
#include <SensorQMI8658.hpp>
#include <Preferences.h>
#include <ESP_I2S.h>
#include <SD_MMC.h>
#include <time.h>

// --- Waveshare ESP32-S3-Touch-AMOLED-2.06 (410x502 CO5300) Pin Config ---
// Verify against Waveshare 2.06" Wiki pin_config.h when hardware arrives
#define LCD_CS    12
#define LCD_SCK   11
#define LCD_D0    4
#define LCD_D1    5
#define LCD_D2    6
#define LCD_D3    7
#define LCD_RST   8

#define I2C_SDA   15
#define I2C_SCL   14
#define TP_INT    38
#define FT3168_ADDR  0x38
#define TCA9554_ADDR 0x20
#define AXP2101_ADDR 0x34
#define ES8311_ADDR  0x18

#define ES7210_ADDR  0x40
static uint32_t dailySteps = 0;
static unsigned long lastStepMs = 0;
static bool wristWasDown = true;


#define I2S_MCLK  16
#define I2S_BCLK  9
#define I2S_LRCK  45
#define I2S_DOUT  40
#define I2S_DIN   10

#define SD_CLK    2
#define SD_CMD    1
#define SD_D0     3

#define PIN_TOUCH 38
#define PIN_BAT   4
#define SCALE_2G  0
#define ODR_50    0

// 410x502 CO5300 QSPI AMOLED (22px standard CO5300 X-offset)
static Arduino_DataBus *amoled_bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
static Arduino_GFX *gfx = new Arduino_CO5300(amoled_bus, LCD_RST, 0, 410, 502, 22, 0, 0, 0);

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

enum MochiAppMode {
    APP_AVATAR = 0,
    APP_MENU = 1,
    APP_CLOCK = 2,
    APP_ORACLE = 3,
    APP_PONG = 4,
    APP_MATRIX = 5,
    APP_LEVEL = 6,
    APP_BREATHE = 7,
    APP_PIANO = 8,
    APP_CALC = 9,
    APP_COMPASS = 10,
    APP_FLAPPY = 11,
    APP_MEDID = 12,
    APP_QR = 13,
    APP_PHONE = 14,
    APP_VAULT = 15,
    APP_POCKET = 16
};
static bool pocketChimeEnabled = true;
static int lastChimedQuarter = -1;
static bool wasUpsideDownInPocket = false;
static bool hunterLidOpen = false;

static float compassHeading = 0.0f;
static float waypointHeading = -1.0f;
static float flappyY = 250.0f, flappyVel = 0.0f;
static float pipeX = 410.0f;
static int pipeGapY = 220;
static int flappyScore = 0;
static uint16_t flappyHighScore = 0;
static String medIdName = "MOCHI OWNER";
static String medIdIce  = "ICE: NOT SET";
static String medIdInfo = "BLOOD: --  ALLERGIES: NONE";
static String customQrText = "HTTP://192.168.4.1";
static bool qrShowHotspot = true;
static MochiAppMode activeAppMode = APP_AVATAR;
static bool ultraNightMode = false;
static bool ultraNightManual = false;
static bool ultraSirenActive = false;

static bool clockModeActive = false;
static bool oracleModeActive = false;
static String oracleAnswer = "SHAKE ME";
static unsigned long lastInteractionMs = 0;
static bool screenSleeping = false;

// --- Palm-Cover Sleep, 4-Digit PIN Lock & Wrist-Twist Shortcut ---
static bool watchLocked = false;
static String watchPinCode = ""; // Empty = PIN disabled; set 4 digits via web /pin?code=1234 or on-screen
static String enteredPin = "";
static unsigned long lastMotionMs = 0;
static uint8_t wristTwistAction = 0; // 0=Avatar, 1=VOX, 2=Torch, 3=Clock

static unsigned long lastUserSpeechMs = 0;
static bool pendingOfflineReply = false;

static uint32_t mochiXp = 0;
static uint16_t mochiLevel = 1;
static bool pongModeActive = false;
static uint16_t pongHighScore = 0;
static float pongBallX = 205, pongBallY = 140, pongVx = 4.0f, pongVy = 4.2f;
static int pongScore = 0;

static bool flashlightActive = false;
static bool sosBeaconActive = false;

static int16_t *voiceRecBuf = nullptr;
static const size_t VOICE_MAX_SAMPLES = 16000 * 3;
static size_t voiceRecLen = 0;

static bool pomodoroRunning = false;
static unsigned long pomodoroStartMs = 0;
static const unsigned long POMODORO_DURATION_MS = 25UL * 60UL * 1000UL;

static bool voiceVoxEnabled = false;
static bool voiceListeningNow = false;
static volatile int swipeEvent = 0;

static String tsVpsIp = "";
static uint16_t tsVpsPort = 4210;
static uint16_t lineBuf[410];

static volatile int aiMouthLevel = 0;
static volatile unsigned long lastTalkMs = 0;
static int pianoActiveKey = -1;
static unsigned long pianoKeyMs = 0;

static void pollPhysicalSideButtons();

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
    const size_t wpBytes = 410UL * 502UL * 2UL;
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
    if (wpWanted) loadWallpaperFromFile();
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

    
    // Initialize ES7210 Dual Digital Microphone Array (I2C 0x40)
    auto write7210 = [](uint8_t reg, uint8_t val) {
        Wire.beginTransmission(ES7210_ADDR);
        Wire.write(reg);
        Wire.write(val);
        Wire.endTransmission();
    };
    write7210(0x00, 0xFF);
    delay(10);
    write7210(0x00, 0x32);
    write7210(0x09, 0x30);
    write7210(0x0A, 0x30);
    write7210(0x20, 0x0A);
    write7210(0x21, 0x2A);
    write7210(0x22, 0x0A);
    write7210(0x23, 0x2A);
    write7210(0x01, 0x7F);
    write7210(0x06, 0x00);
    write7210(0x4B, 0x0F);
    write7210(0x4C, 0x0F);
    write7210(0x00, 0x71);
    write7210(0x00, 0x41);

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

static void playSingleTone(int freq, int msDur = 60) {
    if (soundMuted || freq <= 0) return;
    const int sr = 16000;
    int samples = (sr * msDur) / 1000;
    int period = sr / freq;
    int16_t buf[256];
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

static void loadMochiStats() {
    mochiPrefs.begin("mochi_stats", true);
    mochiXp = mochiPrefs.getUInt("xp", 0);
    mochiLevel = max((uint16_t)1, (uint16_t)(1 + (mochiXp / 100)));
    pongHighScore = mochiPrefs.getUShort("pong_hi", 0);
    mochiPrefs.end();
}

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
        gfx->drawRoundRect(12, 12, 386, 478, 36, 0xF81F);
        gfx->drawRoundRect(15, 15, 380, 472, 33, 0xF81F);
    }
    if (aiMouthLevel <= 2 || (millis() - lastTalkMs > 450)) return;

    if (wallpaperActive && wallpaperBuf) {
        for (int myRow = 310; myRow < 445; myRow++) {
            gfx->draw16bitRGBBitmap(85, myRow, wallpaperBuf + (myRow * 410) + 85, 240, 1);
        }
    } else {
        gfx->fillRect(85, 310, 240, 135, bgColor);
    }

    int mouthW = 68 + (aiMouthLevel * 112) / 100;
    int mouthH = 14 + (aiMouthLevel * 76) / 100;
    int mx = (410 - mouthW) / 2;
    int my = 378 - (mouthH / 2);
    int rad = mouthH / 2;

    gfx->fillRoundRect(mx - 8, my - 8, mouthW + 16, mouthH + 16, rad + 8, dimRgb565(activeColor, 2));
    gfx->fillRoundRect(mx - 4, my - 4, mouthW + 8,  mouthH + 8,  rad + 4, dimRgb565(activeColor, 1));
    gfx->fillRoundRect(mx, my, mouthW, mouthH, rad, activeColor);

    if (mouthH > 24 && mouthW > 32) {
        int innerH = mouthH - 16;
        gfx->fillRoundRect(mx + 8, my + 8, mouthW - 16, innerH, innerH / 2, bgColor);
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

static void playRecordedVoiceMimic() {
    if (!voiceRecBuf || voiceRecLen < 1600) {
        playR2D2ReplySequence();
        return;
    }
    const size_t chunk = 256;
    int16_t outBuf[256];
    size_t idx = 0;
    while (idx + 320 < voiceRecLen) {
        long sum = 0;
        for (size_t i = 0; i < chunk; i++) {
            int16_t s = voiceRecBuf[idx + (i * 5) / 4];
            outBuf[i] = constrain((int)s * 2, -32000, 32000);
            sum += abs(s);
        }
        int lvl = constrain((int)((sum / chunk) / 35), 10, 100);
        setAiMouthLevel(lvl);
        drawAiAvatarOverlay(getActiveThemeColor());
        if (!soundMuted) {
            audioI2s.write((uint8_t *)outBuf, chunk * 2);
        } else {
            delay(14);
        }
        idx += (chunk * 5) / 4;
    }
    setAiMouthLevel(0);
    voiceRecLen = 0;
    addMochiXp(10);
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

static void updateDeskWeather() {
    if (WiFi.status() != WL_CONNECTED) {
        if (cachedWeatherText.length() == 0) cachedWeatherText = "OFFLINE";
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

static void drawPocketWatchScreen() {
    gfx->fillScreen(0x0000);
    const uint16_t ULTRA_ORANGE = ultraNightMode ? 0xF800 : 0xFA60;
    const uint16_t ULTRA_DIM    = ultraNightMode ? 0x4000 : 0x4120;
    const uint16_t ULTRA_TEXT   = ultraNightMode ? 0xF800 : 0xFFFF;

    struct tm timeinfo;
    int hr = 12, mn = 0, sc = 0;
    char ampmStr[8] = "AM";
    char dateStr[16] = "DEC 04";
    time_t nowSec = time(nullptr);
    if (localtime_r(&nowSec, &timeinfo)) {
        hr = timeinfo.tm_hour % 12;
        mn = timeinfo.tm_min;
        sc = timeinfo.tm_sec;
        strftime(ampmStr, sizeof(ampmStr), "%p", &timeinfo);
        strftime(dateStr, sizeof(dateStr), "%b %d", &timeinfo);

        // Quarter-hour railway pocket-watch chime (muted 11 PM - 7 AM)
        int qtr = (timeinfo.tm_hour * 4) + (mn / 15);
        if (pocketChimeEnabled && !ultraNightMode && (mn % 15 == 0) && sc < 2 && qtr != lastChimedQuarter) {
            lastChimedQuarter = qtr;
            if (mn == 0) {
                playMochiChirp(659, 523, 120);
                delay(40);
                playMochiChirp(587, 392, 160);
            } else {
                playMochiChirp(659, 523, 95);
            }
        }
    }

    int cx = 205, cy = 248, r = 186;
    // Interactive Hinged Hunter-Case Cover (Protects against pocket touches)
    if (!hunterLidOpen) {
        gfx->drawCircle(cx, cy - r - 18, 16, ULTRA_ORANGE);
        gfx->fillRoundRect(cx - 10, cy - r - 8, 20, 12, 4, ULTRA_ORANGE);

        // Brushed Double-Engraved Case Lid
        gfx->fillCircle(cx, cy, r, 0x1082);
        gfx->drawCircle(cx, cy, r, ULTRA_ORANGE);
        gfx->drawCircle(cx, cy, r - 8, ULTRA_DIM);
        gfx->drawCircle(cx, cy, r - 22, ULTRA_ORANGE);
        gfx->drawCircle(cx, cy, 68, ULTRA_ORANGE);

        // Radial Sunburst Guilloche Lines
        for (int a = 0; a < 360; a += 15) {
            float rad = a * 0.0174533f;
            gfx->drawLine(cx + cosf(rad) * 72, cy + sinf(rad) * 72, cx + cosf(rad) * (r - 24), cy + sinf(rad) * (r - 24), ULTRA_DIM);
        }

        // Center Medallion with Glowing Mochi Eyes
        gfx->fillCircle(cx, cy, 64, 0x0000);
        gfx->drawCircle(cx, cy, 64, ULTRA_ORANGE);
        gfx->fillRoundRect(cx - 26, cy - 12, 18, 24, 6, ULTRA_ORANGE);
        gfx->fillRoundRect(cx + 8, cy - 12, 18, 24, 6, ULTRA_ORANGE);

        // Etched Date & Battery Monogram
        int bat = getAxpBatteryPercent();
        int dispBat = (bat >= 0) ? bat : 100;
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(2);
        gfx->setCursor(cx - 36, cy - 118);
        gfx->print(dateStr);
        gfx->setTextColor(ULTRA_ORANGE);
        gfx->setCursor(cx - 28, cy + 96);
        gfx->printf("%d%%", dispBat);

        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(1);
        gfx->setCursor(cx - 66, cy + r - 38);
        gfx->print("TAP LATCH TO OPEN LID");
        return;
    }

    // Pocket-watch crown loop at top (12 o'clock)
    gfx->drawCircle(cx, cy - r - 18, 16, ULTRA_ORANGE);
    gfx->fillRoundRect(cx - 10, cy - r - 8, 20, 12, 4, ULTRA_ORANGE);

    // Double railroad outer bezel & 60-minute chapter ring
    gfx->drawCircle(cx, cy, r, ULTRA_ORANGE);
    gfx->drawCircle(cx, cy, r - 6, ULTRA_DIM);
    gfx->drawCircle(cx, cy, r - 18, ULTRA_DIM);

    for (int i = 0; i < 60; i++) {
        float ang = (i * 6.0f - 90.0f) * 0.0174533f;
        bool major = (i % 5 == 0);
        int r1 = r - (major ? 18 : 11);
        int r2 = r - 6;
        gfx->drawLine(cx + cosf(ang) * r1, cy + sinf(ang) * r1, cx + cosf(ang) * r2, cy + sinf(ang) * r2, major ? ULTRA_TEXT : ULTRA_DIM);
    }

    // Bold Cardinal Numerals (12, 3, 6, 9)
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(3);
    gfx->setCursor(cx - 16, cy - r + 26); gfx->print("12");
    gfx->setCursor(cx + r - 40, cy - 10); gfx->print("3");
    gfx->setCursor(cx - 8, cy + r - 46);  gfx->print("6");
    gfx->setCursor(cx - r + 24, cy - 10); gfx->print("9");

    // Top Sub-Dial: Power Reserve (Battery %) & Chime Status
    int bat = getAxpBatteryPercent();
    int dispBat = (bat >= 0) ? bat : 100;
    gfx->drawCircle(cx, cy - 66, 36, ULTRA_DIM);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(1);
    gfx->setCursor(cx - 20, cy - 82);
    gfx->print("RESERVE");
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(2);
    gfx->setCursor(cx - 22, cy - 66);
    gfx->printf("%d%%", dispBat);

    // Bottom Sub-Dial: Date, AM/PM & Chime Indicator
    gfx->drawCircle(cx, cy + 68, 38, ULTRA_DIM);
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(1);
    gfx->setCursor(cx - 18, cy + 52);
    gfx->print(dateStr);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setCursor(cx - 24, cy + 68);
    gfx->printf("%s %s", ampmStr, pocketChimeEnabled ? "CHM" : "SIL");

    // Sweeping Pocket-Watch Hands
    float hrAng  = (((hr % 12) + mn / 60.0f) * 30.0f - 90.0f) * 0.0174533f;
    float minAng = ((mn + sc / 60.0f) * 6.0f - 90.0f) * 0.0174533f;
    float secAng = (sc * 6.0f - 90.0f) * 0.0174533f;

    gfx->drawLine(cx, cy, cx + cosf(hrAng) * 86, cy + sinf(hrAng) * 86, ULTRA_TEXT);
    gfx->drawLine(cx + 1, cy, cx + 1 + cosf(hrAng) * 86, cy + sinf(hrAng) * 86, ULTRA_TEXT);
    gfx->drawLine(cx, cy, cx + cosf(minAng) * 134, cy + sinf(minAng) * 134, ULTRA_TEXT);
    gfx->drawLine(cx - cosf(secAng) * 26, cy - sinf(secAng) * 26, cx + cosf(secAng) * 154, cy + sinf(secAng) * 154, ULTRA_ORANGE);
    gfx->fillCircle(cx, cy, 7, ULTRA_ORANGE);
    gfx->fillCircle(cx, cy, 3, 0x0000);
}

static void drawDeskClockAndPomodoro(uint16_t activeColor) {
    updateDeskWeather();
    gfx->fillScreen(0x0000);

    struct tm timeinfo;
    char hrStr[8]   = "12";
    char minStr[8]  = "00";
    char secStr[8]  = ":00";
    char dateStr[24] = "THU DEC 03";
    int sc = 0, shiftX = 0, shiftY = 0;

    time_t nowSec = time(nullptr);
    if (localtime_r(&nowSec, &timeinfo)) {
        strftime(hrStr, sizeof(hrStr), "%I", &timeinfo);
        strftime(minStr, sizeof(minStr), "%M", &timeinfo);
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

    gfx->drawRoundRect(4 + shiftX, 4 + shiftY, 402, 494, 42, ULTRA_ORANGE);
    gfx->drawRoundRect(8 + shiftX, 8 + shiftY, 394, 486, 38, ULTRA_DIM);

    int topY = 26 + shiftY;
    gfx->fillRoundRect(18 + shiftX, topY, 142, 68, 16, ULTRA_CARD);
    gfx->drawRoundRect(18 + shiftX, topY, 142, 68, 16, ULTRA_DIM);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(28 + shiftX, topY + 12);
    gfx->print(dateStr);
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setCursor(28 + shiftX, topY + 38);
    gfx->print(cachedWeatherText.length() > 0 ? cachedWeatherText.substring(0, 9) : "OFFLINE");

    gfx->fillRoundRect(168 + shiftX, topY, 102, 68, 16, ULTRA_CARD);
    gfx->drawRoundRect(168 + shiftX, topY, 102, 68, 16, ULTRA_ORANGE);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(1);
    gfx->setCursor(184 + shiftX, topY + 10);
    gfx->printf("STEPS LV%u", mochiLevel);
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(2);
    gfx->setCursor(182 + shiftX, topY + 34);
    gfx->printf("%lu", dailySteps);

    int bat = getAxpBatteryPercent();
    int dispBat = (bat >= 0) ? bat : 100;
    uint16_t batCol = isAxpCharging() ? (ultraNightMode ? 0xF800 : 0x07E0) : (dispBat < 20 ? 0xF800 : ULTRA_ORANGE);
    gfx->fillRoundRect(278 + shiftX, topY, 114, 68, 16, ULTRA_CARD);
    gfx->drawRoundRect(278 + shiftX, topY, 114, 68, 16, batCol);
    gfx->setTextColor(batCol);
    gfx->setTextSize(1);
    gfx->setCursor(298 + shiftX, topY + 12);
    gfx->print(isAxpCharging() ? "CHARGING" : "BATTERY");
    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(3);
    gfx->setCursor(298 + shiftX, topY + 30);
    gfx->printf("%d%%", dispBat);

    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(11);
    gfx->setCursor(65 + shiftX, 116 + shiftY);
    gfx->print(hrStr);

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setCursor(65 + shiftX, 218 + shiftY);
    gfx->print(minStr);

    gfx->setTextSize(3);
    gfx->setCursor(255 + shiftX, 272 + shiftY);
    gfx->print(secStr);

    gfx->drawRoundRect(22 + shiftX, 326 + shiftY, 366, 14, 7, ULTRA_DIM);
    int secFill = max(6, (362 * sc) / 59);
    gfx->fillRoundRect(24 + shiftX, 328 + shiftY, secFill, 10, 5, ULTRA_ORANGE);

    int botY = 356 + shiftY;
    gfx->fillRoundRect(18 + shiftX, botY, 374, 120, 20, ULTRA_CARD);
    gfx->drawRoundRect(18 + shiftX, botY, 374, 120, 20, pomodoroRunning ? ULTRA_ORANGE : ULTRA_DIM);

    unsigned long elapsed = pomodoroRunning ? (millis() - pomodoroStartMs) : 0;
    if (elapsed >= POMODORO_DURATION_MS) {
        pomodoroRunning = false;
        elapsed = POMODORO_DURATION_MS;
        playMochiChirp(1046, 1568, 90);
        addMochiXp(50);
    }

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(36 + shiftX, botY + 16);
    if (pomodoroRunning) {
        unsigned long remSec = (POMODORO_DURATION_MS - elapsed) / 1000;
        gfx->printf("FOCUS CHRONO   %02lu:%02lu", remSec / 60, remSec % 60);
    } else {
        gfx->print("25M FOCUS • TAP TO START");
    }

    gfx->drawRoundRect(36 + shiftX, botY + 54, 338, 44, 14, ULTRA_ORANGE);
    int fillW = pomodoroRunning ? (int)((330ULL * elapsed) / POMODORO_DURATION_MS) : 0;
    if (fillW > 8) {
        gfx->fillRoundRect(40 + shiftX, botY + 58, fillW, 36, 10, ULTRA_ORANGE);
    }
}

static void drawOracleScreen(uint16_t activeColor) {
    gfx->fillScreen(bgColor);
    gfx->drawRoundRect(18, 18, 374, 466, 36, activeColor);
    gfx->drawRoundRect(22, 22, 366, 458, 32, dimRgb565(activeColor, 1));

    gfx->setTextColor(dimRgb565(activeColor, 1));
    gfx->setTextSize(2);
    gfx->setCursor(118, 85);
    gfx->print("MOCHI ORACLE");

    gfx->setTextColor(activeColor);
    gfx->setTextSize(5);
    int tx = max(32, 205 - ((int)oracleAnswer.length() * 15));
    gfx->setCursor(tx, 225);
    gfx->print(oracleAnswer);

    gfx->setTextColor(dimRgb565(activeColor, 1));
    gfx->setTextSize(2);
    gfx->setCursor(98, 390);
    gfx->print("SHAKE FOR ANSWER");
}
static void drawNeonPong(uint16_t activeColor) {
    gfx->fillScreen(0x0000);
    gfx->drawRoundRect(8, 8, 394, 486, 28, dimRgb565(activeColor, 2));

    int paddleW = 90;
    int paddleX = constrain(205 + (int)(accData.x * 240.0f) - (paddleW / 2), 14, 396 - paddleW);

    pongBallX += pongVx;
    pongBallY += pongVy;

    if (pongBallX <= 18 || pongBallX >= 392) {
        pongVx = -pongVx;
        playMochiChirp(620, 0, 18);
    }
    if (pongBallY <= 46) {
        pongVy = -pongVy;
        playMochiChirp(740, 0, 18);
    }
    if (pongVy > 0 && pongBallY >= 452 && pongBallY <= 468 && pongBallX >= paddleX - 8 && pongBallX <= paddleX + paddleW + 8) {
        pongVy = -fabs(pongVy) * 1.04f;
        pongVx += ((pongBallX - (paddleX + paddleW / 2)) * 0.06f);
        pongScore++;
        playMochiChirp(980, 1320, 25);
        if (pongScore > pongHighScore) {
            pongHighScore = pongScore;
            mochiPrefs.begin("mochi_stats", false);
            mochiPrefs.putUShort("pong_hi", pongHighScore);
            mochiPrefs.end();
        }
    }
    if (pongBallY > 492) {
        addMochiXp(pongScore * 5);
        pongScore = 0;
        pongBallX = 205; pongBallY = 140;
        pongVx = 4.0f; pongVy = 4.2f;
        playMochiChirp(420, 260, 70);
    }

    gfx->setTextColor(activeColor);
    gfx->setTextSize(2);
    gfx->setCursor(24, 18);
    gfx->printf("SCORE:%d   HI:%d", pongScore, pongHighScore);

    gfx->fillRoundRect(paddleX, 462, paddleW, 12, 6, activeColor);
    gfx->fillCircle((int)pongBallX, (int)pongBallY, 8, activeColor);
}

static void drawMatrixRain(uint16_t activeColor) {
    static int drops[25];
    static bool initDrops = false;
    if (!initDrops) {
        initDrops = true;
        for (int i = 0; i < 25; i++) drops[i] = random(0, 30);
    }
    gfx->fillScreen(0x0000);
    gfx->setTextSize(2);
    uint16_t trailColor = dimRgb565(activeColor, 1);
    for (int col = 0; col < 25; col++) {
        int x = col * 16 + 5;
        int headY = drops[col] * 16;
        for (int t = 0; t < 7; t++) {
            int y = headY - (t * 16);
            if (y >= 0 && y < 486) {
                gfx->setTextColor(t == 0 ? 0xFFFF : (t < 3 ? activeColor : trailColor));
                gfx->setCursor(x, y);
                gfx->print((char)random(33, 126));
            }
        }
        drops[col]++;
        if (drops[col] * 16 > 560) drops[col] = random(-8, 0);
    }
}

static void drawSpiritLevel(uint16_t activeColor) {
    gfx->fillScreen(bgColor);
    int cx = 205, cy = 250, r = 135;
    gfx->drawCircle(cx, cy, r, activeColor);
    gfx->drawCircle(cx, cy, 30, dimRgb565(activeColor, 1));
    gfx->drawLine(cx - r, cy, cx + r, cy, dimRgb565(activeColor, 2));
    gfx->drawLine(cx, cy - r, cx, cy + r, dimRgb565(activeColor, 2));

    int bx = constrain(cx + (int)(accData.x * 160.0f), cx - r + 20, cx + r - 20);
    int by = constrain(cy + (int)(accData.y * 160.0f), cy - r + 20, cy + r - 20);
    bool flat = (fabs(accData.x) < 0.04f && fabs(accData.y) < 0.04f);

    gfx->fillCircle(bx, by, 18, flat ? 0x07E0 : activeColor);
    gfx->setTextColor(activeColor);
    gfx->setTextSize(2);
    gfx->setCursor(98, 32);
    gfx->printf("X:%+.1f  Y:%+.1f", accData.x * 90.0f, accData.y * 90.0f);
    gfx->setCursor(124, 442);
    gfx->print(flat ? "LEVEL PERFECT!" : "SPIRIT LEVEL");
}

static void drawBreathingPacer(uint16_t activeColor) {
    gfx->fillScreen(bgColor);
    unsigned long phaseMs = millis() % 14000UL;
    int radius = 40;
    const char *label = "INHALE";
    if (phaseMs < 4000UL) {
        radius = 40 + (int)((phaseMs * 110UL) / 4000UL);
        label = "INHALE";
    } else if (phaseMs < 8000UL) {
        radius = 150;
        label = "HOLD";
    } else {
        unsigned long exMs = phaseMs - 8000UL;
        radius = 150 - (int)((exMs * 110UL) / 6000UL);
        label = "EXHALE";
    }

    gfx->fillCircle(205, 250, radius, dimRgb565(activeColor, 1));
    gfx->drawCircle(205, 250, radius, activeColor);
    gfx->drawCircle(205, 250, 152, dimRgb565(activeColor, 2));

    gfx->setTextColor(0xFFFF);
    gfx->setTextSize(3);
    int tx = 205 - ((int)strlen(label) * 9);
    gfx->setCursor(tx, 240);
    gfx->print(label);
}

static void drawTouchPiano(uint16_t activeColor) {
    gfx->fillScreen(0x0000);
    const char *notes[] = {"C", "D", "E", "F", "G", "A", "B", "C5"};
    int keyW = 46;
    for (int i = 0; i < 8; i++) {
        int kx = 12 + i * 49;
        bool lit = (pianoActiveKey == i) && (millis() - pianoKeyMs < 220);
        if (lit) {
            gfx->fillRoundRect(kx, 64, keyW, 390, 10, activeColor);
            gfx->setTextColor(0x0000);
        } else {
            gfx->drawRoundRect(kx, 64, keyW, 390, 10, activeColor);
            gfx->setTextColor(activeColor);
        }
        gfx->setTextSize(2);
        gfx->setCursor(kx + 14, 410);
        gfx->print(notes[i]);
    }
    gfx->setTextColor(activeColor);
    gfx->setTextSize(2);
    gfx->setCursor(105, 24);
    gfx->print("MOCHI SYNTH PIANO");
}

static void drawPasscodeLockScreen(uint16_t activeColor) {
    gfx->fillScreen(0x0000);
    const uint16_t ULTRA_ORANGE = ultraNightMode ? 0xF800 : 0xFA60;
    const uint16_t ULTRA_TEXT   = ultraNightMode ? 0xF800 : 0xFFFF;

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(116, 22);
    gfx->print("ENTER PASSCODE");

    // 4 PIN Dots
    for (int d = 0; d < 4; d++) {
        int dx = 136 + d * 46;
        if (d < (int)enteredPin.length()) {
            gfx->fillCircle(dx, 64, 10, ULTRA_ORANGE);
        } else {
            gfx->drawCircle(dx, 64, 10, ULTRA_ORANGE);
        }
    }

    // 3x4 Circular Keypad (1-9, CLR, 0, OK)
    const char *keys[12] = {"1","2","3","4","5","6","7","8","9","CLR","0","<"};
    for (int i = 0; i < 12; i++) {
        int col = i % 3;
        int row = i / 3;
        int cx = 85 + col * 120;
        int cy = 135 + row * 86;
        gfx->fillCircle(cx, cy, 34, 0x1082);
        gfx->drawCircle(cx, cy, 34, ULTRA_ORANGE);
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(strlen(keys[i]) > 1 ? 2 : 3);
        int tx = cx - (strlen(keys[i]) > 1 ? 18 : 8);
        gfx->setCursor(tx, cy - 10);
        gfx->print(keys[i]);
    }
}

static void drawMainMenu(uint16_t activeColor) {
    if (ultraSirenActive) {
        bool phase = ((millis() / 280) % 2) == 0;
        gfx->fillScreen(phase ? 0xF800 : 0xFA60);
        gfx->fillRoundRect(55, 195, 300, 110, 24, 0x0000);
        gfx->drawRoundRect(55, 195, 300, 110, 24, 0xFFFF);
        gfx->setTextColor(0xFFFF);
        gfx->setTextSize(3);
        gfx->setCursor(96, 222);
        gfx->print("ULTRA SIREN");
        gfx->setTextSize(2);
        gfx->setCursor(116, 265);
        gfx->print("TAP TO STOP");
        playMochiChirp(phase ? 1480 : 960, phase ? 1960 : 1180, 40);
        return;
    }

    gfx->fillScreen(0x0000);

    struct tm timeinfo;
    char tStr[10] = "12:00";
    time_t nowSec = time(nullptr);
    if (localtime_r(&nowSec, &timeinfo)) {
        strftime(tStr, sizeof(tStr), "%I:%M", &timeinfo);
        if (!ultraNightManual) {
            ultraNightMode = (timeinfo.tm_hour >= 23 || timeinfo.tm_hour < 7);
        }
    }

    const uint16_t ULTRA_ORANGE = ultraNightMode ? 0xF800 : 0xFA60;
    const uint16_t ULTRA_DIM    = ultraNightMode ? 0x4000 : 0x4120;
    const uint16_t ULTRA_TEXT   = ultraNightMode ? 0xF800 : 0xFFFF;
    const uint16_t ULTRA_SUB    = ultraNightMode ? 0xA000 : 0xBDF7;

    int headingOffset = (int)(accData.x * 80.0f);
    for (int x = 16; x <= 388; x += 16) {
        int shifted = x + (headingOffset % 16);
        bool major = (((x - 16) + abs(headingOffset)) % 64 < 16);
        gfx->drawFastVLine(shifted, 4, major ? 8 : 4, major ? ULTRA_ORANGE : ULTRA_DIM);
    }

    int crownY = map(amoledBrightness, 30, 255, 470, 52);
    gfx->drawFastVLine(405, 52, 418, ULTRA_DIM);
    gfx->fillRoundRect(402, crownY - 14, 6, 28, 3, ULTRA_ORANGE);

    gfx->setTextColor(ULTRA_TEXT);
    gfx->setTextSize(2);
    gfx->setCursor(16, 18);
    gfx->print(tStr);

    gfx->fillRoundRect(116, 14, 174, 24, 12, 0x1082);
    gfx->drawRoundRect(116, 14, 174, 24, 12, ULTRA_ORANGE);
    gfx->setTextSize(1);
    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setCursor(132, 22);
    if (voiceVoxEnabled) {
        gfx->print("● ACTION: VOX ACTIVE");
    } else {
        gfx->printf("ULTRA OS • LV %u %s", mochiLevel, ultraNightMode ? "[NIGHT]" : "");
    }

    int bat = getAxpBatteryPercent();
    int dispBat = (bat >= 0) ? bat : 100;
    gfx->drawRoundRect(344, 16, 46, 20, 5, ULTRA_SUB);
    gfx->fillRect(390, 22, 3, 8, ULTRA_SUB);
    int fillB = max(2, (40 * dispBat) / 100);
    uint16_t batCol = isAxpCharging() ? (ultraNightMode ? 0xF800 : 0x07E0) : (dispBat < 20 ? 0xF800 : ULTRA_ORANGE);
    gfx->fillRoundRect(347, 19, fillB, 14, 3, batCol);

    gfx->fillRoundRect(16, 48, 120, 34, 17, flashlightActive ? ULTRA_TEXT : ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setTextColor(0x0000);
    gfx->setCursor(44, 57);
    gfx->print("TORCH");

    gfx->fillRoundRect(144, 48, 120, 34, 17, 0x1082);
    gfx->drawRoundRect(144, 48, 120, 34, 17, 0xF800);
    gfx->setTextColor(0xF800);
    gfx->setCursor(174, 57);
    gfx->print("SIREN");

    gfx->fillRoundRect(272, 48, 120, 34, 17, 0x1082);
    gfx->drawRoundRect(272, 48, 120, 34, 17, soundMuted ? 0xF800 : ULTRA_ORANGE);
    gfx->setTextColor(soundMuted ? 0xF800 : ULTRA_TEXT);
    gfx->setCursor(300, 57);
    gfx->print(soundMuted ? "MUTED" : "SOUND");

    const char *labels[8] = {
        "AVATAR", "CLOCK", "ORACLE", "PONG",
        "MATRIX", "LEVEL", "BREATHE", "PIANO"
    };

    for (int i = 0; i < 8; i++) {
        int col = i % 2;
        int row = i / 2;
        int bx = 16 + col * 192;
        int by = 94 + row * 98;
        int bw = 184, bh = 88;
        int cx = bx + 44;
        int cy = by + 44;

        gfx->fillRoundRect(bx, by, bw, bh, 22, 0x1082);
        gfx->drawRoundRect(bx, by, bw, bh, 22, ULTRA_ORANGE);
        gfx->drawRoundRect(bx + 3, by + 3, bw - 6, bh - 6, 19, ULTRA_DIM);

        if (i == 0) {
            gfx->fillRoundRect(cx - 16, cy - 7, 11, 14, 4, ULTRA_ORANGE);
            gfx->fillRoundRect(cx + 5, cy - 7, 11, 14, 4, ULTRA_ORANGE);
        } else if (i == 1) {
            gfx->drawRoundRect(cx - 16, cy - 14, 32, 28, 7, ULTRA_ORANGE);
            gfx->setTextColor(ULTRA_TEXT); gfx->setTextSize(1);
            gfx->setCursor(cx - 11, cy - 3); gfx->print("12:00");
        } else if (i == 2) {
            gfx->drawRoundRect(cx - 15, cy - 15, 30, 30, 8, ULTRA_ORANGE);
            gfx->setTextColor(ULTRA_TEXT); gfx->setTextSize(2);
            gfx->setCursor(cx - 5, cy - 7); gfx->print("8");
        } else if (i == 3) {
            gfx->fillRoundRect(cx - 14, cy + 10, 28, 4, 2, ULTRA_ORANGE);
            gfx->fillCircle(cx + 5, cy - 7, 5, ULTRA_TEXT);
        } else if (i == 4) {
            gfx->drawFastVLine(cx - 10, cy - 14, 28, ULTRA_ORANGE);
            gfx->drawFastVLine(cx, cy - 10, 26, ULTRA_TEXT);
            gfx->drawFastVLine(cx + 10, cy - 16, 24, ULTRA_ORANGE);
        } else if (i == 5) {
            gfx->drawRoundRect(cx - 18, cy - 10, 36, 20, 6, ULTRA_DIM);
            int bPos = constrain(cx + (int)(accData.x * 16.0f), cx - 12, cx + 12);
            gfx->fillCircle(bPos, cy, 5, ULTRA_ORANGE);
        } else if (i == 6) {
            gfx->drawRoundRect(cx - 16, cy - 16, 32, 32, 10, ULTRA_ORANGE);
            gfx->drawRoundRect(cx - 9, cy - 9, 18, 18, 6, ULTRA_TEXT);
        } else if (i == 7) {
            for (int k = -15; k <= 9; k += 8) {
                gfx->drawRect(cx + k, cy - 12, 6, 24, ULTRA_ORANGE);
            }
        }

        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(2);
        gfx->setCursor(bx + 80, by + 36);
        gfx->print(labels[i]);
    }
}
static void drawFlashlightScreen() {
    if (sosBeaconActive) {
        bool flashOn = ((millis() / 220) % 2) == 0;
        gfx->fillScreen(flashOn ? 0xFFFF : 0xF800);
    } else {
        gfx->fillScreen(0xFFFF);
    }
}


static NimBLEHIDDevice *mochiHid = nullptr;
static NimBLECharacteristic *mochiInputConsumer = nullptr;
static bool blePhoneConnected = false;

class MochiBleServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo) override { blePhoneConnected = true; }
    void onDisconnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo, int reason) override {
        blePhoneConnected = false;
        NimBLEDevice::startAdvertising();
    }
};

static NimBLECharacteristic *mochiInputKeyboard = nullptr;

// --- 2-of-3 Multi-Factor Vault Authentication (PIN + Wrist-Twist + BOOT Button) ---
static bool mfaKeyPinOk = false;
static bool mfaKeyGestureOk = false;
static bool mfaKeyButtonOk = false;
static unsigned long mfaStartMs = 0;

static int countMfaKeys() {
    return (mfaKeyPinOk ? 1 : 0) + (mfaKeyGestureOk ? 1 : 0) + (mfaKeyButtonOk ? 1 : 0);
}
static void resetMfaKeys() {
    mfaKeyPinOk = false;
    mfaKeyGestureOk = false;
    mfaKeyButtonOk = false;
    mfaStartMs = 0;
}

static String vaultNames[6] = {"PHONE PIN", "PC LOGIN", "EMAIL", "SOCIAL", "WORK", "BACKUP"};
static String vaultPwds[6]  = {"", "", "", "", "", ""};

static const uint8_t consumerHidReportMap[] = {
    // Report ID 1: Consumer Control (Camera Shutter & Media Keys)
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x01,
    0x19, 0x00, 0x2A, 0x3C, 0x02, 0x15, 0x00, 0x26,
    0x3C, 0x02, 0x95, 0x01, 0x75, 0x10, 0x81, 0x00, 0xC0,
    // Report ID 2: Standard HID Keyboard (Auto-Type Account Passwords)
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, 0x02,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00,
    0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x01, 0x95, 0x06,
    0x75, 0x08, 0x15, 0x00, 0x25, 0x65, 0x05, 0x07,
    0x19, 0x00, 0x29, 0x65, 0x81, 0x00, 0xC0
};

static void initUniversalBlePhoneRemote() {
    NimBLEDevice::init("Mochi Watch Ultra");
    NimBLEServer *pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(new MochiBleServerCallbacks());

    mochiHid = new NimBLEHIDDevice(pServer);
    mochiInputConsumer = mochiHid->getInputReport(1);
    mochiHid->setManufacturer("Mochi Ultra");
    mochiHid->setPnp(0x02, 0xe502, 0xa111, 0x0210);
    mochiHid->setHidInfo(0x00, 0x01);
    NimBLEDevice::setSecurityAuth(true, false, true);

    mochiHid->setReportMap((uint8_t *)consumerHidReportMap, sizeof(consumerHidReportMap));
    mochiHid->startServices();

    NimBLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->setAppearance(0x03C0);
    pAdvertising->addServiceUUID(mochiHid->getHidService()->getUUID());
    pAdvertising->start();
}

static void sendPhoneMediaKey(uint16_t usageCode) {
    if (!blePhoneConnected || !mochiInputConsumer) return;
    uint8_t press[2]   = {(uint8_t)(usageCode & 0xFF), (uint8_t)(usageCode >> 8)};
    uint8_t release[2] = {0x00, 0x00};
    mochiInputConsumer->setValue(press, 2);
    mochiInputConsumer->notify(true);
    delay(35);
    mochiInputConsumer->setValue(release, 2);
    mochiInputConsumer->notify(true);
}


static void typeBleAsciiChar(char c) {
    if (!blePhoneConnected || !mochiInputKeyboard) return;
    uint8_t mod = 0, key = 0;
    if (c >= 'a' && c <= 'z') { key = 0x04 + (c - 'a'); }
    else if (c >= 'A' && c <= 'Z') { mod = 0x02; key = 0x04 + (c - 'A'); }
    else if (c >= '1' && c <= '9') { key = 0x1E + (c - '1'); }
    else if (c == '0') { key = 0x27; }
    else if (c == '\n') { key = 0x28; }
    else if (c == ' ') { key = 0x2C; }
    else if (c == '-') { key = 0x2D; }
    else if (c == '_') { mod = 0x02; key = 0x2D; }
    else if (c == '=') { key = 0x2E; }
    else if (c == '+') { mod = 0x02; key = 0x2E; }
    else if (c == '.') { key = 0x37; }
    else if (c == ',') { key = 0x36; }
    else if (c == '/') { key = 0x38; }
    else if (c == '?') { mod = 0x02; key = 0x38; }
    else if (c == '!') { mod = 0x02; key = 0x1E; }
    else if (c == '@') { mod = 0x02; key = 0x1F; }
    else if (c == '#') { mod = 0x02; key = 0x20; }
    else if (c == '$') { mod = 0x02; key = 0x21; }
    else if (c == '%') { mod = 0x02; key = 0x22; }
    else if (c == '^') { mod = 0x02; key = 0x23; }
    else if (c == '&') { mod = 0x02; key = 0x24; }
    else if (c == '*') { mod = 0x02; key = 0x25; }
    if (key == 0) return;

    uint8_t down[8] = {mod, 0, key, 0, 0, 0, 0, 0};
    uint8_t up[8]   = {0, 0, 0, 0, 0, 0, 0, 0};
    mochiInputKeyboard->setValue(down, 8);
    mochiInputKeyboard->notify(true);
    delay(18);
    mochiInputKeyboard->setValue(up, 8);
    mochiInputKeyboard->notify(true);
    delay(18);
}

static void autoTypeVaultSlot(int slot) {
    if (slot < 0 || slot >= 6) return;
    if (vaultPwds[slot].length() == 0) {
        playMochiChirp(340, 220, 60);
        return;
    }
    for (size_t i = 0; i < vaultPwds[slot].length(); i++) {
        typeBleAsciiChar(vaultPwds[slot][i]);
    }
    typeBleAsciiChar('\n'); // Press Enter automatically
    playMochiChirp(1046, 1568, 45);
}

static void drawPasswordVaultScreen() {
    gfx->fillScreen(0x0000);
    const uint16_t ULTRA_ORANGE = ultraNightMode ? 0xF800 : 0xFA60;
    const uint16_t ULTRA_TEXT   = ultraNightMode ? 0xF800 : 0xFFFF;

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(86, 18);
    gfx->print("BLE ACCOUNT VAULT");

    if (watchPinCode.length() != 4) {
        gfx->drawRoundRect(24, 120, 362, 220, 24, 0xF800);
        gfx->setTextColor(0xF800);
        gfx->setTextSize(2);
        gfx->setCursor(54, 175);
        gfx->print("SET 4-DIGIT PIN FIRST!");
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setCursor(44, 225);
        gfx->print("192.168.4.1/pin?code=1234");
        return;
    }


    // Require 2-of-3 Hardware Keys (Key 1: PIN, Key 2: Wrist-Twist, Key 3: BOOT Button)
    if (countMfaKeys() < 2) {
        if (mfaStartMs == 0) mfaStartMs = millis();
        if (millis() - mfaStartMs > 25000UL) {
            resetMfaKeys(); hunterLidOpen = false;
            mfaStartMs = millis();
        }
        int verified = countMfaKeys();
        gfx->drawRoundRect(20, 48, 370, 56, 16, ULTRA_ORANGE);
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(2);
        gfx->setCursor(56, 68);
        gfx->printf("2-OF-3 MFA: %d / 2 KEYS", verified);

        // Key 1: 4-Digit PIN (Auto-verified if PIN was unlocked, or tap below to enter)
        gfx->fillRoundRect(20, 120, 370, 96, 18, 0x1082);
        gfx->drawRoundRect(20, 120, 370, 96, 18, mfaKeyPinOk ? 0x07E0 : ULTRA_ORANGE);
        gfx->setTextColor(mfaKeyPinOk ? 0x07E0 : ULTRA_ORANGE);
        gfx->setTextSize(2);
        gfx->setCursor(38, 136);
        gfx->print(mfaKeyPinOk ? "[OK] KEY 1: 4-DIGIT PIN" : "[1] KEY 1: 4-DIGIT PIN");
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setCursor(38, 170);
        gfx->print(mfaKeyPinOk ? "VERIFIED" : "TAP HERE TO ENTER PIN");

        // Key 2: QMI8658 Wrist-Twist Gesture
        gfx->fillRoundRect(20, 232, 370, 96, 18, 0x1082);
        gfx->drawRoundRect(20, 232, 370, 96, 18, mfaKeyGestureOk ? 0x07E0 : ULTRA_ORANGE);
        gfx->setTextColor(mfaKeyGestureOk ? 0x07E0 : ULTRA_ORANGE);
        gfx->setCursor(38, 248);
        gfx->print(mfaKeyGestureOk ? "[OK] KEY 2: WRIST TWIST" : "[2] KEY 2: WRIST TWIST");
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setCursor(38, 282);
        gfx->print(mfaKeyGestureOk ? "MOTION VERIFIED" : "FLICK / SHAKE WRIST NOW");

        // Key 3: Physical BOOT Side Button
        gfx->fillRoundRect(20, 344, 370, 96, 18, 0x1082);
        gfx->drawRoundRect(20, 344, 370, 96, 18, mfaKeyButtonOk ? 0x07E0 : ULTRA_ORANGE);
        gfx->setTextColor(mfaKeyButtonOk ? 0x07E0 : ULTRA_ORANGE);
        gfx->setCursor(38, 360);
        gfx->print(mfaKeyButtonOk ? "[OK] KEY 3: BOOT BUTTON" : "[3] KEY 3: BOOT BUTTON");
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setCursor(38, 394);
        gfx->print(mfaKeyButtonOk ? "HARDWARE KEY VERIFIED" : "PRESS SIDE BOOT BUTTON");
        return;
    }

    for (int i = 0; i < 6; i++) {
        int col = i % 2;
        int row = i / 2;
        int bx = 18 + col * 192;
        int by = 56 + row * 144;
        bool hasPw = (vaultPwds[i].length() > 0);
        gfx->fillRoundRect(bx, by, 182, 130, 20, 0x1082);
        gfx->drawRoundRect(bx, by, 182, 130, 20, hasPw ? ULTRA_ORANGE : 0x4120);

        gfx->setTextColor(ULTRA_ORANGE);
        gfx->setTextSize(1);
        gfx->setCursor(bx + 14, by + 14);
        gfx->printf("SLOT %d • %s", i + 1, hasPw ? "READY" : "EMPTY");

        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(2);
        gfx->setCursor(bx + 14, by + 48);
        gfx->print(vaultNames[i].substring(0, 12));

        gfx->setTextColor(hasPw ? 0x07E0 : 0x7BEF);
        gfx->setTextSize(1);
        gfx->setCursor(bx + 14, by + 96);
        gfx->print(hasPw ? "TAP TO AUTO-TYPE" : "SET VIA /vault");
    }
}

static void drawUniversalPhoneRemote() {
    gfx->fillScreen(0x0000);
    const uint16_t ULTRA_ORANGE = ultraNightMode ? 0xF800 : 0xFA60;
    const uint16_t ULTRA_TEXT   = ultraNightMode ? 0xF800 : 0xFFFF;

    gfx->setTextColor(ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(78, 18);
    gfx->print("BLE REMOTE [VAULT >]");

    gfx->fillRoundRect(45, 48, 320, 30, 15, 0x1082);
    gfx->drawRoundRect(45, 48, 320, 30, 15, blePhoneConnected ? 0x07E0 : ULTRA_ORANGE);
    gfx->setTextColor(blePhoneConnected ? 0x07E0 : ULTRA_ORANGE);
    gfx->setTextSize(2);
    gfx->setCursor(66, 56);
    gfx->print(blePhoneConnected ? "● PAIRED: IPHONE/ANDROID" : "PAIR: Mochi Watch Ultra");

    gfx->fillRoundRect(24, 94, 362, 118, 24, ULTRA_ORANGE);
    gfx->setTextColor(0x0000);
    gfx->setTextSize(3);
    gfx->setCursor(74, 140);
    gfx->print("CAMERA SHUTTER");

    const char *mLabels[3] = {"<< PREV", "PLAY/II", "NEXT >>"};
    for (int i = 0; i < 3; i++) {
        int bx = 24 + i * 123;
        gfx->fillRoundRect(bx, 228, 115, 110, 20, 0x1082);
        gfx->drawRoundRect(bx, 228, 115, 110, 20, ULTRA_ORANGE);
        gfx->setTextColor(ULTRA_TEXT);
        gfx->setTextSize(2);
        gfx->setCursor(bx + 14, 275);
        gfx->print(mLabels[i]);
    }

    const char *vLabels[3] = {"VOL -", "FIND PHONE", "VOL +"};
    for (int i = 0; i < 3; i++) {
        int bx = 24 + i * 123;
        bool isFind = (i == 1);
        gfx->fillRoundRect(bx, 354, 115, 118, 20, isFind ? 0x3800 : 0x1082);
        gfx->drawRoundRect(bx, 354, 115, 118, 20, isFind ? 0xF800 : ULTRA_ORANGE);
        gfx->setTextColor(isFind ? 0xFFFF : ULTRA_TEXT);
        gfx->setTextSize(2);
        gfx->setCursor(bx + (isFind ? 6 : 26), 405);
        gfx->print(vLabels[i]);
    }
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
        loadTailscaleConfig();
        loadMochiBg();
        loadMochiStats();
        voiceRecBuf = (int16_t *)ps_malloc(VOICE_MAX_SAMPLES * sizeof(int16_t));

        Wire.begin(I2C_SDA, I2C_SCL);
        gfx->begin();
        gfx->setRotation(0);
        gfx->fillScreen(bgColor);
        pinMode(TP_INT, INPUT_PULLUP);
        pinMode(0, INPUT_PULLUP);
        initAudioHardware();
        initUniversalBlePhoneRemote();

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

        if (!screenSleeping && !isAxpCharging() && (millis() - lastInteractionMs > 300000UL)) {
            screenSleeping = true; resetMfaKeys(); hunterLidOpen = false;
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(0);
            amoled_bus->endWrite();
            gfx->fillScreen(0x0000);
            return;
        }
        if (screenSleeping) return;

        uint16_t activeColor = getActiveThemeColor();
        if (flashlightActive) {
            drawFlashlightScreen();
            return;
        }
        if (activeAppMode == APP_MENU && watchLocked && watchPinCode.length() == 4) {
            static unsigned long lastPinDraw = 0;
            if (millis() - lastPinDraw > 180) { lastPinDraw = millis(); drawPasscodeLockScreen(activeColor); }
            return;
        }
        if (activeAppMode == APP_MENU) {
            static unsigned long lastMenuDraw = 0;
            if (millis() - lastMenuDraw > 220) {
                lastMenuDraw = millis();
                drawMainMenu(activeColor);
            }
            return;
        }
        if (activeAppMode == APP_POCKET) {
            static unsigned long lastPktDraw = 0;
            if (millis() - lastPktDraw > 250) { lastPktDraw = millis(); drawPocketWatchScreen(); }
            return;
        }
        if (activeAppMode == APP_CLOCK || clockModeActive) {
            static unsigned long lastClockDraw = 0;
            if (millis() - lastClockDraw > 500) {
                lastClockDraw = millis();
                drawDeskClockAndPomodoro(activeColor);
            }
            return;
        }
        if (activeAppMode == APP_ORACLE || oracleModeActive) {
            static unsigned long lastOracleDraw = 0;
            if (millis() - lastOracleDraw > 250) {
                lastOracleDraw = millis();
                drawOracleScreen(activeColor);
            }
            return;
        }
        if (activeAppMode == APP_PONG || pongModeActive) {
            drawNeonPong(activeColor);
            return;
        }
        if (activeAppMode == APP_MATRIX) {
            static unsigned long lastMatDraw = 0;
            if (millis() - lastMatDraw > 75) {
                lastMatDraw = millis();
                drawMatrixRain(activeColor);
            }
            return;
        }
        if (activeAppMode == APP_LEVEL) {
            static unsigned long lastLvlDraw = 0;
            if (millis() - lastLvlDraw > 60) {
                lastLvlDraw = millis();
                drawSpiritLevel(activeColor);
            }
            return;
        }
        if (activeAppMode == APP_BREATHE) {
            static unsigned long lastBrDraw = 0;
            if (millis() - lastBrDraw > 50) {
                lastBrDraw = millis();
                drawBreathingPacer(activeColor);
            }
            return;
        }
        if (activeAppMode == APP_PIANO) {
            static unsigned long lastPnDraw = 0;
            if (millis() - lastPnDraw > 60) {
                lastPnDraw = millis();
                drawTouchPiano(activeColor);
            }
            return;
        }

        const int offsetY = 65;
        for (int y = 0; y < 64; y++) {
            uint8_t page = y >> 3;
            uint8_t bitMask = 1 << (y & 7);
            int dstX = 0;
            for (int x = 0; x < 128; x++) {
                bool on = (tileBuf[(page * 128) + x] & bitMask) != 0;
                uint16_t c = on ? activeColor : bgColor;
                int w = ((x % 5) == 0) ? 4 : 3;
                for (int i = 0; i < w && dstX < 410; i++) lineBuf[dstX++] = c;
            }
            int h = ((y % 3) == 0) ? 4 : 3;
            int yPos = offsetY + (y * 3) + (y / 3);
            for (int row = 0; row < h; row++) {
                int screenY = yPos + row;
                if (wallpaperActive && wallpaperBuf) {
                    uint16_t *wpRow = wallpaperBuf + (screenY * 410);
                    static uint16_t compRow[410];
                    for (int px = 0; px < 410; px++) {
                        compRow[px] = (lineBuf[px] != bgColor) ? lineBuf[px] : wpRow[px];
                    }
                    gfx->draw16bitRGBBitmap(0, screenY, compRow, 410, 1);
                } else {
                    gfx->draw16bitRGBBitmap(0, screenY, lineBuf, 410, 1);
                }
            }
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

            unsigned long now = millis();

            // 1. Offline 3-Axis Step Counter (peak magnitude > 1.28g)
            float mag = sqrtf(cx * cx + cy * cy + cz * cz);
            if (mag > 1.28f && (now - lastStepMs > 320)) {
                lastStepMs = now;
                dailySteps++;
                if ((dailySteps % 25) == 0) {
                    mochiPrefs.begin("mochi_stats", false);
                    mochiPrefs.putUInt("steps", dailySteps);
                    mochiPrefs.end();
                }
            }

            // Pull-From-Pocket Auto-Wake onto Railway Pocket-Watch Face
            if (cy < -0.65f) {
                wasUpsideDownInPocket = true;
            } else if (wasUpsideDownInPocket && cy > 0.30f && screenSleeping) {
                wasUpsideDownInPocket = false;
                screenSleeping = false;
                lastInteractionMs = now;
                activeAppMode = APP_POCKET; hunterLidOpen = false;
                amoled_bus->beginWrite();
                amoled_bus->writeCommand(0x51);
                amoled_bus->write(amoledBrightness);
                amoled_bus->endWrite();
                gfx->fillScreen(0x0000);
                if (pocketChimeEnabled) playMochiChirp(880, 1175, 35);
                return;
            }

            // 2. Smart Raise-to-Wake: lifting wrist into viewing angle wakes onto Watch Face
            bool wristViewingAngle = (cz > 0.55f && fabs(cy) < 0.65f);
            if (!wristViewingAngle) {
                wristWasDown = true;
            } else if (wristWasDown && screenSleeping) {
                wristWasDown = false;
                screenSleeping = false;
                lastInteractionMs = now;
                activeAppMode = APP_CLOCK;
                amoled_bus->beginWrite();
                amoled_bus->writeCommand(0x51);
                amoled_bus->write(amoledBrightness);
                amoled_bus->endWrite();
                gfx->fillScreen(0x0000);
                return;
            }

            if (dx + dy > 0.45f) {
                if (screenSleeping) {
                    screenSleeping = false;
                    amoled_bus->beginWrite();
                    amoled_bus->writeCommand(0x51);
                    amoled_bus->write(amoledBrightness);
                    amoled_bus->endWrite();
                }
                lastInteractionMs = now;
            }

            if (dx + dy > 0.12f) {
                lastMotionMs = now;
            } else if (!watchLocked && watchPinCode.length() == 4 && lastMotionMs > 0 && (now - lastMotionMs > 120000UL)) {
                watchLocked = true;
                enteredPin = "";
                if (activeAppMode == APP_MENU) activeAppMode = APP_AVATAR;
            }

            // 3. Wrist-Flick Shake: Oracle answer or customizable 1-handed Wrist-Twist Shortcut
            if (dx + dy > 1.45f) {
                static unsigned long lastShakeReact = 0;
                if (now - lastShakeReact > 1100) {
                    lastShakeReact = now;
                    if (activeAppMode == APP_VAULT && countMfaKeys() < 2) {
                        if (!mfaKeyGestureOk) {
                            mfaKeyGestureOk = true;
                            playMochiChirp(980, 1480, 45);
                        }
                    } else if (activeAppMode == APP_ORACLE || oracleModeActive) {
                        triggerOracleShake();
                    } else if (wristTwistAction == 1) {
                        voiceVoxEnabled = !voiceVoxEnabled;
                        voiceListeningNow = voiceVoxEnabled;
                        playMochiChirp(voiceVoxEnabled ? 980 : 520, voiceVoxEnabled ? 1320 : 380, 45);
                    } else if (wristTwistAction == 2) {
                        flashlightActive = !flashlightActive;
                        amoled_bus->beginWrite(); amoled_bus->writeCommand(0x51); amoled_bus->write(flashlightActive ? 255 : amoledBrightness); amoled_bus->endWrite();
                        gfx->fillScreen(flashlightActive ? 0xFFFF : bgColor);
                    } else if (wristTwistAction == 3) {
                        activeAppMode = (activeAppMode == APP_CLOCK) ? APP_AVATAR : APP_CLOCK;
                        gfx->fillScreen(0x0000);
                    } else if (activeAppMode != APP_AVATAR) {
                        activeAppMode = APP_AVATAR;
                        clockModeActive = false;
                        pongModeActive = false;
                        gfx->fillScreen(bgColor);
                        playMochiChirp(980, 660, 40);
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
    static unsigned long touchDownMs = 0;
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
            touchDownMs = millis();

            if (activeAppMode == APP_PIANO) {
                int keyIdx = constrain((tx - 12) / 49, 0, 7);
                const int scaleFreqs[8] = {262, 294, 330, 349, 392, 440, 494, 523};
                pianoActiveKey = keyIdx;
                pianoKeyMs = millis();
                playSingleTone(scaleFreqs[keyIdx], 90);
            }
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

        if (maxFingers >= 3) {
            // Palm-Cover Screen to Sleep & Mute Immediately
            screenSleeping = true; resetMfaKeys(); hunterLidOpen = false;
            ultraSirenActive = false;
            flashlightActive = false;
            amoled_bus->beginWrite();
            amoled_bus->writeCommand(0x51);
            amoled_bus->write(0);
            amoled_bus->endWrite();
            gfx->fillScreen(0x0000);
            return 0;
        } else if (maxFingers == 2) {
            if (millis() - touchDownMs > 750) {
                flashlightActive = !flashlightActive;
                sosBeaconActive = false;
                amoled_bus->beginWrite();
                amoled_bus->writeCommand(0x51);
                amoled_bus->write(flashlightActive ? 255 : amoledBrightness);
                amoled_bus->endWrite();
                gfx->fillScreen(flashlightActive ? 0xFFFF : bgColor);
            } else {
                voiceVoxEnabled = !voiceVoxEnabled;
                voiceListeningNow = voiceVoxEnabled;
                playMochiChirp(voiceVoxEnabled ? 980 : 520, voiceVoxEnabled ? 1320 : 380, 45);
            }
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

            if (flashlightActive) {
                sosBeaconActive = !sosBeaconActive;
            } else if (tapStreak >= 2) {
                resetMfaKeys(); hunterLidOpen = false;
        activeAppMode = (activeAppMode == APP_MENU) ? APP_AVATAR : APP_MENU;
                clockModeActive = false;
                oracleModeActive = false;
                pongModeActive = false;
                gfx->fillScreen(bgColor);
                playMochiChirp(880, 1200, 35);
                tapStreak = 0;
            } else if (activeAppMode == APP_MENU && watchLocked && watchPinCode.length() == 4) {
                if (lastY >= 95) {
                    int col = constrain((lastX - 25) / 120, 0, 2);
                    int row = constrain((lastY - 95) / 86, 0, 3);
                    int idx = row * 3 + col;
                    const char *digits[12] = {"1","2","3","4","5","6","7","8","9","C","0","B"};
                    char k = digits[idx][0];
                    playSingleTone(880, 25);
                    if (k == 'C') {
                        enteredPin = "";
                    } else if (k == 'B') {
                        if (enteredPin.length() > 0) enteredPin.remove(enteredPin.length() - 1);
                    } else if (enteredPin.length() < 4) {
                        enteredPin += k;
                        if (enteredPin.length() == 4) {
                            if (enteredPin == watchPinCode) {
                                watchLocked = false;
                                mfaKeyPinOk = true;
                                enteredPin = "";
                                playMochiChirp(980, 1480, 45);
                                gfx->fillScreen(0x0000);
                            } else {
                                enteredPin = "";
                                playMochiChirp(320, 220, 70);
                            }
                        }
                    }
                }
            } else if (activeAppMode == APP_MENU) {
                if (ultraSirenActive) {
                    ultraSirenActive = false;
                    gfx->fillScreen(0x0000);
                } else {
                    if (lastY < 42 && lastX >= 110 && lastX <= 295) {
                        ultraNightManual = true;
                        ultraNightMode = !ultraNightMode;
                        playMochiChirp(740, 980, 30);
                    } else if (lastY >= 44 && lastY <= 86) {
                        if (lastX < 140) {
                            flashlightActive = true;
                            sosBeaconActive = false;
                            amoled_bus->beginWrite();
                            amoled_bus->writeCommand(0x51);
                            amoled_bus->write(255);
                            amoled_bus->endWrite();
                            gfx->fillScreen(0xFFFF);
                        } else if (lastX < 268) {
                            ultraSirenActive = true;
                        } else {
                            soundMuted = !soundMuted;
                            if (!soundMuted) playMochiChirp(880, 1200, 35);
                        }
                    } else if (lastY >= 90) {
                        int col = (lastX >= 205) ? 1 : 0;
                        int row = constrain((lastY - 94) / 98, 0, 3);
                        int idx = row * 2 + col;
                        MochiAppMode targets[8] = {
                            APP_AVATAR, APP_CLOCK, APP_ORACLE, APP_PONG,
                            APP_MATRIX, APP_LEVEL, APP_BREATHE, APP_PIANO
                        };
                        activeAppMode = targets[idx];
                        if (activeAppMode == APP_ORACLE) oracleAnswer = "SHAKE ME";
                        if (activeAppMode == APP_PONG) { pongScore = 0; pongBallX = 205; pongBallY = 140; }
                        gfx->fillScreen(bgColor);
                        playMochiChirp(740, 1180, 40);
                    }
                }
            } else if (activeAppMode == APP_POCKET) {
                if (!hunterLidOpen) {
                    hunterLidOpen = true;
                    playSingleTone(1480, 22);
                    delay(25);
                    playSingleTone(980, 35);
                    gfx->fillScreen(0x0000);
                } else {
                    pocketChimeEnabled = !pocketChimeEnabled;
                    playMochiChirp(pocketChimeEnabled ? 880 : 440, pocketChimeEnabled ? 1175 : 330, 40);
                }
            } else if (activeAppMode == APP_CLOCK || clockModeActive) {
                if (lastY < 340) {
                    activeAppMode = APP_POCKET; hunterLidOpen = false;
                    clockModeActive = false;
                    gfx->fillScreen(0x0000);
                    playMochiChirp(880, 1175, 35);
                } else {
                    pomodoroRunning = !pomodoroRunning;
                    if (pomodoroRunning) pomodoroStartMs = now;
                }
            }
        }
    }
    return 0;
}

static void pollPhysicalSideButtons() {
    static bool lastBootState = HIGH;
    static unsigned long lastBtnMs = 0;
    unsigned long now = millis();
    if (now - lastBtnMs < 220) return;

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
        if (activeAppMode == APP_VAULT && countMfaKeys() < 2) {
            if (!mfaKeyButtonOk) {
                mfaKeyButtonOk = true;
                playMochiChirp(1046, 1568, 45);
            }
            lastBootState = curBoot;
            return;
        }
        resetMfaKeys(); hunterLidOpen = false;
        activeAppMode = (activeAppMode == APP_MENU) ? APP_AVATAR : APP_MENU;
        clockModeActive = false;
        oracleModeActive = false;
        pongModeActive = false;
        gfx->fillScreen(bgColor);
        playMochiChirp(880, 1250, 35);
    }
    lastBootState = curBoot;

    Wire.beginTransmission(AXP2101_ADDR);
    Wire.write(0x49);
    if (Wire.endTransmission(false) == 0) {
        Wire.requestFrom(AXP2101_ADDR, 1);
        if (Wire.available()) {
            uint8_t irq = Wire.read();
            if (irq & 0x08) {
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
