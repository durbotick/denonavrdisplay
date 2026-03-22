#ifndef _AVR_MATRIX_DISPLAY_H
#define _AVR_MATRIX_DISPLAY_H
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Fonts/picopixel.h>
#include "LogoGraphics.h"

class AvrMatrixDisplay : public MatrixPanel_I2S_DMA {
public:
  AvrMatrixDisplay(const HUB75_I2S_CFG& opts)
    : MatrixPanel_I2S_DMA(opts) {}

  void updateVolume(float volume, int maxVolume, bool isMuted);
  void updateVideoMode(char videoMode[]);
  void updateAudioMode(char audioMode[]);
  void updateInput(int input);
  void updatePowerState(bool powerState);
  void incrementProgressBar();
  void resetProgressBar();
  void update();

private:
  void animateOff();
  void animateInput();
  void updateBrightness();
  void setBrightnessLevel(int brightness);
  GFXcanvas16 *inputLogoCanvas = new GFXcanvas16(16, 16);
  GFXcanvas16 *volumeBarsCanvas = new GFXcanvas16(48, 16);
  GFXcanvas1 *audioInfoCanvas = new GFXcanvas1(64, 8);
  GFXcanvas1 *videoInfoCanvas = new GFXcanvas1(64, 8);
  GFXcanvas1 *progressBarCanvas = new GFXcanvas1(64, 8);
  uint16_t progressCounter = 0;
  uint16_t inputLogoAnimationFrame = 0;
  uint32_t lastChange = 0;
  uint32_t prevInputLogoFrameTime = 0;
  uint32_t prevOffFrameTime = 0;
  int currentInputLogo = LOGO_UNKNOWN;
  int brightLevel = 128;
  int dimLevel = 16;
  int currentBrightness = 128;
  int offX = 0;
  int offY = 0;
  int offXDirection = 1;
  int offYDirection = 1;
  bool isOff = true;
  uint16_t currentOffColor = 0x0000;
};

#endif  // _AVR_MATRIX_DISPLAY_H
