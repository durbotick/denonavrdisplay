#ifndef _DENON_CLIENT_H
#define _DENON_CLIENT_H
#include <WiFi.h>
#include "AvrMatrixDisplay.h"

class DenonClient : public WiFiClient {
public:
  DenonClient(AvrMatrixDisplay* matrixDisplay)
    : WiFiClient() {
    display = matrixDisplay;
  }

  int tryConnect(IPAddress address);
  void update();
  IPAddress discover();

private:
  void printValue(char name[], char value[]);
  void printValue(char name[], double value);
  void printValue(char name[], int value);
  void printState();
  bool processVolumeCommand();
  bool processMuteCommand();
  bool processAudioModeCommand();
  bool processPowerCommand();
  bool processInputCommand();
  bool processSysCommand();
  void convertVolumeToString(float volume, char *output);

  void processIncomingData();
  void processCommand();
  void sendKeepAlive(bool forceRefresh = false);
  // // void requestVideoModeRefresh(bool forceRefresh = false);
  AvrMatrixDisplay* display;
  uint32_t prevVideoModeRefreshTime = 0;
  uint32_t prevKeepAliveTime = 0;

  // Comm values
  char command[3] = { 0, 0, '\0' };
  char parameter[65];
  int parameterLength = 0;
  int position = 0;
  const int DENON_END_OF_DATA = 13;
  char setVolumeCommand[6];
  // Denon values
  int maxVolume = 100;
  float currentVolume = 45.0;
  int isOn = -1;
  bool isMuted = false;
  int currentInputLogo = LOGO_UNKNOWN;
  char audioMode[20] = "UNKNOWN";
  char resolution[8] = "UNKNOWN";
  const int debugLevel = 0;
};

#endif // _DENON_CLIENT_H