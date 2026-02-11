/**
 * @file Eye2.h - define an eyeball
 * 
 */
#ifndef E_Y_E_B_A_L_L___H
#define E_Y_E_B_A_L_L___H

#include "Cateye_config.h"
#include "Dev_ColorTable.h"
#include "CatScreen.h"
#include "DFRobot_GDL.h"
#include "Ellipse2.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

class Eye3
{
private:

    //DFRobot_ST7735_128x160_HW_SPI *scrn;
    CatScreen *scrn;
    bool updateNeededFlag;
    int cs_pin_number;
    char *_name;
    Ellipse2 _eyeLid;
    Ellipse2 _pupil;

    int _eyeLidWidth; 
    int _eyeLidHeight;
    int _centerX;    // offset from screen 0,0 to center of eye (semi-major of orbit)
    int _centerY;    // offset from screen 0,0 to center of eye (semi-minor of orbit)
    int _pupil_center_x; // location of pupil center (left-to-right)
    int _pupil_center_y; // location of pupil center (up-to-down)
    int _pupilWidth;
    int _pupilHeight;
    int _newDirectionX; // The percent to move the center. - is left, + is right, 0 is straight ahead

    // COLORS - ALL colors stored in BGR565 format (MUST be converted
    // from RGB565 via  toRGB() fuction)
    COLOR_t _eyeLidColor;  // current eyelid color
    COLOR_t _irisColor;    // Iris color. default 'yellow'
    COLOR_t _pupilColor; // pupil - normally back.

    // Intermediate values
    // The variuous set* routines give these a value,
    // the subtask reads these when its ready to update them.        
    COLOR_t _eyeLidColorInt;  // New eyelid color
    COLOR_t _irisColorInt;    // New iris color
    COLOR_t _pupilColorInt;   // New pupil color
    int _newEyelidPcnt;   // New eyelid pcnt

    #ifdef USE_SEPARATE_TASK
    xSemaphoreHandle trigger; // used to trigger an update
    TaskHandle_t myTask;
    #endif


// internal utilities
    void updateDisplay(); //background task

    COLOR_t whatColor(int x, int y); /// pick the color
    void printPoint(int x, int y, bool eolFlag=false );
    //void reflectLine(int x, int y, int x1, int y1, COLOR_t color);
    
public:
    Eye3( const char *name, int dc, int cs, int rst, int bl, SPIClass *pspi);
    ~Eye3();

    bool setup(COLOR_t eyelidColor=COLOR_RGB565_OLIVE, COLOR_t irisColor=COLOR_RGB565_GREEN, 
                    COLOR_t pupilColor=COLOR_RGB565_BLACK, int pupilDiaX=10, int pupilDiaY=10);
    void drawEye();
    void drawLine(int16_t startX, int16_t startY, int16_t endX, int16_t endY, COLOR_t color);
    
// SETTING  DIMENSIONS
    
    #ifdef TEST_DISPLAY
    void testLine();
    #endif

    #ifdef TEST_DISPLAY1
    void testLine1();
    #endif

    #ifdef TEST_COLOR_PICK
    void testColorPick();
    #endif

    bool updateIsNeeded() {return (updateNeededFlag); };

    int getCenterX() {return (_centerX); };
    int getCenterY() {return (_centerY); };
    
    // Configuration commands
    void setOpenPcnt(int pcnt);     // how wide is the eye open?

    void setEyelidColor(COLOR_t color);
    void setIrisColor(COLOR_t color);
    void setPupilColor(COLOR_t color);
    void setPupilShape(int a, int b);
    void setPupilDirection(int direction);
    void setPupilElev(int newUD);

    COLOR_t getEyelidColor() {return(  Dev_ColorTable::toRGB(_eyeLidColorInt));  };
    COLOR_t getIrisColor() {return(  Dev_ColorTable::toRGB(_irisColorInt));  };
    COLOR_t getPupilColor() {return(  Dev_ColorTable::toRGB(_pupilColorInt));  };
    int getEyelidPcnt() { return( _newEyelidPcnt); };
    friend  class Dev_Face;      // ALLOW FACEdevice free reign on our stuff!
    friend class Dev_EyeControl;     // ALLOW EyeControl free reign on our stuff!
};

#endif