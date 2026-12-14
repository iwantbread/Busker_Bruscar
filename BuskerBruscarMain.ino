
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_PN532.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
//#include <ESPmDNS.h>
#include "homepage.h"
#include "secrets.h"
#include <ThingSpeak.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define PN532_IRQ 6
#define PN532_RESET -1

const int soundPin = 3;

const int lowThreshold = 80;
const int highThreshold = 250;

String soundStatus = "Low";

WebServer server(80);
WiFiClient client;

unsigned long lastThingSpeakUpdate = 0;
const unsigned long thingSpeakInterval = 20000;

Adafruit_PN532 nfc(PN532_IRQ, PN532_RESET);

bool cardDetected = false;

unsigned long lastCardTime = 0;
bool showThankYou = false;

int soundRange = 0;
int soundTotal = 0;
int sampleCount = 0;

Adafruit_SSD1306 display(
    SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

void handleRoot() {
    String message = homePagePart1 + homePagePart2;

    server.send(200, "text/html", message);
}

void handleStatus() {
    server.send(200, "text/plain", soundStatus);
}

void handleNotFound() {
    server.send(404, "text/plain", "Page not found");
}

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, password);

    Serial.println("Connecting to WiFi...");

    unsigned long wifiStart = millis();

    while (WiFi.status() != WL_CONNECTED &&
       millis() - wifiStart < 10000) {

        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.println("WiFi connected!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());
    }
    else {
        Serial.println();
        Serial.println("WiFi unavailable - Offline mode");
    }

    analogReadResolution(12);

    // OLED connections
    Wire.begin(4, 5);  // SDA = GPIO4, SCL = GPIO5

    nfc.begin();

    if (!nfc.getFirmwareVersion()) {
        Serial.println("PN532 not found!");
    }
    else {
        nfc.SAMConfig();
        Serial.println("PN532 initialized!");
    }

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("OLED initialization failed");
        while (true) {
            delay(100);
        }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("BUSKER BRUSCAR");
    display.println("Starting...");
    display.display();

    delay(1000);

    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.onNotFound(handleNotFound);

    server.begin();
    Serial.println("HTTP server started");

    ThingSpeak.begin(client);
}

void loop() {
    server.handleClient();

    uint8_t uid[7];
    uint8_t uidLength;

    cardDetected = nfc.readPassiveTargetID(
        PN532_MIFARE_ISO14443A,
        uid,
        &uidLength,
        50
    );

    if (cardDetected) {
        Serial.println("Card detected!");
        lastCardTime = millis();
        showThankYou = true;
    }

    if (showThankYou && millis() - lastCardTime >= 3000) {
        showThankYou = false;
    }

    int minimum = 4095;
    int maximum = 0;

    unsigned long start = millis();

    // Sample sound for 100 milliseconds
    while (millis() - start < 100) {
        int reading = analogRead(soundPin);

        if (reading < minimum) {
            minimum = reading;
        }

        if (reading > maximum) {
            maximum = reading;
        }
    }

    soundTotal += maximum - minimum;
    sampleCount++;

    if (sampleCount >= 10) {
        soundRange = soundTotal / sampleCount;
        if (soundRange >= highThreshold) {
            soundStatus = "High";
        }
        else if (soundRange >= lowThreshold) {
            soundStatus = "Moderate";
        }
        else {
            soundStatus = "Low";
        }

        soundTotal = 0;
        sampleCount = 0;
    }

    // Serial Monitor
    Serial.print("Sound: ");
    Serial.println(soundRange);

    // OLED display
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);

    display.println("BUSKER BRUSCAR");
    display.println("----------------");
    display.println();
    display.print("Sound Level: ");
    display.println(soundRange);

    display.println();
    display.print("Status: ");
    display.println(soundStatus);

    display.setTextSize(1);
    display.setCursor(0, 56);

    if (showThankYou) {
        display.print("THANK YOU!");
    }
    else {
        if (WiFi.status() == WL_CONNECTED) {
            display.print(WiFi.localIP());
        }
        else {
            display.print("WiFi: Offline");
        }
    }

    display.display();

    // ThingSpeak upload
    if (WiFi.status() == WL_CONNECTED &&
        millis() - lastThingSpeakUpdate >= thingSpeakInterval) {

        lastThingSpeakUpdate = millis();

        int statusValue = 0;

        if (soundStatus == "Moderate") {
            statusValue = 1;
        }
        else if (soundStatus == "High") {
            statusValue = 2;
        }

        ThingSpeak.setField(1, soundRange);
        ThingSpeak.setField(2, statusValue);

        int response = ThingSpeak.writeFields(channelID, writeAPIKey);

        if (response == 200) {
            Serial.println("ThingSpeak upload successful!");
        }
        else {
            Serial.print("ThingSpeak error: ");
            Serial.println(response);
        }
    }
}
