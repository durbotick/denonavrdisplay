#include <EEPROM.h>
#include <WiFi.h>
#include "AvrMatrixDisplay.h"
#include <Fonts/picopixel.h>
#include "DenonClient.h"
#include "AdaFruit64_32MatrixPanel.h"
#include <Secrets.h>

#define EEPROM_SIZE 4  // This is 1-Byte
#define BUTTON_UP_PIN 6
#define BUTTON_DOWN_PIN 7
const int lastIpEepromAddress = 0;

int currentBrightness = 128;
uint32_t prevButtonTime = 0;

int wifiStatus = WL_IDLE_STATUS;
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;

//MatrixPanel_I2S_DMA display;
AvrMatrixDisplay* display = nullptr;
DenonClient* denonClient = nullptr;

void initWifi() {
  display->clearScreen();
  display->setCursor(0, 6);
  display->println("Connect wifi.");
  // attempt to connect to WiFi network:
  display->print("SSID: ");
  display->println(ssid);
  wifiStatus = WiFi.begin(ssid, pass);
  unsigned long wifiConnectStart = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if((millis() - wifiConnectStart) > (120 * 1000)) {
      ESP.restart();
    }
    display->incrementProgressBar();
    delay(100);
  }

  display->resetProgressBar();
  display->clearScreen();
  display->setCursor(0, 6);
    printWifiStatus();
  delay(2000);
}

void initDenonClient() {
  denonClient = new DenonClient(display);

  IPAddress denonIp;
  EEPROM.begin(EEPROM_SIZE);
  uint32_t ipRaw;
  EEPROM.get(lastIpEepromAddress, ipRaw);
  denonIp = IPAddress(ipRaw);

  if (!denonClient->tryConnect(denonIp)) {
    denonIp = denonClient->discover();
    delay(2000);
    if (denonClient->tryConnect(denonIp)) {
      EEPROM.put(lastIpEepromAddress, uint32_t(denonIp));
      EEPROM.commit();
      delay(2000);
    } else {
      delay(2000);
      ESP.restart();
    }
  }
  EEPROM.end();
}

void initDisplay() {
  Serial.println("Setting up display");
  HUB75_I2S_CFG mxconfig(
    PANEL_RES_X,  // module width
    PANEL_RES_Y,  // module height
    PANEL_CHAIN,  // chain length
    _pins         // pin mapping
  );
  mxconfig.clkphase = CLK_PHASE;
  display = new AvrMatrixDisplay(mxconfig);
  display->begin();
  display->setRotation(2);
  display->setBrightness8(16);  //0-255
  display->fillScreen(0xFFFF);
  delay(1000);
}

// the setup function runs once when you press reset or power the board
void setup() {
  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  // // digitalWrite(BUTTON_UP_PIN, LOW);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
  // // digitalWrite(BUTTON_DOWN_PIN, LOW);
  Serial.begin(9600);
  delay(5000);
  initDisplay();
  display->setTextWrap(false);
  display->setFont(&Picopixel);
  initWifi();
  initDenonClient();
  display->setFont();
}

// the loop function runs over and over again forever
void loop() {
  if (WiFi.status() != WL_CONNECTED || !denonClient->connected()) {
    ESP.restart();
  }

  // processButtons();
  display->update();
  denonClient->update();
}

void processButtons() {
  if (micros() - prevButtonTime < (1000000L / 2)) {
    return;
  }

  prevButtonTime = micros();
  int upButtonState = digitalRead(BUTTON_UP_PIN);
  int downButtonState = digitalRead(BUTTON_DOWN_PIN);
  
  if (upButtonState == LOW) {
    // up button pressed
  } else if (downButtonState == LOW) {
    // down button pressed
  }
}

void printWifiStatus() {
  // print the SSID of the network you're attached to:
  display->println("Wifi Connected.");

  display->print("SSID: ");
  display->println(WiFi.SSID());

  // print your board's IP address:
  IPAddress ip = WiFi.localIP();
  display->print("IP: ");
  display->println(ip);

  // print the received signal strength:
  long rssi = WiFi.RSSI();
  display->print("RSSI:");
  display->print(rssi);
  display->println(" dBm");
}