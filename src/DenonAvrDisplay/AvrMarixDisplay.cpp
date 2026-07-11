#include "AvrMatrixDisplay.h"

void AvrMatrixDisplay::update() {
  updateBrightness();
  animateInput();
  animateOff();
}

void AvrMatrixDisplay::animateOff() {
  if (!isOff) {
    return;
  }

  if (micros() - prevOffFrameTime < (1000000L / 15)) {
    return;
  }

  prevOffFrameTime = micros();

  if (offXDirection == 1 && offX >= width() - 17) {
    offXDirection = -1;
  } else if (offXDirection == -1 && offX <= 0) {
    offXDirection = 1;
  }

  if (offYDirection == 1 && offY >= height() - 7) {
    offYDirection = -1;
  } else if (offYDirection == -1 && offY <= 0) {
    offYDirection = 1;
  }

  setCursor(offX, offY);
  setTextColor(currentOffColor += 72);
  println("OFF");
  offX += offXDirection;
  offY += offYDirection;

  // clearScreen();
  setCursor(offX, offY);
  setTextColor(0xFFFF);
  println("OFF");
}

void AvrMatrixDisplay::updateBrightness() {
  if (millis() - lastChange < 5 * 1000) {
    setBrightnessLevel(brightLevel);
  } else {
    setBrightnessLevel(dimLevel);
  }
}

void AvrMatrixDisplay::setBrightnessLevel(int brightness) {
  if (currentBrightness != brightness) {
    currentBrightness = brightness;
    setBrightness8(currentBrightness);
  }
}

void AvrMatrixDisplay::updateVolume(float volume, int maxVolume, bool isMuted) {
  int volumeBars = round(volumeBarsCanvas->width() * (volume / maxVolume));
  volumeBarsCanvas->fillScreen(0);
  int stepRatio = (volumeBarsCanvas->width() / volumeBarsCanvas->height());
  for (int i = 0; i < volumeBarsCanvas->width(); i++) {
    int height = (i / stepRatio) + 1;
    if (i <= volumeBars) {
      volumeBarsCanvas->drawLine(i, volumeBarsCanvas->height() - height, i, volumeBarsCanvas->height(), 0xF81F);
    } else {
      volumeBarsCanvas->drawLine(i, volumeBarsCanvas->height() - height, i, volumeBarsCanvas->height(), 0x001F);
    }
  }

  volumeBarsCanvas->setCursor(8, 0);
  if (!isMuted) {
    volumeBarsCanvas->print(volume, 1);
  } else {
    volumeBarsCanvas->print("MUTE");
  }

  drawRGBBitmap(16, 0, volumeBarsCanvas->getBuffer(), volumeBarsCanvas->width(), volumeBarsCanvas->height());
  lastChange = millis();
}

void AvrMatrixDisplay::updateVideoMode(char videoMode[]) {
  videoInfoCanvas->setFont(&Picopixel);
  videoInfoCanvas->fillScreen(0);
  int16_t x, y;
  uint16_t w, h;
  videoInfoCanvas->getTextBounds(videoMode, 0, 0, &x, &y, &w, &h);
  videoInfoCanvas->setCursor((videoInfoCanvas->width() / 2) - (w / 2), 6);
  videoInfoCanvas->print(videoMode);
  drawBitmap(0, 16, videoInfoCanvas->getBuffer(), videoInfoCanvas->width(), videoInfoCanvas->height(), 0xFFFF, 0x0000);
  lastChange = millis();
}

void AvrMatrixDisplay::updateAudioMode(char audioMode[]) {
  audioInfoCanvas->setFont(&Picopixel);
  audioInfoCanvas->fillScreen(0);
  int16_t x, y;
  uint16_t w, h;
  audioInfoCanvas->getTextBounds(audioMode, 0, 0, &x, &y, &w, &h);
  audioInfoCanvas->setCursor((audioInfoCanvas->width() / 2) - (w / 2), 6);
  audioInfoCanvas->print(audioMode);
  drawBitmap(0, 24, audioInfoCanvas->getBuffer(), audioInfoCanvas->width(), audioInfoCanvas->height(), 0xFFFF, 0x0000);
  lastChange = millis();
}

void AvrMatrixDisplay::updateInput(int input) {
  currentInputLogo = input;
  inputLogoAnimationFrame = 0;
}

void AvrMatrixDisplay::updatePowerState(bool powerState) {
  if (!powerState) {
    isOff = true;
    clearScreen();
  } else {
    isOff = false;
    clearScreen();
    currentInputLogo = LOGO_UNKNOWN;
    inputLogoCanvas->fillScreen(0);
  }
}

void AvrMatrixDisplay::incrementProgressBar() {
  if (progressCounter >= progressBarCanvas->width()) {
    progressCounter = 0;
  }
  progressBarCanvas->fillScreen(0);
  progressBarCanvas->drawLine(progressCounter, 1, progressCounter, 6, 0xFFFF);
  drawBitmap(0, 24, progressBarCanvas->getBuffer(), progressBarCanvas->width(), progressBarCanvas->height(), 0xFFFF, 0x0000);
  progressCounter++;
  lastChange = millis();
}

void AvrMatrixDisplay::resetProgressBar() {
  progressBarCanvas->fillScreen(0);
  drawBitmap(0, 24, progressBarCanvas->getBuffer(), progressBarCanvas->width(), progressBarCanvas->height(), 0xFFFF, 0x0000);
  progressCounter = 0;
}

void AvrMatrixDisplay::animateInput() {
  if (inputLogoAnimationFrame >= 16) {
    return;
  }

  if (micros() - prevInputLogoFrameTime < (1000000L / 15)) {
    return;
  }

  prevInputLogoFrameTime = micros();

  inputLogoAnimationFrame++;

  if (currentInputLogo < 0 || currentInputLogo > LOGO_MAX_VALUE) {
    return;
  }

  inputLogoCanvas->drawRGBBitmap(inputLogoAnimationFrame - 16, 0, logo_bitmapArray[currentInputLogo], 16, 16);
  drawRGBBitmap(0, 0, inputLogoCanvas->getBuffer(), inputLogoCanvas->width(), inputLogoCanvas->height());
  lastChange = millis();
}