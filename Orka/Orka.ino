#include <Adafruit_GFX.h>
#include <ArduinoJson.h>
#include <Adafruit_SSD1306.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include "time.h"

// WIFI Credentials;
String wifiName = "";
String wifiPassword = "";

// Variables and Characters
int i = 0;
int pageNumber = 0;
int delayedTime = 167;
bool isWifiSettings = true;
bool isInName = true;
int differentLetterSystem = 0;
char upperCaseLetters[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '\0'};
char lowerCaseLetters[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '\0'};
char punctuations[] =     {'!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_','-', '+', '=', ';', ':', '<', '>', ',', '.', '?', '\''};
char digits[] =           {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
Preferences prfc;


// URL Of the api
String url = "https://api.open-meteo.com/v1/forecast?timezone=auto&latitude=23.644&longitude=90.5984&forecast_days=1&hourly=&current=temperature_2m,weather_code,relative_humidity_2m,is_day,apparent_temperature";

// Weather info's
float temp;
float apparentTemperature;
float humidity;
int isDay;
int weatherCode;

// Time urls
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 21600; 
const int   daylightOffset_sec = 0;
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

struct Button {
  uint8_t pin;
  bool currentState;
  bool prevState;
  bool lastReading;

  unsigned long lastDebounce = 0;
  uint8_t DurationOfdelay = 50;

  void update() {
    bool reading = digitalRead(pin);

    if (reading != lastReading) {
      lastDebounce = millis();
    }

    if (millis() - lastDebounce >= DurationOfdelay) {
      if (reading != currentState) {
        prevState = currentState;
        currentState = reading;
      }
    }
    lastReading = reading;
  }

  bool justPressed() {
    return prevState == HIGH && currentState == LOW;
  }

  bool justReleased() {
    return prevState == LOW && currentState == HIGH;
  }
};

Button buttons[5] = {
  {gpio16, HIGH, HIGH, HIGH},
  {gpio17, HIGH, HIGH, HIGH},
  {gpio18, HIGH, HIGH, HIGH},
  {gpio19, HIGH, HIGH, HIGH},
  {gpio23, HIGH, HIGH, HIGH}
};

// Width comes first, then height
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, RESET_PIN);

void draw_Clock();
void writeInMemory();
void draw_weatherUI();
void differentLetterSystemChanger();
void differentLetterSystemChanger2(String &obj);
void wifi_Interface(char i, String title = "Wi-Fi Name");

void setup() {
    Serial.begin(115200);
    prfc.begin("Wi-Fi_Cred", false);

    pinMode(gpio16, INPUT_PULLUP);
    pinMode(gpio17, INPUT_PULLUP);
    pinMode(gpio18, INPUT_PULLUP);
    pinMode(gpio19, INPUT_PULLUP);
    pinMode(gpio23, INPUT_PULLUP);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("OLED initialization failed!");
        while (true);
    }

    if (prfc.getString("name").length() > 0 && prfc.getString("password")) {
        wifiName = prfc.getString("name");
        wifiPassword = prfc.getString("password");
        if (WiFi.status() != WL_CONNECTED) {
          WiFi.mode(WIFI_STA);
          WiFi.begin(wifiName.c_str(), wifiPassword.c_str());
          unsigned long startMs = millis();
          while (WiFi.status() != WL_CONNECTED && millis() - startMs < 10000) {
            delay(250);
          }
          isWifiSettings = false;
      }
    }
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer); 
    draw_Clock();
  }

void loop() {
  for (int j = 0; j < sizeof(buttons)/ sizeof(buttons[0]); j++) {
    Button &updateButtons = buttons[j];
    updateButtons.update();
  }
    bool isLeft = buttons[0].justPressed();
    bool isRight = buttons[1].justPressed();
    bool isSysChgBtnPrsd = buttons[2].justPressed();
    bool submitBtn = buttons[3].justPressed();
    bool clearBtn = buttons[4].justPressed();

  static bool isFecthed = false;
  static unsigned long lastWeatherGether = 0;

  if (!isFecthed || (millis() - lastWeatherGether > 900000)) {
    lastWeatherGether = millis();
    int isSuccess = getWeatherInfo();
    if (isSuccess == 0)
      isFecthed = true;
  }

  if (!isWifiSettings) {
    if (isRight) pageNumber++;
    if (isLeft) pageNumber--;

    if (pageNumber < 0) pageNumber = 0;
    if (pageNumber >= 1) pageNumber = 1;

    if (pageNumber == 0) draw_Clock();
    else if (pageNumber == 1) draw_weatherUI();
  }

  if (isRight && isLeft) {
    writeInMemory();
    return;
  }

  if (isLeft && i > 0) i--;
  if (isRight && i < 25) i++;

  if (isSysChgBtnPrsd) {
      differentLetterSystem++;

      if (differentLetterSystem > 3) 
        differentLetterSystem = 0;
      differentLetterSystemChanger();
  }


  if (submitBtn && !clearBtn) {
    if (isInName) {
      differentLetterSystemChanger2(wifiName);
    }
    else {
      differentLetterSystemChanger2(wifiPassword);
    }
  }
  
  if (clearBtn && !submitBtn && isInName) {
    wifiName.remove(wifiName.length()- 1);
    wifi_Interface(upperCaseLetters[i]);
  }
  else if (clearBtn && !submitBtn && !isInName) {
    wifiPassword.remove(wifiPassword.length()- 1);
    wifi_Interface(upperCaseLetters[i], "Wi-Fi Password");
  }

  if (submitBtn && clearBtn) {
    isInName = false;
    wifi_Interface(i, "Wi-Fi Password");
  }
}

void differentLetterSystemChanger() {
    display.clearDisplay();
    display.setCursor(3, 10);
    if (isInName) {
      if (differentLetterSystem == 0  && i < sizeof(upperCaseLetters) / sizeof(upperCaseLetters[0])) wifi_Interface(upperCaseLetters[i]);
      else if (differentLetterSystem == 1 && i < sizeof(lowerCaseLetters) / sizeof(lowerCaseLetters[0])) wifi_Interface(lowerCaseLetters[i]);
      else if (differentLetterSystem == 2 && i < sizeof(digits) / sizeof(digits[0])) wifi_Interface(digits[i]);
      else if (i < sizeof(punctuations) / sizeof(punctuations[0])) wifi_Interface(punctuations[i]); 
    }
    else {
      if (differentLetterSystem == 0  && i < sizeof(upperCaseLetters) / sizeof(upperCaseLetters[0])) wifi_Interface(upperCaseLetters[i], "Wi-Fi Password");
      else if (differentLetterSystem == 1 && i < sizeof(lowerCaseLetters) / sizeof(lowerCaseLetters[0])) wifi_Interface(lowerCaseLetters[i], "Wi-Fi Password");
      else if (differentLetterSystem == 2 && i < sizeof(digits) / sizeof(digits[0])) wifi_Interface(digits[i], "Wi-Fi Password");
      else if (i < sizeof(punctuations) / sizeof(punctuations[0])) wifi_Interface(punctuations[i], "Wi-Fi Password");
    }
    display.display();
}

void differentLetterSystemChanger2(String &obj) {
  if (differentLetterSystem == 0) {
    obj += upperCaseLetters[i];
    wifi_Interface(upperCaseLetters[i]);
  } 
  else if (differentLetterSystem == 1) {
    obj += lowerCaseLetters[i];
    wifi_Interface(lowerCaseLetters[i]);
  }
  else if (differentLetterSystem == 2) {
    obj += digits[i];
    wifi_Interface(digits[i]);
  }
  else {
    obj += punctuations[i];
    wifi_Interface(punctuations[i]);
  }
}

void botton_SelectorBar(char i) {
  display.drawFastHLine(0, 44, SCREEN_WIDTH, SSD1306_WHITE);
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 51);
  display.print(F("<  "));
  display.print(i);
  display.print(F("  >"));
}

void wifi_Interface(char i, String title) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Top header
  display.setCursor(0, 0);
  display.print(title);
  display.drawFastHLine(0, 10, SCREEN_WIDTH, SSD1306_WHITE);

  // SSID display area
  display.setTextSize(1);
  display.setCursor(0, 16);
  if (title == "Wi-Fi Name") {
    display.println(wifiName);
    display.setTextWrap(true);
  }
  else {    
    display.println(wifiPassword);
    display.setTextWrap(true);
  }

  // Bottom selector bar
  botton_SelectorBar(i);

  display.display();
}

void writeInMemory() {
  prfc.putString("name", wifiName);
  prfc.putString("password", wifiPassword);

  Serial.println(prfc.getString("name"));
  Serial.println(prfc.getString("password"));
  
  prfc.end();

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 10);
  display.println("Saving Data....");
  display.display();
  delay(3000);

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(15, 10);
  display.println("DONE");
  display.display();
  delay(1500);

  prfc.begin("Wi-Fi_Cred", true);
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
        return 1;
      }
    } 
    else {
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

  display.clearDisplay();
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
    case 0:
      display.print(F("Clear Sky"));
      break;
    case 1:
      display.print(F("Mainly Clear Sky"));
      break;
    case 2:
      display.print(F("Partialy Cloudy Sky"));
      break;
    case 3:
      display.print(F("Gloomy Sky"));
      break;
    case 45: 
      display.print(F("Foggy Weather"));
      break;
    case 48:
      display.print(F("Clear Sky"));
      break;
    case 51:
      display.print(F("Light Drizzle"));
      break;
    case 53:
      display.print(F("Moderate Drizzle"));
      break;
    case 55:
      display.print(F("Dense Drizzle"));
      break;
    case 56:
      display.print(F("Light Freezing Drizzle"));
      break;
    case 57:
      display.print(F("Dense Freezing Drizzle"));
      break;
    case 61:
      display.print(F("Slight Rain"));
      break;
    case 63:
      display.print(F("Moderate Rain"));
      break;
    case 65:
      display.print(F("Heavy Rain"));
      break;
    case 66:
      display.print(F("Light Freezing Rain"));
      break;
    case 67:
      display.print(F("Heavy Freezing Rain"));
      break;
    case 80:
      display.print(F("Slight Rain Shower"));
      break;
    case 81:
      display.print(F("Moderate Rain Shower"));
      break;
    case 82:
      display.print(F("Violent Rain Shower"));
      break;
    case 85:
      display.print(F("Slight Snow Shower"));
      break;
    case 86:
      display.print(F("Heavy Rain Shower"));
      break;
    case 95:
      display.print(F("Thunderstorm"));
      break;
    case 96:
      display.print(F("Thunderstorm with slight hail"));
      break;
    case 99:
      display.print(F("Thunderstorm with heavy hail"));
      break;
    default:
      display.print(F("No Data"));
      break;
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
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);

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

  display.println(&timeinfo, "%I:%M:%S%p");
  display.display();
}