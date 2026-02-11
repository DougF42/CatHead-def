/**
 * @file Dev_ColorTable.cpp
 * @author Doug F (doug@fajaardo.hm)
 * @brief 
 * @version 0.1
 * @date 2026-01-01
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#include "Dev_ColorTable.h"
#include "SMAC/Node.h"

typedef struct
{
  COLOR_t value;
  const char *name;
} colorList_t;

static colorList_t myColors[]={
{ COLOR_RGB565_BLACK, "BLACK"},
{ COLOR_RGB565_NAVY,  "NavyBlue"},
{ COLOR_RGB565_DGREEN,"darkGreen" },
{ COLOR_RGB565_DCYAN, "cyan"},
{ COLOR_RGB565_MAROON,"DeepRed"},
{ COLOR_RGB565_PURPLE,"purple"},
{ COLOR_RGB565_OLIVE, "OliveGreen"},
{ COLOR_RGB565_LGRAY, "lightWhite"},
{ COLOR_RGB565_DGRAY, "DarkGray"} ,
{ COLOR_RGB565_BLUE,  "blue"}, 
{ COLOR_RGB565_GREEN, "green"},
{ COLOR_RGB565_CYAN,   "cyanBlue"},
{ COLOR_RGB565_RED,    "red"},
{ COLOR_RGB565_MAGENTA, "magenta"},
{ COLOR_RGB565_YELLOW, "yellow"},
{ COLOR_RGB565_ORANGE, "Orange"},
{ COLOR_RGB565_WHITE,  "white"},
{ COLOR_RGB565_PINK,   "Pink"},
{ COLOR_RGB565_SKYBLUE, "SkyBlue"},
{NOCOLOR, "NOCOLOR" },  // must be last color
};

Dev_ColorTable::Dev_ColorTable(const char *name) : DefDevice(name)
{
      strncpy(version, COLOR_TABLE_VERSION, MAX_VERSION_LENGTH);
      immediateEnabled=false;
      periodicEnabled=false;
      processPeriod = 5000;    // default

}

/**
 * @brief Each time thru, output the full color table
 *    NOTE: output values are BGR888 format!
 * @return ProcessStatus 
 */
ProcessStatus Dev_ColorTable::DoPeriodic()
{
    int colrIdx;
    for (colrIdx=0; myColors[colrIdx].value!=NOCOLOR; colrIdx++)
    {
        sprintf(SMACData.values, "%s,%ul", myColors[colrIdx].name, myColors[colrIdx].value);
        node->SendData(deviceID ,false);
    }
    return(WIDGET_DATA);
}

/**
 * @brief ExecuteCommand
 *  There are no device specific commands. 
 *  This is only included so we respond to
 *  allow this device to respond to 'standard'
 *  device commands, most notably 
 *  the 'DOPP' (do periodic immediatly, one time)
 *  command.
 * 
 * 
 * @param command 
 * @param param 
 * @return ProcessStatus 
 */
 
ProcessStatus Dev_ColorTable::ExecuteCommand(char *command, char *params)
{
    ProcessStatus retVal;

    // Any generic 'device' commands?
    retVal = Device::ExecuteCommand(command, params);
    if (retVal == NODATA)
    {
        sprintf(SMACData.values, "ERROR: Unknown command");
        return(SYSTEM_DATA);
    }
    return(retVal);
}


/** = = = = = = = = = = = = = = = = 
 * @brief translate RGB color code into a user-friendly name
 * 
 * @param rgbCode 
 * @return const char* 
 * = = = = = = = = = = = = = = = = 
 */
const char* Dev_ColorTable::findColorName(COLOR_t rgbCode)
{
  int idx;
  for (idx=0; myColors[idx].value !=NOCOLOR; idx++)
  {
    if (myColors[idx].value == rgbCode) break;
  }

  return(myColors[idx].name);
}

/**  = = = = = = = = = = = = = = = = 
 * @brief Convert BG888 colors to BGR565 format
 * 
 * @param  bgr888 - incoming value as a string. 
 *     May be hex (starting with 0x),
 *     OR May be Octal (1st char is '0'),
 *     OR DECIMAL - 1st char is 1-9
 * 
 * @return uint16_t - the BGR565 value
 */

uint16_t Dev_ColorTable::RGB888toRGB565(const char *bgr888)
{
  char *endptr;
  long int val;
  if (bgr888[0] == '#')
  {
    val = strtol(bgr888 + 1, &endptr, 16);
  }
  else
  {
    val = strtol(bgr888, &endptr, 0);
  }

  if (( endptr != nullptr) && ( *endptr != 0 ))
  {
    return(NOCOLOR);
  }
  
  int red      = (val>>19)  & 0x1F;  // 5 bits
  int green    = (val>>10)  & 0x3F;  // 6 bits
  int blue     = (val>>3)   & 0x1F; // 5 bits
  uint16_t res = (red<<11) | (green<<5) | blue;
  return(res);
}


/** = = = = = = = = = = = = = = = = 
 * Brief: Convert RGB565 to RGB888
 * params:  rgb5654 the color (rgb565 int) to be converted
 */
uint32_t RGB565toRGB888(COLOR_t rgb565)
{
  uint32_t red    = (rgb565 & 0x00F800) << 8;
  uint32_t green  = (rgb565 & 0x0007E0) << 5;
  uint32_t blue   = (rgb565 & 0x00001F) << 3;
  uint32_t res    = red+green+blue;
  return(res);
}



/* = = = = = = = = = = = = = = = = 
 * @brief Translate a color name into its code
 *
 * @param name - the color to translate. 3 formats
 *      are accepted:
 *      1st char is alphabetic it is the name of a color.
 *      OR 1st 2 chars are 0x, it is in HEX.
 *      OR 1st char is 0,  it is in OCTAL
 *      Otherwise it is decimal.
 *
 *  Note that when converting from RGB8 to RGB565, we
 *  drop 2 or 3 bits from each color.
 * 
 * @return the RGB565 value for the color if found. 
 *         NOCOLOR if not found
 * = = = = = = = = = = = = = = = = 
 */
COLOR_t Dev_ColorTable::findColorCode(const char *name)
{
  COLOR_t result = NOCOLOR;

  if (name[0] == '#')
  { // #hhhhhh
    result = RGB888toRGB565(name);
  }
  else if (isdigit(name[0]))
  { // assume this is Numeric representation
    result = RGB888toRGB565(name);
  }
  else
  {  // find it in my colors
    for (int idx = 0; myColors[idx].value != NOCOLOR; idx++)
    {
      if (0 == strcasecmp(name, myColors[idx].name))
      {
        result = myColors[idx].value;
        break;
      }
    }
  }
  return (result);
}

/* = = = = = = = = = = = = = = = = 
 * @brief convert RBG565 RGB to RGB565 BGR
 *  this swaps 1st 5 bits and last 5 bits,
 *    (bits 0-4 and 15-11 or Blue and Red)
 * leaving the rest (5-10) untouched.
 *   2^5=32
 *   
 * for consistancy, 'NOCOLOR' is never changed!
 * = = = = = = = = = = = = = = = = 
 */
COLOR_t Dev_ColorTable::toBGR(COLOR_t rgb)
{
  COLOR_t result;
  if (rgb == NOCOLOR) return(rgb);
  #ifdef USE_WAVESHARE
  result =  (rgb&0x7E0);    // keep green
  result |= (rgb>>11) & 31; // R -> B
  result |=  (rgb & 31)<<11; // B->R
  #else
  result=rgb;
#endif
  return result;
}


/** = = = = = = = = = = = = = = = = 
 * @brief convert the BGR format to RGB.
 *    This is a 'front end' to the  toBGR
 * method, the two conversions are symetric,
 * just flip the 1st 5 and last 5 bits.
 *
 * @param bgr   - the BGR value to convert
 * @return COLOR_t  - the converted value
 * = = = = = = = = = = = = = = = = 
 */
COLOR_t  Dev_ColorTable::toRGB(COLOR_t gbr)
{
  return (toBGR(gbr));
}



/** = = = = = = = = = = = = = = = =
 * @brief Dump a list of valid colors to the given Print class
 * = = = = = = = = = = = = = = = =  
 */
void Dev_ColorTable::dumpColorList(Print *toMe)
{

    for (int idx=0; myColors[idx].value != NOCOLOR; idx++)
    {
        toMe->print( myColors[idx].name );
        toMe->print("  ");
        toMe->println(  myColors[idx].value, HEX);
    }
}


/** = = = = = = = = = = = = = = = =
 * @brief get the name of a specific color by index
 * 
 * NOTE: There is no control over the value of idx,
 * this should only be used with a sequential index
 * starting with 0.
 * 
 *  @returns pointer to the name, or nullptr if at
 * end of list.
 * = = = = = = = = = = = = = = = =  
 */
 const char * Dev_ColorTable::getColorName(int idx)
 {
  if ( myColors[idx].value == NOCOLOR) return(nullptr);
  return(myColors[idx].name);
 }

 /** = = = = = = = = = = = = = = = =
  * @brief get the value of a specifc color by index.
 *  * NOTE: There is no control over the value of idx,
 * this should only be used with a sequential index
 * starting with 0.
 * @return The value of the selected color, or NOCOLOR.
 * = = = = = = = = = = = = = = = =  
 */
int Dev_ColorTable::getColorValue(int idx)
{
  return(myColors[idx].value);
}