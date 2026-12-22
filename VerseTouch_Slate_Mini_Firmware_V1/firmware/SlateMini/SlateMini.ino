/*
 * VerseTouch Slate Mini V1 — prototype firmware
 * ESP32-S3 N16R8 + ST7796 SPI display + optional DS3231 RTC
 * Wiring follows Slate_Mini_V1_Schematic.png.
 * Requires Arduino ESP32 core 3.x, Arduino_GFX_Library, RTClib and ArduinoJson 7.
 */
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <RTClib.h>
#include <Wire.h>
#include <esp_sntp.h>
#include <esp_system.h>
#include <sys/time.h>
#include <time.h>
#include <atomic>
#include <math.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
// Safe offline defaults: source can be compiled without private credentials.
static const char WIFI_SSID[] = "";
static const char WIFI_PASSWORD[] = "";
static const char ADMIN_PASSWORD[] = "";
static const char WEATHER_ROOT_CA[] = "";
#endif

// Schematic GPIO labels (not physical header pin numbers).
constexpr uint8_t TFT_SCLK = 12, TFT_MOSI = 11, TFT_MISO = 13;
constexpr uint8_t TFT_CS = 10, TFT_DC = 14, TFT_RST = 15;
constexpr uint8_t TFT_BL = 16, SD_CS = 17, RTC_SDA = 8, RTC_SCL = 9;
constexpr uint32_t WEATHER_INTERVAL = 15UL * 60 * 1000;
constexpr uint32_t WEATHER_RETRY = 60UL * 1000;
constexpr uint32_t WIFI_RETRY = 30UL * 1000;
constexpr time_t MIN_TIME = 1704067200; // 2024-01-01 UTC

Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCLK, TFT_MOSI, TFT_MISO);
Arduino_GFX *gfx = new Arduino_ST7796(bus, TFT_RST, 1, true);
RTC_DS3231 rtc;
WebServer server(80);
Preferences prefs;
std::atomic<bool> ntpEvent{false};
bool rtcPresent = false, ntpSeen = false, displayReady = false;
bool wifiWasConnected = false, webStarted = false, dirty = true;
bool weatherValid = false, weatherDue = true;
bool settingsReady = false;

String message = "Make today count.";
String city = "Lagos";
String timezone = "WAT-1"; // POSIX TZ: UTC+1
double latitude = 6.5244, longitude = 3.3792;
uint8_t brightness = 180;
float temperature = NAN;
int weatherCode = -1;
time_t weatherUpdated = 0;
uint32_t lastWifiAttempt = 0, lastWeatherAttempt = 0;
uint32_t nextWeatherDelay = WEATHER_INTERVAL;
String weatherStatus = "Waiting for Wi-Fi";
String csrfToken, lastScreenKey;

uint16_t color(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
String htmlEscape(const String &s) {
  String out;
  for (unsigned i = 0; i < s.length(); i++) {
    switch (s[i]) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += s[i];
    }
  }
  return out;
}
bool asciiText(const String &s, size_t maxLen) {
  if (!s.length() || s.length() > maxLen) return false;
  for (unsigned i = 0; i < s.length(); i++) {
    if (s[i] < 32 || s[i] > 126) return false;
  }
  return true;
}
bool parseNumber(const String &s, double &v) {
  if (!s.length()) return false;
  char *end;
  const char *start = s.c_str();
  v = strtod(start, &end);
  return end != start && *end == '\0' && isfinite(v);
}
void applyTZ() {
  setenv("TZ", timezone.c_str(), 1);
  tzset();
}
bool clockValid() { return time(nullptr) >= MIN_TIME; }

void loadSettings() {
  settingsReady = prefs.begin("slate", false);
  if (!settingsReady) {
    Serial.println("NVS unavailable; using defaults.");
    return;
  }
  message = prefs.getString("msg", message);
  city = prefs.getString("city", city);
  timezone = prefs.getString("tz", timezone);
  latitude = prefs.getDouble("lat", latitude);
  longitude = prefs.getDouble("lon", longitude);
  brightness = constrain(prefs.getUChar("bright", brightness), 15, 255);
}
bool saveSettings() {
  if (!settingsReady) return false;
  bool ok = true;
  ok &= prefs.putString("msg", message) > 0;
  ok &= prefs.putString("city", city) > 0;
  ok &= prefs.putString("tz", timezone) > 0;
  ok &= prefs.putDouble("lat", latitude) == sizeof(double);
  ok &= prefs.putDouble("lon", longitude) == sizeof(double);
  ok &= prefs.putUChar("bright", brightness) == sizeof(uint8_t);
  return ok;
}
void timeSynced(struct timeval *) { ntpEvent.store(true); }
void startNTP() {
  sntp_set_time_sync_notification_cb(timeSynced);
  configTzTime(timezone.c_str(), "pool.ntp.org", "time.cloudflare.com");
}
void setupRTC() {
  Wire.begin(RTC_SDA, RTC_SCL, 100000);
  rtcPresent = rtc.begin(&Wire);
  if (!rtcPresent) {
    Serial.println("RTC absent; NTP will set time.");
    return;
  }
  if (!rtc.lostPower()) {
    DateTime dt = rtc.now(); // RTC deliberately stores UTC, not local time.
    if (dt.isValid() && dt.unixtime() >= MIN_TIME) {
      timeval tv{(time_t)dt.unixtime(), 0};
      settimeofday(&tv, nullptr);
    }
  }
}
void serviceClock() {
  if (!ntpEvent.exchange(false)) return;
  ntpSeen = true;
  time_t now = time(nullptr);
  if (rtcPresent && now >= MIN_TIME && now < 4102444800LL) {
    rtc.adjust(DateTime((uint32_t)now));
  }
  dirty = true;
}

const char *weatherName(int code) {
  if (code == 0) return "Clear";
  if (code == 1 || code == 2) return "Partly cloudy";
  if (code == 3) return "Overcast";
  if (code == 45 || code == 48) return "Fog";
  if (code >= 51 && code <= 57) return "Drizzle";
  if (code >= 61 && code <= 67) return "Rain";
  if (code >= 71 && code <= 77) return "Snow";
  if (code >= 80 && code <= 82) return "Showers";
  if (code == 85 || code == 86) return "Snow showers";
  if (code >= 95 && code <= 99) return "Thunderstorm";
  return "Unknown";
}
bool fetchWeather() {
  if (!clockValid()) { weatherStatus = "Waiting for clock"; return false; }
  if (strlen(WEATHER_ROOT_CA) == 0) { weatherStatus = "Add weather CA"; return false; }
  // HTTPS certificate verification intentionally cannot be disabled.
  WiFiClientSecure client;
  client.setCACert(WEATHER_ROOT_CA);
  client.setHandshakeTimeout(8);
  HTTPClient http;
  String url = "https://api.open-meteo.com/v1/forecast?latitude=";
  url += String(latitude, 4);
  url += "&longitude=" + String(longitude, 4);
  url += "&current=temperature_2m,weather_code&temperature_unit=celsius";
  if (!http.begin(client, url)) { weatherStatus = "Weather connection"; return false; }
  http.setConnectTimeout(5000);
  http.setTimeout(5000);
  http.useHTTP10(true);
  int status = http.GET();
  if (status != 200) {
    Serial.printf("Weather HTTP status: %d\n", status);
    weatherStatus = "Weather unavailable";
    http.end(); return false;
  }
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getStream());
  http.end();
  if (error || !doc["current"]["temperature_2m"].is<float>() ||
      !doc["current"]["weather_code"].is<int>()) {
    weatherStatus = "Invalid weather data"; return false;
  }
  float t = doc["current"]["temperature_2m"].as<float>();
  int code = doc["current"]["weather_code"].as<int>();
  if (!isfinite(t) || t < -100 || t > 70 || code < 0 || code > 99) {
    weatherStatus = "Invalid weather data"; return false;
  }
  temperature = t;
  weatherCode = code;
  weatherUpdated = time(nullptr);
  weatherValid = true;
  weatherStatus = "Updated";
  return true;
}
void serviceWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!weatherDue && (uint32_t)(millis() - lastWeatherAttempt) < nextWeatherDelay) return;
  weatherDue = false;
  bool success = fetchWeather();
  lastWeatherAttempt = millis();
  nextWeatherDelay = success ? WEATHER_INTERVAL : WEATHER_RETRY;
  dirty = true;
}

void textAt(int x, int y, const String &text, uint8_t size, uint16_t fg) {
  gfx->setTextSize(size);
  gfx->setTextColor(fg);
  gfx->setCursor(x, y);
  gfx->print(text);
}
String localFormat(time_t epoch, const char *format) {
  struct tm tmLocal;
  char buf[40];
  if (!localtime_r(&epoch, &tmLocal) || !strftime(buf, sizeof(buf), format, &tmLocal)) return "--";
  return String(buf);
}
void drawWeatherIcon(int x, int y, int code) {
  uint16_t sun = color(255, 203, 82), cloud = color(204, 224, 245);
  if (code >= 0 && code <= 2) gfx->fillCircle(x+20, y+14, 13, sun);
  if (code != 0) {
    gfx->fillCircle(x+7,y+27,10,cloud);
    gfx->fillCircle(x+18,y+21,13,cloud);
    gfx->fillCircle(x+32,y+27,10,cloud);
    gfx->fillRoundRect(x-2,y+25,45,12,6,cloud);
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82) || code >= 95) {
      for (int i=0;i<3;i++) gfx->drawLine(x+7+i*13,y+40,x+3+i*13,y+49,color(111,190,255));
    }
  }
}
void renderScreen() {
  if (!displayReady) return;
  time_t now = time(nullptr);
  bool valid = clockValid(), wifi = WiFi.status() == WL_CONNECTED;
  String clock = valid ? localFormat(now, "%H:%M") : "--:--";
  String date = valid ? localFormat(now, "%a, %d %b") : "Clock not synced";
  bool stale = weatherValid && (!wifi || weatherStatus != "Updated" ||
                               now < weatherUpdated || now-weatherUpdated > 1800);
  String key = clock + "|" + String(wifi) + "|" + String(stale) + "|" + weatherStatus;
  if (!dirty && key == lastScreenKey) return;
  lastScreenKey = key; dirty = false;

  uint16_t bg=color(10,28,55), card=color(19,46,87);
  uint16_t white=color(245,249,255), muted=color(154,190,228), accent=color(114,184,248);
  gfx->fillScreen(bg);
  gfx->setTextWrap(false);
  textAt(20,16,"VERSETOUCH",2,accent);
  textAt(385,16,"SLATE",2,muted);
  gfx->drawFastHLine(20,42,440,card);
  textAt(22,65,clock,7,white);
  textAt(24,132,date,2,muted);
  textAt(24,158,ntpSeen ? "NTP clock" : (valid ? "RTC clock" : "Awaiting sync"),1,muted);
  gfx->drawFastVLine(254,55,115,card);

  if (weatherValid) {
    drawWeatherIcon(270,58,weatherCode);
    textAt(320,66,String(temperature,0)+" C",3,white);
    textAt(270,116,city,2,muted);
    textAt(270,138,weatherName(weatherCode),1,white);
    textAt(270,155,(stale ? "Stale " : "Fetched ") + localFormat(weatherUpdated,"%H:%M"),1,muted);
  } else {
    textAt(270,68,"-- C",3,white);
    textAt(270,116,city,2,muted);
    textAt(270,146,weatherStatus,1,muted);
  }
  textAt(270,174,"Weather: Open-Meteo",1,muted);
  gfx->fillRoundRect(20,190,440,96,12,card);
  textAt(34,202,"YOUR MESSAGE",1,accent);
  // 33 characters fit at text size 2. Wrap without losing any characters.
  int cut = message.length() > 33 ? 33 : message.length();
  if (message.length() > 33) {
    int space = message.lastIndexOf(' ',cut);
    if (space > 0 && message.length()-space-1 <= 33) cut = space;
  }
  String line1=message.substring(0,cut), line2=message.substring(cut);
  line2.trim();
  textAt(34,224,line1,2,white);
  if (line2.length()) textAt(34,249,line2,2,white);
  String footer = wifi ? (webStarted ? "Settings: http://" + WiFi.localIP().toString() : "Wi-Fi connected; editor disabled") : "Wi-Fi offline";
  textAt(20,301,footer,1,muted);
}

bool authorize() {
  if (!server.authenticate("admin", ADMIN_PASSWORD)) {
    server.requestAuthentication(DIGEST_AUTH,"SlateMini"); return false;
  }
  return true;
}
void showSettings() {
  if (!authorize()) return;
  String page = R"HTML(<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<meta charset="utf-8"><title>Slate Mini Settings</title><style>
*{box-sizing:border-box}body{font:16px system-ui;background:#e8f1fa;color:#142c43;margin:0;padding:24px}
main{max-width:520px;margin:auto;background:white;padding:24px;border-radius:18px}label{display:block;margin-top:16px;font-weight:600}input,textarea,button{width:100%;padding:10px;margin-top:6px;font:inherit;border:1px solid #a6bcd0;border-radius:8px}button{background:#204f80;color:white;border:0;margin-top:22px}
</style></head><body><main><small>VERSETOUCH</small><h1>Slate Mini</h1>
<p>Change the message, weather location, time zone or brightness.</p><form method="post" action="/save">)HTML";
  page += "<input type='hidden' name='token' value='"+csrfToken+"'>";
  page += "<label>Message (max 60 ASCII characters)</label><textarea name='msg' maxlength='60' required>"+htmlEscape(message)+"</textarea>";
  page += "<label>City display name</label><input name='city' maxlength='15' required value='"+htmlEscape(city)+"'>";
  page += "<label>Latitude</label><input type='number' step='any' min='-90' max='90' name='lat' required value='"+String(latitude,4)+"'>";
  page += "<label>Longitude</label><input type='number' step='any' min='-180' max='180' name='lon' required value='"+String(longitude,4)+"'>";
  page += "<label>POSIX time zone</label><input name='tz' maxlength='64' required value='"+htmlEscape(timezone)+"'><small>Lagos: WAT-1; UTC: UTC0; London: GMT0BST,M3.5.0/1,M10.5.0/2</small>";
  page += "<label>Brightness (15-255)</label><input type='range' min='15' max='255' name='bright' value='"+String(brightness)+"'>";
  page += "<button>Save settings</button></form></main></body></html>";
  server.sendHeader("Cache-Control","no-store");
  server.sendHeader("X-Frame-Options","DENY");
  server.send(200,"text/html; charset=utf-8",page);
}
void updateSettings() {
  if (!authorize()) return;
  if (server.arg("token") != csrfToken) { server.send(403,"text/plain","Invalid form token."); return; }
  String newMsg=server.arg("msg"), newCity=server.arg("city"), newTz=server.arg("tz");
  newMsg.trim(); newCity.trim(); newTz.trim();
  double lat, lon, level;
  if (!asciiText(newMsg,60) || !asciiText(newCity,15) || !asciiText(newTz,64) ||
      !parseNumber(server.arg("lat"),lat) || lat < -90 || lat > 90 ||
      !parseNumber(server.arg("lon"),lon) || lon < -180 || lon > 180 ||
      !parseNumber(server.arg("bright"),level) || level < 15 || level > 255 || floor(level)!=level) {
    server.send(400,"text/plain","Invalid or out-of-range settings."); return;
  }
  bool locationChanged = city != newCity || fabs(latitude-lat)>0.00001 || fabs(longitude-lon)>0.00001;
  message=newMsg; city=newCity; timezone=newTz; latitude=lat; longitude=lon; brightness=(uint8_t)level;
  applyTZ();
  analogWrite(TFT_BL,brightness);
  if (locationChanged) { weatherValid=false; weatherStatus="Waiting for weather"; weatherDue=true; }
  dirty=true;
  if (!saveSettings()) { server.send(500,"text/plain","Settings applied, but persistent save failed. Check serial output."); return; }
  server.sendHeader("Location","/");
  server.send(303,"text/plain","");
}
void setupWeb() {
  if (strlen(ADMIN_PASSWORD) < 12 || strcmp(ADMIN_PASSWORD,"YOUR_UNIQUE_12_CHAR_OR_LONGER_PASSWORD")==0) {
    Serial.println("Editor disabled: set a unique admin password of 12+ characters.");
    return;
  }
  char token[33];
  snprintf(token,sizeof(token),"%08lx%08lx%08lx%08lx",
      (unsigned long)esp_random(),(unsigned long)esp_random(),
      (unsigned long)esp_random(),(unsigned long)esp_random());
  csrfToken=token;
  server.on("/",HTTP_GET,showSettings);
  server.on("/save",HTTP_POST,updateSettings);
  server.onNotFound([](){ server.send(404,"text/plain","Not found"); });
  server.begin(); webStarted=true;
}
void serviceWiFi() {
  if (strlen(WIFI_SSID)==0) return;
  bool connected = WiFi.status()==WL_CONNECTED;
  if (connected && !wifiWasConnected) {
    Serial.print("Slate Mini IP: "); Serial.println(WiFi.localIP());
    startNTP();
    if (!webStarted) setupWeb();
    weatherDue=true; dirty=true;
  } else if (!connected && wifiWasConnected) {
    dirty=true; weatherStatus="Wi-Fi offline";
  }
  if (!connected && (uint32_t)(millis()-lastWifiAttempt)>=WIFI_RETRY) {
    lastWifiAttempt=millis(); WiFi.reconnect();
  }
  wifiWasConnected=connected;
}
void setup() {
  Serial.begin(115200);
  pinMode(SD_CS,OUTPUT); digitalWrite(SD_CS,HIGH);
  pinMode(TFT_BL,OUTPUT); digitalWrite(TFT_BL,LOW);
  displayReady=gfx->begin(20000000); // conservative 20 MHz SPI
  if (!displayReady) Serial.println("Display init failed.");
  loadSettings();
  if (displayReady) analogWrite(TFT_BL,brightness);
  applyTZ();
  setupRTC();
  if (strlen(WIFI_SSID)) {
    WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
    lastWifiAttempt=millis();
  } else {
    Serial.println("No Wi-Fi configured. Add secrets.h to enable online features.");
    weatherStatus="No Wi-Fi configured";
  }
  renderScreen();
}
void loop() {
  serviceWiFi();
  serviceClock();
  if (webStarted && WiFi.status()==WL_CONNECTED) server.handleClient();
  renderScreen();
  serviceWeather();
  delay(20);
}
