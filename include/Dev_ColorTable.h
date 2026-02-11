/**HEADER
 * 
 */

/**
 * @file Dev_ColorTable.h
 * @author Doug F (doug@fajaardo.hm)
 * @brief Define and look up colors
 * @version 0.1
 * @date 2025-06-19
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#pragma once
#include "SMAC/DefDevice.h"
#include "Cateye_config.h"
#include "DFRobot_GDL.h"

#define COLOR_TABLE_VERSION "1.0.0"

// Related to Color...
#ifndef COLOR_t
typedef uint16_t COLOR_t;
#endif
#define NOCOLOR 0x0001
class Dev_ColorTable : public DefDevice
{
    public:
        Dev_ColorTable(const char *name);
        ProcessStatus DoPeriodic() override;
        ProcessStatus  ExecuteCommand (char *command, char *params=NULL) override;
        static const char* findColorName(COLOR_t rgbCode);  // given code, what name?
        static COLOR_t findColorCode(const char *name); // given name, what color code?
        static uint16_t RGB888toRGB565(const char *bgr888); // convert BGR888 to RGB565
        static uint32_t RGB565toRGB888(uint16_t *rgb565); // convert RGB565 to RGB888
        static COLOR_t toBGR(COLOR_t rgb);              // Convert the code to BGR
        static COLOR_t toRGB(COLOR_t gbr);              // Convert BGR to RGB
        static void dumpColorList(Print *dest);
        static const char * getColorName(int idx);
        static int getColorValue(int idx);
};