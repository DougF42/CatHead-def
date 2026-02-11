/**
 * @file CatScreen.cpp
 * @author Doug F (doug@fajaardo.hm)
 * @brief  Driver For GDL library for Waveshare 0.96 inch  LCD screen
 * @version 0.1
 * @date 2025-01-22
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#include "CatScreen.h"

/**
 * @brief NEW init command sequence
 *    taken from DFRobot_ST7735S_R128x160_initCmd[]
 * 
 */
static const uint8_t PROGMEM Catscreen_ST7735S_R128x160_initCmd[] = {
  //cmd delayFlag/argsNum argsValue Delay (over 255) Delay / 255
//flag
0x01, 0x11, 0x80, 0x00, 120,/*0x11：Exit sleep mode command, 0x80: the highest bit represents whether to delay,
1 represents delay, 0 represents no delay, the last 1 represents the number of parameters following the command, 0 represents no parameters
0x00: indicates a multiple of 255 when delaying, such as a delay of 120ms, can be written as 0x00, 120
Actual delay time = 0x00 * 255 + 120ms */
0x01, 0x21, 0,//0x21Turn on reverse display, no parameters, no delay
0x01, 0xB1, 3, 0x05, 0x3C, 0x3C,//Frame rate control (normal mode) (GM [1: 0] 00)
0x01, 0xB2, 3, 0x05, 0x3C, 0x3C,//Frame rate control (idle mode)
0x01, 0xB3, 6, 0x05, 0x3C, 0x3C, 0x05, 0x3C, 0x3C,//Frame rate control (local mode)
0x01, 0xB4, 1, 0x03,//Reverse control  (DEF 1232024)
//0x01, 0xB6, 3, 0xA2, 0x02, 0x84,//Frame rate control (idle mode)

0x01, 0xC0, 3, 0x28, 0x08, 0x04,//Power consumption control
0x01, 0xC1, 1, 0xC0,//Power consumption control
0x01, 0xC2, 2, 0x0D, 0x00,//Power consumption control
0x01, 0xC3, 2, 0x8D, 0x2A,//Power consumption control
0x01, 0xC4, 2, 0x8D, 0xEE,//Power consumption control
0x01, 0xC5, 1, 0x1A,//VCOM
//0x01, 0x20, 0, 
0x01, 0x3A, 1, 0x05,//Color mode settings
0x01, 0x36, 1, 0xc0,//(0x36)MADCTL memory data access control commands
//0x01, 0x2A, 4, 0x00,0x00,0x00,0x4F,//(0x36)MADCTL memory data access control commands
//0x01, 0x2B, 4, 0x00,0x00,0x00,0x9F,//(0x36)MADCTL memory data access control commands

0x01, 0xE0, 16,0x04, 0x22, 0X07, 0X0A, 0X2E, 0X30, 0x25, 0x2A, 0X28, 0X26, 0X2E, 0X3A, 0X00, 0X01, 0X03, 0x13,
0x01, 0xE1, 16,0x04, 0x16, 0X06, 0X0D, 0X2D, 0X26, 0x23, 0x27, 0X27, 0X25, 0X2D, 0X3B, 0X00, 0X01, 0X04, 0x13,
//0X01, 0X13,0,
0x01, 0x29, 0,
0x00
//The first column 0x01 and 0x00 are used to distinguish whether the array ends
//format:flag-cmd-argNs-args-(time)
};



//* FROM DFRobot_ST77355.h:
/*
  ---- Note 'init' argument
#define GDL_IF_PB_DEV(name, type, init, interface)    sGdlIFDev_t name = {(uint8_t)type, init, interface};
*/
GDL_IF_PB_DEV(catscreen_Dev_ST7735S_R128x160_HW_SPI, DEV_TYPE_SCREEN, (uint8_t *)Catscreen_ST7735S_R128x160_initCmd, IF_COM_HW_SPI);

/**
 *  
 *
 * @brief REFEDINE gdl_Dev_ST7735S_R128x160_HW_SPI to our own display
 * From 
 */

extern sGdlIFDev_t catscreen_Dev_ST7735S_R128x160_HW_SPI;

//  Reduced form 128x160
#define ST7735S_R128x80_IC_WIDTH 128
#define ST7735S_R128x80_IC_HEIGHT 160


CatScreen::CatScreen(uint8_t dc, uint8_t cs, uint8_t rst, uint8_t bl, SPIClass *pspi)
  :DFRobot_GDL(&catscreen_Dev_ST7735S_R128x160_HW_SPI, ST7735S_R128x80_IC_WIDTH, ST7735S_R128x80_IC_HEIGHT, dc, cs, rst, bl,pspi){
  setDriverICResolution(ST7735S_R128x80_IC_WIDTH, ST7735S_R128x80_IC_HEIGHT);
  madctlReg.madctl = ST7735S_MADCTL;
  madctlReg.args.value = ST7735S_R128x160_MADCTL_RGB;
  invertOffCmd = ST7735S_INVOFF;
  invertOnCmd = ST7735S_INVON;
}

CatScreen::~CatScreen(){}
void CatScreen::begin(uint32_t freq)
{
  begin(NULL, freq);
}

void CatScreen::begin(devInterfaceInit fun, uint32_t freq)
{
  gdlInit(freq,fun);
  initDisplay();
  setRotation(1);
  setColorMode(COLOR_MODE_RGB565);
}

void CatScreen::setDisplayArea(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
  //if((x + w ) > _width || (y + h) > _height) ;
  //Serial.println(rotation);
  switch(rotation){
      case 0:
      case 2:
            _xStart = 2;
            _yStart = 1;
            break;
      case 1:
      case 3:
            _xStart = 1;
            _yStart = 2;
            break;
  }
 // Serial.println(_xStart);
 // Serial.println(_yStart);
  sendCommand(ST7735S_COLSET);
  sendData16(_xStart + x);
  sendData16(_xStart + x + w -1);
  sendCommand(ST7735S_RAWSET);
  sendData16(_yStart + y);
  sendData16(_yStart + y + h -1);
  sendCommand(ST7735S_RAMWR);
  //sendColor(color, (uint32_t)w*h);
}
void CatScreen::pushColor(uint8_t *color,uint32_t len){
     uint16_t col = color[1]<<8 | color[0];
     sendColor(col, len);
}