/**
 * @file config.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2024-11-18
 * 
 * @copyright Copyright (c) 2024

 */
#include <Arduino.h>
#ifndef C_O_N_F_I_G__H
#define C_O_N_F_I_G__H


#define RUN_MAIN_CODE
#define USE_WAVESHARE

// SMAC connections
#define SMAC_NODE_NAME "CATEYES"
#define SMAC_NODE_ID   5
#define SMAC_LEFT_EYE_NAME "LEFT"
#define SMAC_RIGHT_EYE_NAME "RIGHT"

// WIFI connection
#define WIFI_SSID "defnet"
#define WIFI_PASS "iknowits42"

// I2C PIns
#define I2C_SDA_PIN  SDA
#define I2C_SCL_PIN  SCL

// What type for storing 'time' (in mseconds)
typedef unsigned long TIME_MS_t;

#define USE_ORIGINAL false
// This is the internal defintion of the TFT
#if USE_ORIGINAL
#define TFT_MAX_X 128
#define TFT_MAX_Y 160
#else
#define TFT_MAX_X 160
#define TFT_MAX_Y  80
#endif

// This TFT is interfaced weirdly - these define the
// display limits
#if USE_ORIGINAL
#define DISP_MAX_X 160
#define DISP_MIN_X   0
#define DISP_MAX_Y 103
#define DISP_MIN_Y  25
#define DISP_CENTER_X (DISP_MIN_X + (DISP_MAX_X-DISP_MIN_X)/2)
#define DISP_CENTER_Y (DISP_MIN_Y + (DISP_MAX_Y-DISP_MIN_Y)/2)
#else
#define DISP_MIN_X   0
#define DISP_MAX_X 160
#define DISP_MIN_Y  22
#define DISP_MAX_Y 104
#define DISP_CENTER_X (DISP_MIN_X + (DISP_MAX_X-DISP_MIN_X)/2)
#define DISP_CENTER_Y (DISP_MIN_Y + (DISP_MAX_Y-DISP_MIN_Y)/2)
#endif

// SPI Bus. MISO not in use. (it is the DC PIN)
#ifdef XIAO_S3
#define TFT_MOSI    GPIO_NUM_9
#define TFT_MISO    GPIO_NUM_8
#define TFT_CLK     GPIO_NUM_7

// command/Data pin for SPI (MOSI) (D2 or gpio 25)
#define TFT_DC GPIO_NUM_40

// Chip Select for SPI displays -CS1 is left, CS2 is right
#define TFT1_CS  GPIO_NUM_3
#define TFT1_RST GPIO_NUM_4

// Reset pin   (D3 or gpio26)
#define TFT2_CS  GPIO_NUM_1
#define TFT2_RST GPIO_NUM_2

// Backlight control (D13 or io4)`
// NOT conected on XIAO
#define TFT_BL  GPIO_NUM_NC
#endif

#ifdef FIREBEETLE
#define TFT_MOSI    GPIO_NUM_23
#define TFT_MISO    GPIO_NUM_19
#define TFT_CLK     GPIO_NUM_18

// command/Data pin for SPI (MOSI) (D2 or gpio 25)
#define TFT_DC GPIO_NUM_22

// Chip Select and Reset for left screen
#define TFT1_CS GPIO_NUM_4
#define TFT1_RST GPIO_NUM_14

//Chip select and reset for right screen
#define TFT2_CS GPIO_NUM_16
#define TFT2_RST GPIO_NUM_26

// Backlight control 
#define TFT_BL  GPIO_NUM_17
#endif

// These commands are defined in 'main'
extern void cmd_setOpenPcnt(Print *outdev, int tokCnt, char **tokens);
extern void cmd_setEyelidColor(Print *outdev, int tokCnt, char **tokens);
extern void cmd_setIrisColor(Print *outdev, int tokCnt, char **tokens);
extern void cmd_setPupilColor(Print *outdev, int tokCnt, char **tokens);


#endif
