/**
 * @file ScreenDef.h
 * @author Doug F (doug@fajaardo.hm)
 * @brief   This defines a driver for the SPI screen in hand...
 * @version 0.1
 * @date 2025-01-22
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#ifndef S_C_R_E_E_N__D_E_F__H
#define S_C_R_E_E_N__D_E_F__H

#include "DFRobot_GDL.h"
#include "DFRobot_Type.h"
#include <Arduino.h>
#include "Print.h"
#include "Frame/Adafruit_GFX.h"
#include "Interface/DFRobot_IF.h"
#include "Drivers/DFRobot_LCDType.h"
#include "Fonts/gdlFontDef.h"
// #include "DFRobot.h"
#ifdef ARDUINO_SAM_ZERO
#include <DFRobot_Flash_Font.h>
#include <W25Q.h>
#endif
#define COLOR_MODE_SINGLE  0
#define COLOR_MODE_RGB111  1
#define COLOR_MODE_RGB565  2
#define COLOR_MODE_RGB666  3
#define COLOR_MODE_RGB888  4

// BASED ON  FRobot_ST7735_128x160_HW_SPI  class
class CatScreen : public DFRobot_GDL
{
public:
    CatScreen(uint8_t dc, uint8_t cs = GDL_PIN_NC, uint8_t rst = GDL_PIN_NC, uint8_t bl = GDL_PIN_NC, SPIClass *pspi = &SPI);
    ~CatScreen();
    void begin(uint32_t freq = 0);
    void begin(devInterfaceInit fun, uint32_t freq = 0);

protected:
    void setDisplayArea(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
    void pushColor(uint8_t *color, uint32_t len);
};
#endif