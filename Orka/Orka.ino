#include <Adafruit_GFX.h>
#include <ArduinoJson.h>
#include <Adafruit_SSD1306.h>
#include <HTTPClient.h>
#include <Irisoled.h>
#include <IrisoledAnimation.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include "time.h"

// WIFI Credentials
String wifiName = "";
String wifiPassword = "";

// Variables and Characters
int i = 0;
int pageNumber = 0;
int delayedTime = 168;
bool isWifiSettings = true;
bool isInName = true;
int differentLetterSystem = 0;
char upperCaseLetters[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'Y', 'Z'};
char lowerCaseLetters[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'y', 'z'};
char punctuations[] =     {'!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_','-', '+', '=', ';', ':', '<', '>', ',', '.', '?', '\''};
char digits[] =           {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
Preferences prfc;

// URL Of the api
String url = "https://api.open-meteo.com/v1/forecast?timezone=auto&latitude=23.644&longitude=90.5984&forecast_days=1&hourly=&current=temperature_2m,weather_code,relative_humidity_2m,is_day,apparent_temperature";

// Weather info's
float temp = 0;
float apparentTemperature = 0;
float humidity = 0;
int isDay = 1;
int weatherCode = -1;

// Time urls
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 21600; 
const int daylightOffset_sec = 0;

// Timer Variables
unsigned long Duration = 0;
unsigned long startTime = 0;
bool running = false;

int timerHour = 0;
int timerMin = 0;
int timerSecond = 0;

int pointerOfTimer = 0;

// Icons
const unsigned char night_icon_8x8 [] PROGMEM = {0x1c, 0x30, 0x62,0x60, 0x64,  0x38, 0x1e,0x00};
const unsigned char day_icon_8x8 [] PROGMEM = {0x10,0x54, 0x38,0x7c, 0x38, 0x54, 0x10, 0x00};

// GPIO Pins
#define gpio16 16
#define gpio17 17
#define gpio18 18
#define gpio19 19
#define gpio23 23

#define RESET_PIN -1
#define SCREEN_HEIGHT 64
#define SCREEN_WIDTH 128
#define OLED_ADDRESS 0x3C

#define getFrameCount(array) (sizeof(array) / sizeof((array)[0]))
#define DurationOfAnim 2000

enum emotionalState 
{
  IDLE_Face,
  HAPPY_Face,
  SAD_Face,
  ANGRY_DisOriented_Face
};


emotionalState currentAnimation = IDLE_Face;

const uint16_t IdleFaceDelay[] = {100, 200, 300, 400, 500, 100, 100};
const unsigned char* IdleFace[] = {Irisoled::normal, Irisoled::blink, Irisoled::wink_left, Irisoled::wink_right, Irisoled::blink, Irisoled::normal};
IrisoledAnimation IdleFaceAnim(IdleFace, getFrameCount(IdleFace), IdleFaceDelay, DurationOfAnim, true);

const uint16_t HappyFaceDelay[] = {100, 1500, 3450, 500};
const unsigned char* HappyFace[] = {Irisoled::normal, Irisoled::happy, Irisoled::excited, Irisoled::happy, Irisoled::normal};
IrisoledAnimation happyFaceAnim(HappyFace, getFrameCount(HappyFace), HappyFaceDelay, DurationOfAnim, false);

const uint16_t SadFaceDelay[] = {1000, 1500, 450, 500};
const unsigned char* SadFace[] = {Irisoled::despair, Irisoled::sad, Irisoled::bored, Irisoled::normal};
IrisoledAnimation SadFaceAnim(SadFace, getFrameCount(SadFace), SadFaceDelay, DurationOfAnim, false);

const uint16_t AngryFaceDelay[] = {1000, 500, 1450, 2000, 100};
const unsigned char* AngryFace[] = {Irisoled::disoriented, Irisoled::disoriented, Irisoled::focused, Irisoled::furious, Irisoled::normal};
IrisoledAnimation AngryFaceAnim(AngryFace, getFrameCount(AngryFace), AngryFaceDelay, DurationOfAnim, false);

IrisoledAnimation* currentAnim = &IdleFaceAnim;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, RESET_PIN);


void OledMascot();
void draw_Clock();
void writeInMemory();
int getWeatherInfo();
void draw_weatherUI();
void Promodoro_timer();
void differentLetterSystemChanger();
void differentLetterSystemChanger2(String &obj);
void wifi_Interface(char i, String title = "Wi-Fi Name");

void setEmotion(IrisoledAnimation* nextAnim) {
  if (currentAnim != nextAnim) {
    currentAnim->stop();
    currentAnim = nextAnim;
    currentAnim->start(0);
  }
}

int getMaxIndex() {
  if (differentLetterSystem == 0) return (sizeof(upperCaseLetters) / sizeof(upperCaseLetters[0])) - 1;
  if (differentLetterSystem == 1) return (sizeof(lowerCaseLetters) / sizeof(lowerCaseLetters[0])) - 1;
  if (differentLetterSystem == 2) return (sizeof(digits) / sizeof(digits[0])) - 1;
  return (sizeof(punctuations) / sizeof(punctuations[0])) - 1;
}

char getSelectedChar() {
  int maxIdx = getMaxIndex();
  if (i > maxIdx) i = maxIdx;
  if (i < 0) i = 0;
  if (differentLetterSystem == 0) return upperCaseLetters[i];
  if (differentLetterSystem == 1) return lowerCaseLetters[i];
  if (differentLetterSystem == 2) return digits[i];
  return punctuations[i];
}

void setup() {
  Serial.begin(115200);
  prfc.begin("Wi-Fi_Cred", true);

  pinMode(gpio16, INPUT_PULLUP);
  pinMode(gpio17, INPUT_PULLUP);
  pinMode(gpio18, INPUT_PULLUP);
  pinMode(gpio19, INPUT_PULLUP);
  pinMode(gpio23, INPUT_PULLUP);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
      Serial.println("OLED initialization failed!");
      while (true);
  }

  if (prfc.getString("name").length() > 0 && prfc.getString("password").length() > 0) {
      wifiName = prfc.getString("name");
      wifiPassword = prfc.getString("password");
      WiFi.mode(WIFI_STA);
      WiFi.begin(wifiName.c_str(), wifiPassword.c_str());
      unsigned long startMs = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - startMs < 10000) {
        delay(250);
      }
      if (WiFi.status() == WL_CONNECTED) {
        isWifiSettings = false;
      }
  }
  prfc.end();

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);
  display.println("Booting...");
  display.display();

  if (!isWifiSettings) {
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    draw_Clock();
    return;
  }  else {
      wifi_Interface(getSelectedChar(), "Wi-Fi Name");
  }
}

static int past16 = HIGH;
static int past17 = HIGH;
static int past18 = HIGH;
static int past19 = HIGH;
static int past23 = HIGH;

static bool isLeft = false;
static bool isRight = false;
static bool isSysChgBtnPrsd = false;
static bool submitBtn = false;
static bool clearBtn = false;

void loop() {
  int val16 = digitalRead(gpio16);
  int val17 = digitalRead(gpio17);
  int val18 = digitalRead(gpio18);
  int val19 = digitalRead(gpio19);
  int val23 = digitalRead(gpio23);

  if (val16 != past16) {
    isLeft = (val16 == LOW && past16 == HIGH);
    past16 = val16;
    delay(delayedTime);
  } 
  if (val17 != past17) {
    isRight = (val17 == LOW && past17 == HIGH);
    past17 = val17;
    delay(delayedTime);
  }

  if (val18 != past18) {
    isSysChgBtnPrsd = (val18 == LOW && past18 == HIGH);
    past18 = val18;
    delay(delayedTime);
  }
  if (val19 != past19) {
    clearBtn = (val19 == LOW && past19 == HIGH);
    past19 = val19;
    delay(delayedTime);
  }
  if (val23 != past23) {
    submitBtn = (val23 == LOW && past23 == HIGH);
    past23 = val23;
    delay(delayedTime);
  }


  static bool isFecthed = false;
  static unsigned long lastWeatherGether = 0;

  if (!isWifiSettings) {
    if (WiFi.status() == WL_CONNECTED && (!isFecthed || (millis() - lastWeatherGether >= 900000))) {
      lastWeatherGether = millis();
      int isSuccess = getWeatherInfo();
      if (isSuccess == 0)
        isFecthed = true;
      else
        lastWeatherGether = millis() - 900000 + 8000; // Retries Every 8 seconds
    }

    if (isRight) pageNumber++;
    if (isLeft) pageNumber--;

    if (pageNumber < 0) pageNumber = 0;
    if (pageNumber >= 3) pageNumber = 3;

    if (pageNumber == 0) draw_Clock();
    else if (pageNumber == 1) draw_weatherUI();
    else if (pageNumber == 2) Promodoro_timer();
    else if (pageNumber == 3) OledMascot();
    return;
  }


  if (isLeft && i > 0) i--;
  if (isRight) i++;

  if (!isInName) {
    wifi_Interface(getSelectedChar(), "Wi-Fi Password");
  }
  else {
    wifi_Interface(getSelectedChar());
  }

  if (isRight && isLeft) {
    writeInMemory();
    return;
  }

  if (isSysChgBtnPrsd) {
      differentLetterSystem++;

      if (differentLetterSystem > 3) 
        differentLetterSystem = 0;
      differentLetterSystemChanger();
  }

  delay(150);
  if (submitBtn && !clearBtn) {
    if (isInName) {
      differentLetterSystemChanger2(wifiName);
    }
    else {
      differentLetterSystemChanger2(wifiPassword);
    }
  }

  
  if (clearBtn && !submitBtn && isInName) {
    if (wifiName.length() > 0) wifiName.remove(wifiName.length() - 1);
    wifi_Interface(getSelectedChar(), "Wi-Fi Name");
  }
  else if (clearBtn && !submitBtn && !isInName) {
    if (wifiPassword.length() > 0) wifiPassword.remove(wifiPassword.length() - 1);
    wifi_Interface(getSelectedChar(), "Wi-Fi Password");
  }

  if (submitBtn && clearBtn) {
    isInName = false;
  }


  display.display();
}

void differentLetterSystemChanger() {
    display.clearDisplay();
    display.setCursor(3, 10);
    char ch = getSelectedChar();
    if (isInName) {
      wifi_Interface(ch, "Wi-Fi Name");
    }
    else {
      wifi_Interface(ch, "Wi-Fi Password");
    }
    display.display();
}

void differentLetterSystemChanger2(String &obj) {
  char ch = getSelectedChar();
  obj += ch;
  wifi_Interface(ch, isInName ? "Wi-Fi Name" : "Wi-Fi Password");
}

void botton_SelectorBar(char i) {
  display.drawFastHLine(0, 44, SCREEN_WIDTH, SSD1306_WHITE);
  display.setTextSize(2);
  
  display.setCursor(16, 51);
  display.print(F("<  "));
  display.print(i);
  display.print(F("  >"));
  display.display();
}

void wifi_Interface(char i, String title) {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print(title);
  display.drawFastHLine(0, 10, SCREEN_WIDTH, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 16);
  display.setTextWrap(true);
  if (title == "Wi-Fi Name") {
    display.println(wifiName);
  }
  else {    
    display.println(wifiPassword);
  }

  botton_SelectorBar(i);
  display.display();
}

void writeInMemory() {
  prfc.begin("Wi-Fi_Cred", false);
  prfc.putString("name", wifiName);
  prfc.putString("password", wifiPassword);
  prfc.end();

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 10);
  display.println("Saving Data....");
  display.display();
  delay(1000);

  if (wifiName.length() > 0 && wifiName.length() > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiName.c_str(), wifiPassword.c_str());
    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startMs < 10000) {
      delay(250);
    }
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  }

  isWifiSettings = false;
  pageNumber = 0;

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.println("DONE");
  display.display();
  delay(1000);
  ESP.restart();
}

int getWeatherInfo() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    
    HTTPClient http;
    http.begin(client, url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {
        temp = doc["current"]["temperature_2m"];
        apparentTemperature = doc["current"]["apparent_temperature"];
        humidity = doc["current"]["relative_humidity_2m"];
        isDay = doc["current"]["is_day"];
        weatherCode = doc["current"]["weather_code"];
      }
      else {
        http.end();
        return 1;
      }
    } 
    else {
      http.end();
      return httpCode;
    }
    http.end();
  }
  else {
      return 2;
  }
  return 0;
}

void draw_weatherUI() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextWrap(false);

  display.setCursor(0, 1);
  display.print("Weather Info");
  display.drawFastHLine(0, 11, SCREEN_WIDTH, SSD1306_WHITE);

  if (isDay == 0) {
    display.drawBitmap(SCREEN_WIDTH - 10, 0, night_icon_8x8, 8, 8, SSD1306_WHITE);
  }
  else {
    display.drawBitmap(SCREEN_WIDTH - 10, 0, day_icon_8x8, 8, 8, SSD1306_WHITE);
  }
  display.setCursor(3, 18);

  switch (weatherCode) {
    case 0:  display.print(F("Clear Sky")); break;
    case 1:  display.print(F("Mainly Clear Sky")); break;
    case 2:  display.print(F("Partialy Cloudy Sky")); break;
    case 3:  display.print(F("Gloomy Sky")); break;
    case 45: display.print(F("Foggy Weather")); break;
    case 48: display.print(F("Clear Sky")); break;
    case 51: display.print(F("Light Drizzle")); break;
    case 53: display.print(F("Moderate Drizzle")); break;
    case 55: display.print(F("Dense Drizzle")); break;
    case 56: display.print(F("Light Freezing Drizzle")); break;
    case 57: display.print(F("Dense Freezing Drizzle")); break;
    case 61: display.print(F("Slight Rain")); break;
    case 63: display.print(F("Moderate Rain")); break;
    case 65: display.print(F("Heavy Rain")); break;
    case 66: display.print(F("Light Freezing Rain")); break;
    case 67: display.print(F("Heavy Freezing Rain")); break;
    case 80: display.print(F("Slight Rain Shower")); break;
    case 81: display.print(F("Moderate Rain Shower")); break;
    case 82: display.print(F("Violent Rain Shower")); break;
    case 85: display.print(F("Slight Snow Shower")); break;
    case 86: display.print(F("Heavy Rain Shower")); break;
    case 95: display.print(F("Thunderstorm")); break;
    case 96: display.print(F("Thunderstorm with slight hail")); break;
    case 99: display.print(F("Thunderstorm with heavy hail")); break;
    default: display.print(F("No Data")); break;
  }

  display.setCursor(3, 28);
  display.print(F("Temperature: "));
  display.print(temp);
  display.print(F(" C"));

  display.setCursor(3, 38);
  display.print(F("Feels Like: "));
  display.print(apparentTemperature);
  display.print(F(" C"));

  display.setCursor(3, 48);
  display.print(F("Humidity: "));
  display.print(humidity);
  display.print(F("%"));

  display.display();
}

void draw_Clock() {
  display.clearDisplay();
  display.setTextWrap(false);

  if (WiFi.status() != WL_CONNECTED) {
    display.setTextSize(1);
    display.setCursor(0, 24);
    display.print("No WiFi");
    display.display();
    return;
  }

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 200)) {
    display.setTextSize(1);
    display.setCursor(0, 24);
    display.print("Syncing time...");
    display.display();
    return;
  }

  display.setTextSize(2);
  display.setCursor(0, 20);
  display.println(&timeinfo, "%I:%M:%S%p");
  display.display();
}

void Promodoro_timer() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print(F("Set Timer"));
  display.drawFastHLine(0, 11, SCREEN_WIDTH, SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(10, 30);
  
  static unsigned long prev = millis();
  static unsigned long lastSec = millis();
  static bool showDigit = true;

  if (isSysChgBtnPrsd) {
    pointerOfTimer = (pointerOfTimer + 1) % 3;
    showDigit = true;
    prev = millis();  
  }

  if (millis() - prev >= 500) {
    showDigit = !showDigit;
    prev = millis();  
  }

  if (submitBtn && !running) {
    if (pointerOfTimer == 0) timerHour = (timerHour + 1) % 24;
    else if (pointerOfTimer == 1) timerMin = (timerMin + 1) % 60;
    else if (pointerOfTimer == 2) timerSecond = (timerSecond + 1) % 60;
  }

  if (clearBtn && !running) {  
    if (pointerOfTimer == 0) timerHour = (timerHour + 23) % 24;
    else if (pointerOfTimer == 1) timerMin = (timerMin + 59) % 60;
    else if (pointerOfTimer == 2) timerSecond = (timerSecond + 59) % 60;
  }

  if (clearBtn && submitBtn) {
    running = !running;
    lastSec = millis();
  }

  if (running && millis() - lastSec >= 1000) {
    lastSec += 1000;
    long rem = timerHour * 3600L + timerMin * 60L + timerSecond;
    if (rem > 0) {
      rem--;
      timerHour = rem / 3600;
      timerMin = (rem % 3600) / 60;
      timerSecond = rem % 60;
    } else {
      running = false;
    }
  }

  display.setTextColor(SSD1306_WHITE);
  if (pointerOfTimer == 0 && !running && !showDigit) display.print("  ");
  else display.print(timerHour);
  display.print(':');

  if (pointerOfTimer == 1 && !running && !showDigit) display.print("  ");
  else display.print(timerMin);
  display.print(':');

  if (pointerOfTimer == 2 && !running && !showDigit) display.print("  ");
  else display.print(timerSecond);

  display.display();
}

void OledMascot() {
  display.clearDisplay();
  currentAnim->update(display, 0,0,SCREEN_WIDTH, SCREEN_HEIGHT) ;
}