#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <WiFi.h>
#include <esp_random.h>
#include <WebServer.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>

#include "BotclockQR.h"
#include "SetupPage.h"

#if !ARDUINO_USB_CDC_ON_BOOT
#error "Enable Tools > USB CDC On Boot for Botclock"
#endif

constexpr uint8_t TFT_SCLK = 9;  
constexpr uint8_t TFT_MOSI = 10; 
constexpr uint8_t TFT_RST  = 8;  
constexpr uint8_t TFT_DC   = 6;  
constexpr uint8_t TFT_CS   = 7;  
constexpr uint8_t TFT_BL   = 21; 
constexpr uint8_t BUZZER   = 20; 
constexpr uint8_t BUTTONS[] = {2, 3, 4, 5};
constexpr size_t BUTTON_COUNT = sizeof(BUTTONS) / sizeof(BUTTONS[0]);
constexpr uint8_t BACKLIGHT_ON = LOW;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t LONG_PRESS_MS = 800;
constexpr uint32_t RESET_HOLD_MS = 5000;
constexpr bool ACTIVE_BUZZER = false;
constexpr uint16_t BUZZER_FREQUENCY = 2000;

constexpr char firmwareVer[] = "1.0.0";
constexpr char ntpServer1[] = "pool.ntp.org";
constexpr char ntpServer2[] = "time.cloudflare.com";
constexpr char apName[] = "Botclock-Setup";
constexpr char timeZone[] = "GMT0BST,M3.5.0/1,M10.5.0/2";
constexpr uint32_t WIFI_TIMEOUT_MS = 15000;
constexpr uint32_t WIFI_RETRY_MS = 30000;
constexpr uint32_t HOTSPOT_GRACE_MS = 7000;
constexpr uint32_t SYNC_TIMEOUT_MS = 20000;
constexpr uint32_t SYNC_RETRY_MS = 60000;
constexpr time_t MIN_VALID_TIME = 1704067200;  

constexpr uint32_t ALARM_TIMEOUT_MS = 300000;
constexpr uint32_t SNOOZE_DURATION_MS = 9UL * 60 * 1000;
constexpr uint16_t alarmPattern[] = {
  150, 100,
  150, 100,
  150, 100,
  150, 700
};
constexpr size_t PATTERN_LENGTH = sizeof(alarmPattern) / sizeof(alarmPattern[0]);

constexpr uint16_t COLOUR_TIME = ST77XX_WHITE;
constexpr uint16_t COLOUR_ACCENT = ST77XX_CYAN;
constexpr uint16_t COLOUR_DATE = 0xBDF7;
constexpr uint16_t COLOUR_DIVIDER = 0x3186;
constexpr uint16_t COLOUR_BACKGROUND = ST77XX_BLACK;
constexpr uint32_t BLINK_INTERVAL_MS = 500;
constexpr uint32_t INFORMATION_TIMEOUT_MS = 10000;

const char* const DAYS[] = {
  "SUN", "MON", "TUE", "WED",
  "THU", "FRI", "SAT"
};

const char* const MONTHS[] = {
  "JAN", "FEB", "MAR", "APR",
  "MAY", "JUN", "JUL", "AUG",
  "SEP", "OCT", "NOV", "DEC"
};

const uint8_t bellIcon[] PROGMEM = {
  0b00000001, 0b10000000,
  0b00000001, 0b10000000,
  0b00000111, 0b11100000,
  0b00001100, 0b00110000,
  0b00011000, 0b00011000,
  0b00010000, 0b00001000,
  0b00010000, 0b00001000,
  0b00010000, 0b00001000,
  0b00010000, 0b00001000,
  0b00110000, 0b00001100,
  0b00100000, 0b00000100,
  0b01111111, 0b11111110,
  0b00000000, 0b00000000,
  0b00000011, 0b11000000,
  0b00000001, 0b10000000,
  0b00000000, 0b00000000
};

class Screen : public Adafruit_ST7789 {
  public:
  using Adafruit_ST7789::Adafruit_ST7789;
  void setOffsets(uint8_t col, uint8_t row) {
    _colstart = _colstart2 = col;
    _rowstart = _rowstart2 = row;
  }
};

struct ButtonState {
  bool rawPressed = false;
  bool pressed = false;
  uint32_t changedAt = 0;

  bool justPressed = false;
  bool justReleased = false;
  uint32_t pressedAt = 0;
};

struct Alarm {
  uint8_t hour = 7;
  uint8_t minute = 0;
  bool enabled = false;
};

enum class AlarmEditMode {
  None,
  Hours,
  Minutes
};

enum class WifiState {
  Idle,
  Requested,
  Connecting,
  Connected,
  Failed
};

enum class DisplayMode {
  Setup,
  SetTime,
  Connecting,
  Syncing,
  Clock,
  AlarmEditor,
  Ringing,
  Information,
  Unavailable
};

Screen tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);
WebServer server(80);
Preferences preferences;

ButtonState buttons[BUTTON_COUNT];
bool resetHolding = false;

WifiState wifiState = WifiState::Idle;
char apPassword[13];
String wifiSSID;
String wifiPassword;
bool hotspotActive = false;
bool saveCredentialsOnConnect = false;
bool haveSavedNetwork = false;
uint32_t connectionStartTime = 0;
uint32_t wifiFailedAt = 0;
uint32_t connectedTime = 0;

uint32_t syncStartedAt = 0;
bool syncTimedOut = false;
bool syncInProgress = false;
bool timeValid = false;
time_t currentTime = 0;
bool settingTime = false;
struct tm draftTime{};
uint8_t timeField = 0;
bool invalidDraft = false;

Alarm alarmSettings;
AlarmEditMode alarmEditMode = AlarmEditMode::None;
Alarm editingAlarm;
bool alarmRinging = false;
int lastAlarmDate = -1;  
uint32_t alarmStartedAt = 0;
size_t patternIndex = 0;
uint32_t patternStartedAt = 0;
bool snoozeActive = false;
uint32_t snoozeStartedAt = 0;

DisplayMode displayMode = DisplayMode::Setup;
bool redrawScreen = true;
bool clockNeedsUpdate = false;
bool alarmIndicatorNeedsUpdate = true;
uint32_t lastBlink = 0;
bool blinkVisible = true;
bool editorNeedsUpdate = false;
bool informationActive = false;
uint32_t informationStartedAt = 0;

void setup() {
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  for (uint8_t pin : BUTTONS) {
    pinMode(pin, INPUT_PULLUP);
  }

  Serial.begin(115200);
  setenv("TZ", timeZone, 1);
  tzset();
  loadAlarmSettings();
  printAlarmSettings();

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, !BACKLIGHT_ON);
  tft.init(76, 284);
  tft.setOffsets(82, 18);
  tft.invertDisplay(false);
  tft.setRotation(1); 
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(false);
  digitalWrite(TFT_BL, BACKLIGHT_ON);

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  haveSavedNetwork = loadWiFiCredentials();
  if (haveSavedNetwork) {
    Serial.println("Saved credentials found");
    WiFi.mode(WIFI_STA);
    wifiState = WifiState::Requested;
  } else {
    Serial.println("No saved credentials found");
    startHotspot();
  }

  Serial.println("Botclock ready");
}

void loop() {
  updateButtons();
  processControls();

  if (hotspotActive) {
    server.handleClient();
  }
  updateWiFi();

  updateTime();
  updateSnooze();
  updateBuzzer();
  updateHotspot();

  updateBlink();
  updateInformation();
  updateScreen();
}

void handleAbout() {
  char message[100];
  snprintf(message, sizeof(message),
  "BotClock firmware version %s. (c) Archie Mclellan 2026", firmwareVer);
  server.send(200, "text/plain", message);
}

void handleRoot() {
  server.send(200, "text/html", setupPage);
}

void handleConnect() {
  if (wifiState == WifiState::Connecting || wifiState == WifiState::Requested) {
    server.send(400, "text/plain", "Already connecting");
    return;
  }

  const String ssid = server.arg("ssid");
  const String password = server.arg("pass");
  if (ssid.isEmpty()) {
    server.send(400, "text/plain", "Missing network name");
    return;
  }
  if (password.isEmpty()) {
    server.send(400, "text/plain", "Missing network password");
    return;
  }

  wifiSSID = ssid;
  wifiPassword = password;
  saveCredentialsOnConnect = true;
  wifiState = WifiState::Requested;
  server.send(200, "text/plain", "Received network credentials");
}

void handleStatus() {
  const char* status = "idle";

  switch (wifiState) {

    case WifiState::Idle:
    status = "idle";
    break;

    case WifiState::Requested:
    case WifiState::Connecting:
    status = "connecting";
    break;

    case WifiState::Connected:
    status = "connected";
    break;

    case WifiState::Failed:
    status = "failed";
    break;

    default:
    status = "unknown";
    break;
  }

  char body[40];

  snprintf(body, sizeof(body),
  "{\"status\":\"%s\"}", status);

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

void startWebServer() {
  static bool routesRegistered = false;
  if (!routesRegistered) {
    server.on("/", HTTP_GET, handleRoot);
    server.on("/about", HTTP_GET, handleAbout);
    server.on("/connect", HTTP_POST, handleConnect);
    server.on("/status", HTTP_GET, handleStatus);

    routesRegistered = true;
  }

  server.begin();

  Serial.println("Web server started!");
}

bool loadWiFiCredentials() {

  if (!preferences.begin("wifi", true)) {
    return false;
  }

  wifiSSID = preferences.getString("ssid", "");
  wifiPassword = preferences.getString("pass", "");

  preferences.end();
  return wifiSSID.length() != 0;
}

void saveWiFiCredentials() {
  if (!preferences.begin("wifi", false)) {
    Serial.println("Could not open Wi-Fi preferences");
    return;
  }
  const bool saved = preferences.putString("ssid", wifiSSID) == wifiSSID.length() &&
  preferences.putString("pass", wifiPassword) == wifiPassword.length();
  preferences.end();
  if (!saved) Serial.println("Wi-Fi credentials were not fully saved");
}

void resetWifi() {
  if (!preferences.begin("wifi", false)) {
    Serial.println("Failed to open Preferences");
    return;
  }

  bool success = preferences.clear();
  preferences.end();

  if (success) {
    Serial.println("Wi-Fi credentials cleared");
    ESP.restart();
  } else {
    Serial.println("Failed to clear credentials");
  }
}

void generatePassword() {
  const char characters[] =
  "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

  for (size_t i = 0; i < sizeof(apPassword) - 1; i++) {
    int index = esp_random() % (sizeof(characters) - 1);
    apPassword[i] = characters[index];
  }

  apPassword[sizeof(apPassword) - 1] = '\0';
}

void startHotspot() {
  if (hotspotActive) {
    return;
  }
  WiFi.mode(WIFI_AP_STA);
  generatePassword();

  bool success = WiFi.softAP(apName, apPassword);

  if (success) {
    hotspotActive = true;
    Serial.println("Hotspot started!");
    Serial.println(WiFi.softAPIP());

    startWebServer();
  } else {
    Serial.println("Failed to start hotspot!");
  }
}

void stopHotspot() {
  server.stop();

  WiFi.mode(WIFI_STA);

  hotspotActive = false;

  Serial.println("Setup hotspot disabled");
}

void updateHotspot() {
  if (hotspotActive &&
  wifiState == WifiState::Connected &&
  millis() - connectedTime >= HOTSPOT_GRACE_MS) {

    stopHotspot();
  }
}

void updateWiFi() {
  
  if (wifiState == WifiState::Failed && haveSavedNetwork && !hotspotActive &&
  millis() - wifiFailedAt >= WIFI_RETRY_MS) {
    wifiState = WifiState::Requested;
  }

  if (wifiState == WifiState::Connected) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Wi-Fi connection lost");
      syncInProgress = false;
      wifiState = WifiState::Requested;
    }
    return;
  }

  if (wifiState == WifiState::Requested) {
    WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());
    connectionStartTime = millis();
    wifiState = WifiState::Connecting;
    Serial.println("Connecting to Wi-Fi...");
  }
  if (wifiState != WifiState::Connecting) return;

  if (WiFi.status() == WL_CONNECTED) {
    wifiState = WifiState::Connected;
    connectedTime = millis();
    if (saveCredentialsOnConnect) {
      saveWiFiCredentials();
      saveCredentialsOnConnect = false;
      haveSavedNetwork = true;
    }
    Serial.print("Wi-Fi connected. IP address: ");
    Serial.println(WiFi.localIP());
    startTimeSync();
    return;
  }

  if (millis() - connectionStartTime < WIFI_TIMEOUT_MS) return;
  WiFi.disconnect();
  wifiState = WifiState::Failed;
  wifiFailedAt = millis();
  syncInProgress = false;
  saveCredentialsOnConnect = false;
  Serial.println("Connection timed out");
  if (!hotspotActive && !haveSavedNetwork && !timeValid) startHotspot();
}

void startTimeSync() {
  
  configTzTime(timeZone, ntpServer1, ntpServer2);
  syncStartedAt = millis();
  syncInProgress = !timeValid && !syncTimedOut;
  Serial.println("NTP synchronisation started");
}

void updateTime() {
  static uint32_t lastCheck = 0;
  const uint32_t now = millis();

  if (now - lastCheck < 1000) {
    return;
  }

  lastCheck = now;
  const time_t actualTime = time(nullptr);
  if (actualTime < MIN_VALID_TIME) {
    timeValid = false;
    if (wifiState == WifiState::Connected) {
      if (now - syncStartedAt >= SYNC_TIMEOUT_MS) {
        syncInProgress = false;
        syncTimedOut = true;
      }
      if (now - syncStartedAt >= SYNC_RETRY_MS) startTimeSync();
    }
    return;
  }
  if (!timeValid) Serial.println("Clock ready");
  timeValid = true;
  syncInProgress = false;
  syncTimedOut = false;
  currentTime = actualTime;
  clockNeedsUpdate = true;
  checkAlarm();
}

int daysInMonth(int year, int month) {
  static const int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
  return lengths[month] + (month == 1 && leap);
}

void beginTimeEntry() {
  draftTime = {};
  if (!timeValid || !localtime_r(&currentTime, &draftTime)) {
    draftTime.tm_year = 126;
    draftTime.tm_mday = 1;
    draftTime.tm_hour = 12;
  }
  timeField = 0;
  invalidDraft = false;
  settingTime = true;
  redrawScreen = true;
}

void adjustTimeField(int step) {
  int &year = draftTime.tm_year;
  int &month = draftTime.tm_mon;
  int &day = draftTime.tm_mday;
  if (timeField == 0) year = 124 + (year - 124 + step + 76) % 76;
  if (timeField == 1) month = (month + step + 12) % 12;
  const int limit = daysInMonth(year + 1900, month);
  if (day > limit) day = limit;
  if (timeField == 2) day = 1 + (day - 1 + step + limit) % limit;
  if (timeField == 3) draftTime.tm_hour = (draftTime.tm_hour + step + 24) % 24;
  if (timeField == 4) draftTime.tm_min = (draftTime.tm_min + step + 60) % 60;
  invalidDraft = false;
  redrawScreen = true;
}

void handleTimeEntry(size_t index) {
  redrawScreen = true;
  if (index == 0) {
    settingTime = false;
    return;
  }
  if (index == 1 || index == 2) {
    adjustTimeField(index == 1 ? -1 : 1);
    return;
  }
  if (timeField < 4) {
    ++timeField;
    invalidDraft = false;
    return;
  }

  struct tm local = draftTime;
  local.tm_sec = 0;
  local.tm_isdst = -1;
  const time_t stamp = mktime(&local);
  
  struct timeval tv = {stamp, 0};
  if (stamp < MIN_VALID_TIME || local.tm_hour != draftTime.tm_hour ||
  local.tm_mday != draftTime.tm_mday || settimeofday(&tv, nullptr) != 0) {
    invalidDraft = true;
    timeField = 3;
    return;
  }
  currentTime = stamp;
  timeValid = true;
  syncInProgress = syncTimedOut = false;
  settingTime = false;
  clockNeedsUpdate = true;
  if (hotspotActive) stopHotspot();
  checkAlarm();
}

void updateButtons() {
  const uint32_t now = millis();
  for (size_t i = 0; i < BUTTON_COUNT; ++i) {
    ButtonState &button = buttons[i];
    button.justPressed = false;
    button.justReleased = false;
    const bool reading = digitalRead(BUTTONS[i]) == LOW;
    if (reading != button.rawPressed) {
      button.rawPressed = reading;
      button.changedAt = now;
    }
    if (reading != button.pressed &&
    now - button.changedAt >= DEBOUNCE_MS) {

      button.pressed = reading;

      if (button.pressed) {
        button.justPressed = true;
        button.pressedAt = now;
      } else {
        button.justReleased = true;
      }
    }
  }
}

void updateResetButton() {
  static uint32_t holdStart = 0;
  static int lastSeconds = -1;
  const uint32_t now = millis();
  const bool bothPressed = buttons[1].pressed && buttons[2].pressed;

  if (!bothPressed) {
    if (!resetHolding) return;
    resetHolding = false;
    lastSeconds = -1;
    redrawScreen = true;
    if (now - holdStart >= RESET_HOLD_MS) {
      resetWifi();
    }
    return;
  }

  if (!resetHolding) {
    holdStart = now;
    lastSeconds = -1;
    resetHolding = true;
  }

  const uint32_t elapsed = now - holdStart;
  const int secs = elapsed >= RESET_HOLD_MS ? 0 : (RESET_HOLD_MS - elapsed + 999) / 1000;
  if (secs == lastSeconds) return;
  lastSeconds = secs;

  tft.fillScreen(ST77XX_BLACK);
  if (secs > 0) {
    char message[25];
    snprintf(message, sizeof(message), "Reset Wi-Fi in %ds", secs);
    drawCenteredText(message, 2, COLOUR_TIME);
  } else {
    drawCenteredText("Release to reset", 2, COLOUR_TIME);
  }
}

void handleShortPress(size_t index) {
  if (settingTime && !resetHolding) {
    handleTimeEntry(index);
    return;
  }
  if (hotspotActive || resetHolding) {
    return;
  }

  if (alarmEditMode != AlarmEditMode::None) {
    switch (index) {
      case 0:
      cancelAlarmEditing();
      break;
      case 1:
      decreaseAlarmValue();
      break;
      case 2:
      increaseAlarmValue();
      break;
      case 3:
      confirmAlarmField();
      break;
    }
    return;
  }
  if (!timeValid) {
    return;
  }

  switch (index) {
    case 0:
    startAlarmEditing();
    break;
    case 3:
    toggleAlarm();
    break;
    default:
    break;
  }
}

void handleLongPress(size_t index) {
  if (resetHolding || alarmRinging || settingTime) {
    return;
  }

  if (alarmEditMode != AlarmEditMode::None) {
    return;
  }

  if (index == 0) {
    beginTimeEntry();
  } else if (index == 2 && !haveSavedNetwork && !hotspotActive) {
    startHotspot();
  } else if (index == 3 && !hotspotActive) {
    showInformation();
  }
}

void handleButtons() {
  
  static bool suppressResetButtons = false;
  if (resetHolding) {
    suppressResetButtons = true;
  }

  const uint32_t now = millis();
  for (size_t i = 0; i < BUTTON_COUNT; ++i) {
    const ButtonState &button = buttons[i];
    if (!button.justReleased) continue;
    if (suppressResetButtons && (i == 1 || i == 2)) continue;

    const uint32_t duration = now - button.pressedAt;
    if (duration >= LONG_PRESS_MS) {
      handleLongPress(i);
    } else {
      handleShortPress(i);
    }
  }

  if (!buttons[1].pressed && !buttons[2].pressed) {
    suppressResetButtons = false;
  }
}

void handleAlarmButtons() {
  if (buttons[3].justPressed) {
    dismissAlarm();
    return;
  }

  if (buttons[0].justPressed ||
  buttons[1].justPressed ||
  buttons[2].justPressed) {
    snoozeAlarm();
  }
}

void processControls() {
  static bool waitingForRelease = false;

  if (alarmRinging) {
    informationActive = false;
    waitingForRelease = true;
    resetHolding = false;
    handleAlarmButtons();
    return;
  }

  if (waitingForRelease) {
    for (size_t i = 0; i < BUTTON_COUNT; i++) {
      if (buttons[i].pressed) {
        return;
      }
    }

    waitingForRelease = false;
    return;
  }

  if (informationActive) {
    for (const ButtonState &button : buttons) {
      if (button.justPressed) {
        informationActive = false;
        redrawScreen = true;
        waitingForRelease = true;
        break;
      }
    }
    return;
  }

  updateResetButton();
  handleButtons();
}

void printAlarmSettings() {
  Serial.printf("Alarm: %02d:%02d | %s\n",
  alarmSettings.hour, alarmSettings.minute,
  alarmSettings.enabled ? "Enabled" : "Disabled");
}

bool setAlarmTime(int hour, int minute) {
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
    return false;
  }

  alarmSettings.hour = hour;
  alarmSettings.minute = minute;
  return true;
}

void loadAlarmSettings() {
  const Alarm defaults{};
  if (!preferences.begin("alarm", true)) {
    alarmSettings = defaults;
    Serial.println("Using default alarm settings");
    return;
  }

  const uint8_t hour = preferences.getUChar("hour", defaults.hour);
  const uint8_t minute = preferences.getUChar("minute", defaults.minute);
  const bool enabled = preferences.getBool("enabled", defaults.enabled);
  preferences.end();

  if (!setAlarmTime(hour, minute)) {
    alarmSettings = defaults;
    Serial.println("Invalid saved alarm time. Using defaults.");
    return;
  }
  alarmSettings.enabled = enabled;
}

void saveAlarmSettings() {
  if (!preferences.begin("alarm", false)) {
    Serial.println("Failed to open alarm preferences");
    return;
  }

  const bool saved = preferences.putUChar("hour", alarmSettings.hour) == 1 &&
  preferences.putUChar("minute", alarmSettings.minute) == 1 &&
  preferences.putBool("enabled", alarmSettings.enabled) == 1;
  preferences.end();
  if (!saved) Serial.println("Alarm settings were not fully saved");
}

void toggleAlarm() {
  alarmSettings.enabled = !alarmSettings.enabled;
  alarmIndicatorNeedsUpdate = true;
  if (!alarmSettings.enabled) {
    dismissAlarm();
  }
  saveAlarmSettings();
  printAlarmSettings();
}

void printEditingAlarm() {
  if (alarmEditMode == AlarmEditMode::None) return;
  const char* field = alarmEditMode == AlarmEditMode::Hours ? "Hours" : "Minutes";
  Serial.printf("Editing %s: %02d:%02d\n", field, editingAlarm.hour, editingAlarm.minute);
}

void startAlarmEditing() {
  if (alarmEditMode != AlarmEditMode::None) return;
  editingAlarm = alarmSettings;
  alarmEditMode = AlarmEditMode::Hours;

  redrawScreen = true;
  resetBlink();

  printEditingAlarm();
}

void switchAlarmField() {
  if (alarmEditMode == AlarmEditMode::Hours) {
    alarmEditMode = AlarmEditMode::Minutes;
  } else if (alarmEditMode == AlarmEditMode::Minutes) {
    alarmEditMode = AlarmEditMode::Hours;
  } else {
    return;
  }

  resetBlink();
  printEditingAlarm();
}

void confirmAlarmField() {
  if (alarmEditMode == AlarmEditMode::Hours) {
    alarmSettings.hour = editingAlarm.hour;

    saveAlarmSettings();
    switchAlarmField();
  } else if (alarmEditMode == AlarmEditMode::Minutes) {
    alarmSettings.minute = editingAlarm.minute;
    saveAlarmSettings();
    printAlarmSettings();
    alarmEditMode = AlarmEditMode::None;
    editorNeedsUpdate = false;
    redrawScreen = true;
  }
}

void cancelAlarmEditing() {
  if (alarmEditMode == AlarmEditMode::None) return;
  alarmEditMode = AlarmEditMode::None;
  editorNeedsUpdate = false;
  redrawScreen = true;

  Serial.println("Alarm editing cancelled");
}

void adjustAlarmValue(int step) {
  if (alarmEditMode == AlarmEditMode::Hours) {
    editingAlarm.hour = (editingAlarm.hour + 24 + step) % 24;
  } else if (alarmEditMode == AlarmEditMode::Minutes) {
    editingAlarm.minute = (editingAlarm.minute + 60 + step) % 60;
  } else {
    return;
  }

  resetBlink();
  printEditingAlarm();
}

void increaseAlarmValue() {
  adjustAlarmValue(1);
}

void decreaseAlarmValue() {
  adjustAlarmValue(-1);
}

void checkAlarm() {
  if (!timeValid ||
  !alarmSettings.enabled ||
  alarmRinging ||
  snoozeActive) {
    return;
  }

  struct tm timeInfo;
  if (!localtime_r(&currentTime, &timeInfo)) return;

  if (timeInfo.tm_hour != alarmSettings.hour ||
  timeInfo.tm_min != alarmSettings.minute) return;

  const int today = (timeInfo.tm_year + 1900) * 10000
  + (timeInfo.tm_mon + 1) * 100
  + timeInfo.tm_mday;
  if (lastAlarmDate == today) return;

  lastAlarmDate = today;
  triggerAlarm();
}

void triggerAlarm() {
  settingTime = false;
  alarmRinging = true;

  patternIndex = 0;
  alarmStartedAt = millis();
  patternStartedAt = alarmStartedAt;

  resetBlink();
  redrawScreen = true;

  buzzerOn();

  Serial.println("ALARM TRIGGERED!");
}

void dismissAlarm() {
  if (!alarmRinging && !snoozeActive) {
    return;
  }

  alarmRinging = false;
  snoozeActive = false;

  buzzerOff();
  redrawScreen = true;

  Serial.println("Alarm dismissed");
}

void snoozeAlarm() {
  if (!alarmRinging) {
    return;
  }

  alarmRinging = false;
  snoozeActive = true;
  snoozeStartedAt = millis();

  buzzerOff();
  redrawScreen = true;

  Serial.println("Alarm snoozed for 9 minutes");
}

void updateSnooze() {
  if (!snoozeActive) {
    return;
  }

  if (millis() - snoozeStartedAt >= SNOOZE_DURATION_MS) {
    snoozeActive = false;
    triggerAlarm();
  }
}

void buzzerOn() {
  if (ACTIVE_BUZZER) {
    digitalWrite(BUZZER, HIGH);
  } else {
    tone(BUZZER, BUZZER_FREQUENCY);
  }
}

void buzzerOff() {
  if (ACTIVE_BUZZER) {
    digitalWrite(BUZZER, LOW);
  } else {
    noTone(BUZZER);
  }
}

void updateBuzzer() {
  if (!alarmRinging) {
    return;
  }

  const uint32_t now = millis();

  if (now - alarmStartedAt >= ALARM_TIMEOUT_MS) {
    dismissAlarm();
    return;
  }

  if (now - patternStartedAt < alarmPattern[patternIndex]) {
    return;
  }

  patternStartedAt = now;

  patternIndex = (patternIndex + 1) % PATTERN_LENGTH;

  if (patternIndex % 2 == 0) {
    buzzerOn();
  } else {
    buzzerOff();
  }
}

DisplayMode getDisplayMode() {
  if (alarmRinging) {
    return DisplayMode::Ringing;
  }

  if (settingTime) return DisplayMode::SetTime;

  if (hotspotActive) {
    return DisplayMode::Setup;
  }

  if (informationActive) {
    return DisplayMode::Information;
  }

  if (alarmEditMode != AlarmEditMode::None) {
    return DisplayMode::AlarmEditor;
  }

  if (timeValid) {
    return DisplayMode::Clock;
  }

  if (wifiState == WifiState::Requested ||
  wifiState == WifiState::Connecting) {
    return DisplayMode::Connecting;
  }

  if (syncInProgress) {
    return DisplayMode::Syncing;
  }

  return DisplayMode::Unavailable;
}

const char* displayModeName(DisplayMode mode) {
  switch (mode) {
    case DisplayMode::Setup:       return "Setup";
    case DisplayMode::SetTime:     return "Set time";
    case DisplayMode::Connecting:  return "Connecting";
    case DisplayMode::Syncing:     return "Syncing";
    case DisplayMode::Clock:       return "Clock";
    case DisplayMode::AlarmEditor: return "Alarm editor";
    case DisplayMode::Ringing:     return "Ringing";
    case DisplayMode::Information: return "Information";
    case DisplayMode::Unavailable: return "Unavailable";
  }
  return "Unknown";
}

void updateScreen() {
  if (resetHolding && !alarmRinging) return;

  const DisplayMode newMode = getDisplayMode();
  const bool modeChanged = newMode != displayMode;
  const bool fullRedraw = modeChanged || redrawScreen;
  const bool updateClock =
  newMode == DisplayMode::Clock &&
  (clockNeedsUpdate || alarmIndicatorNeedsUpdate);

  const bool updateEditor =
  (newMode == DisplayMode::AlarmEditor ||
  newMode == DisplayMode::Ringing) &&
  editorNeedsUpdate;

  if (!fullRedraw && !updateClock && !updateEditor) {
    return;
  }

  if (modeChanged) {
    displayMode = newMode;
    Serial.print("Display mode: ");
    Serial.println(displayModeName(displayMode));
  }

  if (fullRedraw) {
    tft.fillScreen(ST77XX_BLACK);
  }

  redrawScreen = false;

  switch (displayMode) {
    case DisplayMode::SetTime:
    drawTimeEntry();
    break;
    case DisplayMode::Setup:
    drawQRCode();
    drawSetupText();
    break;

    case DisplayMode::Connecting:
    drawWaitingScreen("Connecting to Wi-Fi...");
    break;

    case DisplayMode::Syncing:
    drawWaitingScreen("Syncing...");
    break;

    case DisplayMode::Clock:
    drawClock(fullRedraw);
    clockNeedsUpdate = false;
    break;

    case DisplayMode::AlarmEditor:
    drawAlarmEditor();
    editorNeedsUpdate = false;
    break;

    case DisplayMode::Ringing:
    drawRingingScreen();
    editorNeedsUpdate = false;
    break;

    case DisplayMode::Information:
    drawInformationScreen();
    break;

    case DisplayMode::Unavailable:
    drawWaitingScreen(wifiState == WifiState::Connected ? "Waiting for time" : "Wi-Fi offline");
    break;
  }
}

void resetBlink() {
  blinkVisible = true;
  lastBlink = millis();
  editorNeedsUpdate = true;
}

void updateBlink() {
  if (alarmEditMode == AlarmEditMode::None && !alarmRinging) {
    return;
  }

  const uint32_t now = millis();

  if (now - lastBlink >= BLINK_INTERVAL_MS) {
    lastBlink = now;
    blinkVisible = !blinkVisible;
    editorNeedsUpdate = true;
  }
}

void showInformation() {
  informationActive = true;
  informationStartedAt = millis();
  redrawScreen = true;
}

void updateInformation() {
  if (informationActive && millis() - informationStartedAt >= INFORMATION_TIMEOUT_MS) {
    informationActive = false;
    redrawScreen = true;
  }
}

void drawTextAt(const char* text,
int size,
int centreX,
int centreY,
uint16_t colour) {

  tft.setTextSize(size);
  tft.setTextColor(colour, COLOUR_BACKGROUND);

  int16_t x1, y1;
  uint16_t w, h;

  tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  int x = centreX - (w / 2) - x1;
  int y = centreY - (h / 2) - y1;

  tft.setCursor(x, y);
  tft.print(text);
}

void drawCenteredText(const char* text, int size, uint16_t colour) {
  drawTextAt(text, size, tft.width() / 2, tft.height() / 2, colour);
}

void drawMainTime(const struct tm &timeInfo) {
  char timeText[6];

  snprintf(timeText, sizeof(timeText),
  "%02d:%02d",
  timeInfo.tm_hour,
  timeInfo.tm_min);

  drawTextAt(timeText, 6, 95, 38, COLOUR_TIME);
}

void drawSeconds(const struct tm &timeInfo) {
  char secondsText[3];
  snprintf(secondsText, sizeof(secondsText), "%02d", timeInfo.tm_sec);
  drawTextAt(secondsText, 3, 237, 36, COLOUR_ACCENT);
}

void drawClockDivider() {
  tft.drawFastVLine(190, 8, 60, COLOUR_DIVIDER);
}

void drawDate(const struct tm &timeInfo) {
  char dateText[11];

  snprintf(dateText, sizeof(dateText),
  "%s %02d %s",
  DAYS[timeInfo.tm_wday],
  timeInfo.tm_mday,
  MONTHS[timeInfo.tm_mon]);

  drawTextAt(dateText, 1, 237, 10, COLOUR_DATE);
}

void drawAlarmIndicator() {
  tft.fillRect(
  194, 52,
  90, 22,
  COLOUR_BACKGROUND
  );

  if (!alarmSettings.enabled) {
    return;
  }

  tft.drawBitmap(197, 54, bellIcon, 16, 16, COLOUR_ACCENT);

  char alarmText[8];
  snprintf(alarmText, sizeof(alarmText), "%02d:%02d",
  alarmSettings.hour, alarmSettings.minute);
  drawTextAt(alarmText, 2, 248, 62, COLOUR_ACCENT);
}

void drawClock(bool fullRedraw) {
  static int previousHour = -1;
  static int previousMinute = -1;
  static int previousSecond = -1;
  static int previousDay = -1;
  static int previousYear = -1;

  if (!timeValid) {
    return;
  }

  struct tm timeInfo;

  if (!localtime_r(&currentTime, &timeInfo)) {
    return;
  }

  if (fullRedraw ||
  timeInfo.tm_hour != previousHour ||
  timeInfo.tm_min != previousMinute) {

    drawMainTime(timeInfo);

    previousHour = timeInfo.tm_hour;
    previousMinute = timeInfo.tm_min;
  }

  if (fullRedraw ||
  timeInfo.tm_sec != previousSecond) {

    drawSeconds(timeInfo);

    previousSecond = timeInfo.tm_sec;
  }

  if (fullRedraw ||
  timeInfo.tm_yday != previousDay ||
  timeInfo.tm_year != previousYear) {

    drawDate(timeInfo);

    previousDay = timeInfo.tm_yday;
    previousYear = timeInfo.tm_year;
  }

  if (fullRedraw || alarmIndicatorNeedsUpdate) {
    drawAlarmIndicator();
    alarmIndicatorNeedsUpdate = false;
  }

  if (fullRedraw) {
    drawClockDivider();
  }
}

void drawQRCode() {
  String wifiData = "WIFI:T:WPA;S:";
  wifiData += apName;
  wifiData += ";P:";
  wifiData += apPassword;
  wifiData += ";;";

  QRCode qrcode;

  uint8_t qrcodeData[qrcode_getBufferSize(3)];

  int result = qrcode_initText(
  &qrcode,
  qrcodeData,
  3,
  ECC_LOW,
  wifiData.c_str()
  );

  if (result != 0) {
    Serial.println("QR generation failed!");
    return;
  }

  const int scale = 2;
  const int border = 4;

  const int qrSize = (qrcode.size + border * 2) * scale;

  int startX = 1;
  int startY = (tft.height() - qrSize) / 2;

  tft.fillRect(
  startX,
  startY,
  qrSize,
  qrSize,
  ST77XX_WHITE
  );

  for (int y = 0; y < qrcode.size; y++) {
    for (int x = 0; x < qrcode.size; x++) {
      if (qrcode_getModule(&qrcode, x, y)) {
        tft.fillRect(
        startX + (x + border) * scale,
        startY + (y + border) * scale,
        scale,
        scale,
        ST77XX_BLACK
        );
      }
    }
  }
}

void drawSetupText() {
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(84, 8);
  tft.print("Scan to set up");

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(84, 30);
  tft.print("Offline: hold SW1 to set time");
  tft.setCursor(84, 42);
  tft.print("After scanning, visit:");

  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(84, 55);
  tft.print(WiFi.softAPIP());
}

void drawWaitingScreen(const char* message) {
  drawTextAt(message, 2, 142, 24, COLOUR_TIME);
  drawTextAt("Hold SW1 to set time", 2, 142, 53, COLOUR_ACCENT);
}

void drawTimeEntry() {
  const char* labels[] = {"YEAR", "MONTH", "DAY", "HOUR", "MINUTE"};
  
  char value[64];
  snprintf(value, sizeof(value), "%02d/%02d/%04d  %02d:%02d",
  draftTime.tm_mday, draftTime.tm_mon + 1, draftTime.tm_year + 1900,
  draftTime.tm_hour, draftTime.tm_min);
  drawTextAt(invalidDraft ? "Check local time" : labels[timeField],
  2, 142, 12, invalidDraft ? ST77XX_RED : COLOUR_ACCENT);
  drawTextAt(value, 2, 142, 37, COLOUR_TIME);
  drawTextAt(timeField == 4 ? "1 Cancel    2 -    3 +    4 Save" :
  "1 Cancel    2 -    3 +    4 Next",
  1, 142, 63, COLOUR_DATE);
}

void drawInformationScreen() {
  tft.setTextSize(2);
  tft.setTextColor(COLOUR_TIME, COLOUR_BACKGROUND);

  bool connected = WiFi.status() == WL_CONNECTED;

  tft.setCursor(6, 2);
  tft.print("Wi-Fi: ");

  tft.setTextColor(
  connected ? ST77XX_GREEN : ST77XX_RED,
  COLOUR_BACKGROUND
  );

  tft.print(connected ? "Connected" : "Offline");

  tft.setTextColor(COLOUR_TIME, COLOUR_BACKGROUND);

  tft.setCursor(6, 21);
  tft.print("Signal: ");

  if (connected) {
    tft.print(WiFi.RSSI());
    tft.print(" dBm");
  } else {
    tft.print("--");
  }

  tft.setCursor(6, 40);
  tft.print("IP: ");

  if (connected) {
    tft.print(WiFi.localIP());
  } else {
    tft.print("--");
  }

  tft.setCursor(6, 59);
  tft.print("Firmware: ");

  tft.setTextColor(COLOUR_ACCENT, COLOUR_BACKGROUND);
  tft.print(firmwareVer);
}

void drawAlarmEditor() {
  char alarmText[8];
  snprintf(alarmText, sizeof(alarmText), "%02d:%02d", editingAlarm.hour, editingAlarm.minute);
  
  if (!blinkVisible) {
    const int start = alarmEditMode == AlarmEditMode::Hours ? 0 : 3;
    alarmText[start] = alarmText[start + 1] = ' ';
  }
  drawCenteredText(alarmText, 8, COLOUR_TIME);
}

void drawRingingScreen() {
  struct tm timeInfo;

  if (!localtime_r(&currentTime, &timeInfo)) {
    return;
  }

  char timeText[6];

  snprintf(timeText, sizeof(timeText),
  "%02d:%02d",
  timeInfo.tm_hour,
  timeInfo.tm_min);

  uint16_t colour = blinkVisible
  ? ST77XX_RED
  : ST77XX_WHITE;

  drawCenteredText(timeText, 8, colour);
}