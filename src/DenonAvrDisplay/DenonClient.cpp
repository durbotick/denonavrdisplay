#include "DenonClient.h"

void DenonClient::update() {
  // // requestVideoModeRefresh();
  sendKeepAlive();
  processIncomingData();
}

void DenonClient::processIncomingData() {
  if (available() > 0) {
    char c = read();
    if (c == DENON_END_OF_DATA) {
      parameter[position - 2] = '\0';
      parameterLength = position - 2;
      processCommand();
      position = 0;
    } else if (position < 2) {
      command[position] = c;
      position++;
    } else if (position < 66) {
      parameter[position - 2] = c;
      position++;
    } else {
      Serial.println("Parameter Overflow");
      position = 2;
    }
  }
}

void DenonClient::processCommand() {
  if (debugLevel >= 2) {
    printValue("Command", command);
    printValue("Parameter", parameter);
    printValue("ParameterLength", parameterLength);
    Serial.println();
  }

  bool hasChanged = false;
  if (strcmp(command, "MV") == 0) {
    hasChanged = processVolumeCommand();
  } else if (strcmp(command, "PW") == 0) {
    hasChanged = processPowerCommand();
  } else if (strcmp(command, "MU") == 0) {
    hasChanged = processMuteCommand();
  } else if (strcmp(command, "SI") == 0) {
    hasChanged = processInputCommand();
  } else if (strcmp(command, "MS") == 0) {
    hasChanged = processAudioModeCommand();
  // // } else if (strcmp(command, "SS") == 0) {
  // //   hasChanged = processInfoCommand();
  } else if (strcmp(command, "SY") == 0) {
    hasChanged = processSysCommand();
  } else {
    return;
  }

  if (hasChanged) {
    printState();
  }
}

// // void DenonClient::requestVideoModeRefresh(bool forceRefresh) {
// //   if (!forceRefresh && (!isOn || (millis() - prevVideoModeRefreshTime < (1000 * 60)))) {
// //     return;
// //   }

// //   println("SYSDV?");
// //   prevVideoModeRefreshTime = millis();

// //   // httpsClient.setInsecure();
// //   // if (httpsClient.connect(denonIp, 10443)) {
// //   //   httpsClient.println("GET /ajax/general/get_config?type=12 HTTP/1.1");
// //   //   httpsClient.print("Host: ");
// //   //   httpsClient.println(denonIp);
// //   //   httpsClient.println("Connection: close");
// //   //   httpsClient.println();
// //   //   httpsClient.stop();
// //   // }
// // }

void DenonClient::sendKeepAlive(bool forceRefresh) {
  if (isOn == 1) {
    if (forceRefresh || (millis() - prevKeepAliveTime > (1000 * 10))) {
      println("SYSDV?");
      prevKeepAliveTime = millis();      
    }
    
    if (forceRefresh) {
      println("MU?");
      println("MV?");
      println("SI?");
      println("MS?");
    }
  } else if (forceRefresh || (millis() - prevKeepAliveTime > (1000 * 10 * 6))) {
    println("PW?");
    prevKeepAliveTime = millis();
  } else {
    return;
  }

}

int DenonClient::tryConnect(IPAddress address) {
  display->clearScreen();
  display->setCursor(0, 6);
  display->println("Connecting:");
  display->print("IP:");
  display->println(address);
  int result = connect(address, 23);
  if (result) {
    sendKeepAlive(true);
    // // requestVideoModeRefresh(true);
    display->println("Connected.");
  } else {
    display->println("Failed.");
  }

  return result;
}

IPAddress DenonClient::discover() {
  display->clearScreen();
  display->setCursor(0, 6);
  display->println("Discover Denon IP:");
  WiFiUDP Udp;
  Udp.begin(1900);
  bool timedOut = false;
  // unsigned long timeLimit = 60000;
  // unsigned long firstSearch = millis();
  while (true) {
    Udp.beginMulticast(IPAddress(239, 255, 255, 250), 1900);
    Udp.print("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: ssdp:all\r\n");
    Udp.endPacket();
    unsigned long lastSearch = millis();

    while ((millis() - lastSearch) < 10000) {
      int packetSize = Udp.parsePacket();
      if (packetSize) {
        if (Udp.readString().indexOf("Denon-Heos") != -1) {
          IPAddress denonAddress = Udp.remoteIP();
          Udp.stop();
          display->resetProgressBar();
          display->println();
          display->print("IP:");
          display->println(denonAddress);
          return denonAddress;
        }
      }
      display->incrementProgressBar();
      delay(50);
    }
  }
}

bool DenonClient::processSysCommand() {
  if (strncmp(parameter, "SDVOUT ", 7) == 0 && strcmp(&parameter[7], resolution) != 0) {
    memcpy(&resolution, &parameter[7], sizeof resolution - 1);
    display->updateVideoMode(resolution);
    return true;
  }

  return false;
}

bool DenonClient::processInputCommand() {
  int newInput;
  if (strcmp(parameter, "GAME1") == 0) {
    newInput = LOGO_XBOX;
  } else if (strcmp(parameter, "AUX1") == 0) {
    newInput = LOGO_PLAYSTATION;
  } else if (strcmp(parameter, "BD") == 0) {
    newInput = LOGO_SWITCH;
  } else if (strcmp(parameter, "MPLAY") == 0) {
    newInput = LOGO_APPLE;
  } else if (strcmp(parameter, "AUX2") == 0) {
    newInput = LOGO_WINDOWS;
  } else {
    newInput = LOGO_UNKNOWN;
  }

  if (newInput == currentInputLogo) {
    return false;
  }

  // prevInput = currentInput;
  currentInputLogo = newInput;
  display->updateInput(currentInputLogo);
  return true;
  // printInputLogoToMatrix();
}

bool DenonClient::processPowerCommand() {
  if (strcmp(parameter, "ON") == 0) {
    if (isOn != 1) {
      isOn = 1;
      display->updatePowerState(true);
      maxVolume = 100;
      currentVolume = 45.0;
      isMuted = false;
      audioMode[0] = '\0';
      resolution[0] = '\0';
      currentInputLogo = LOGO_UNKNOWN;
      println("MU?");
      println("MV?");
      println("SI?");
      println("MS?");
      println("PW?");
      println("SYSDV?");
      return true;
    }
  } else if (isOn != 0) {
    isOn = 0;
    display->updatePowerState(false);
    return true;
  }

  return false;
}

bool DenonClient::processAudioModeCommand() {
  if (strcmp(audioMode, parameter) == 0) {
    return false;
  }

  // // int volumeAdjustAmount = 0;
  // // if (strcmp(parameter, "STEREO") == 0) {
  // //   volumeAdjustAmount = -10;
  // // } else if (strcmp(audioMode, "STEREO") == 0) {
  // //   volumeAdjustAmount = 10;
  // // }

  // // if (volumeAdjustAmount != 0) {
  // //   strncpy(setVolumeCommand, "MV000", 6);
  // //   char adjustedVolumeString[4];
  // //   float adjustedVolume = constrain(currentVolume + (volumeAdjustAmount + 0.0), 0.0, maxVolume + 0.0);
  // //   convertVolumeToString(adjustedVolume, adjustedVolumeString);
  // //   setVolumeCommand[2] = adjustedVolumeString[0];
  // //   setVolumeCommand[3] = adjustedVolumeString[1];
  // //   setVolumeCommand[4] = adjustedVolumeString[2];
  // //   println(setVolumeCommand);
  // // }

  memcpy(&audioMode, &parameter, sizeof audioMode - 1);
  display->updateAudioMode(audioMode);
  return true;
}

bool DenonClient::processMuteCommand() {
  bool newIsMuted;
  if (strcmp(parameter, "ON") == 0) {
    newIsMuted = true;
  } else {
    newIsMuted = false;
  }

  if (isMuted == newIsMuted) {
    return false;
  }

  isMuted = newIsMuted;
  display->updateVolume(currentVolume, maxVolume, isMuted);
  return true;
}

bool DenonClient::processVolumeCommand() {
  if (strncmp(parameter, "MAX ", 4) == 0) {
    char maxVolumeString[2] = { parameter[4], parameter[5] };
    int newMaxVolume = atoi(maxVolumeString);
    if (maxVolume == newMaxVolume) {
      return false;
    }

    maxVolume = newMaxVolume;
  } else {
    char newCurrentVolumeString[5] = "00.0";
    newCurrentVolumeString[0] = parameter[0];
    newCurrentVolumeString[1] = parameter[1];
    if (parameterLength > 2) {
      newCurrentVolumeString[3] = parameter[2];
    } else {
      newCurrentVolumeString[3] = '0';
    }

    float newCurrentVolume = atof(newCurrentVolumeString);
    if (newCurrentVolume == currentVolume) {
      return false;
    }

    currentVolume = newCurrentVolume;
  }

  display->updateVolume(currentVolume, maxVolume, isMuted);
  return true;
}

void DenonClient::printState() {
  if (debugLevel >= 1) {
    int volumePercent = (currentVolume / maxVolume) * 100;
    int volumeBars = round(32 * (currentVolume / maxVolume));
    printValue("Power", isOn);
    printValue("Input", currentInputLogo);
    printValue("Volume", currentVolume);
    printValue("IsMuted", isMuted);
    printValue("VolumePercent", volumePercent);
    printValue("MaxVolume", maxVolume);
    printValue("VolumeBars", volumeBars);
    printValue("Audio Mode", audioMode);
    printValue("Resolution", resolution);
    // // printValue("HDR Mode", hdrMode);
    Serial.println();
  }
}

void DenonClient::printValue(char name[], int value) {
  Serial.print(name);
  Serial.print(":[");
  Serial.print(value);
  Serial.print("] ");
}

void DenonClient::printValue(char name[], double value) {
  Serial.print(name);
  Serial.print(":[");
  Serial.print(value);
  Serial.print("] ");
}

void DenonClient::printValue(char name[], char value[]) {
  Serial.print(name);
  Serial.print(":[");
  Serial.print(value);
  Serial.print("] ");
}

void DenonClient::convertVolumeToString(float volume, char *output) {
  dtostrf(volume * 10.0, 3, 0, output);
  if (volume < 10) {
    output[0] = '0';
  }

  if (volume <= 0.0) {
    output[1] = '0';
    output[2] = '0';
    output[3] = '\0';
  }
}

// // bool processInfoCommand() {
// //   if (strncmp(parameter, "INFSIGHDR O", 11) == 0) {
// //     memcpy(&newHdrMode, &parameter[11], sizeof hdrMode - 1);
// //     // // if (strcmp(newHdrMode, "Dolby V") == 0) {
// //     // //   newHdrMode[0] = 'D';
// //     // //   newHdrMode[1] = 'V';
// //     // //   newHdrMode[2] = '\0';
// //     // // }
// //     if (strcmp(newHdrMode, hdrMode) != 0) {
// //       memcpy(&hdrMode, &newHdrMode, sizeof hdrMode - 1);
// //       printVideoModeToMatrix();
// //       return true;
// //     }
// //   }

// //   return false;
// // }


