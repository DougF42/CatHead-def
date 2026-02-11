/**
 * @file defines/operate on eyeball
 *   Uses the DFRobot_GDL library
 *
 * From outside to inside:
 *   (1) Oribit ( everything else...)
 *   (2) Eyelid (Covers the eye)
 *   (3) Iris
 *   (4) ball
 * 
 * NOTE: All user inputs are automatically converted
 *      from RGB565 to BGR565, which is appropriate for the
 *      current display chips.
 */
#include "Cateye_config.h"
#include "Eye3.h"
#include "CatScreen.h"
#include "DFRobot_GDL.h"

#define TASK_NOTIFY_INDEX 0

/**
 * @brief Draw a Line. Used for testing purposes
 * @param startX - x coord - start of line
 * @param endX   - x coord - end of line
 * @param startY - y coord - start of line
 * @param endY   - y coord - end of line
 * @param color  - color of this line (in BGR565 format)
 * 
 */
void Eye3::drawLine(int16_t startX, int16_t startY, int16_t endX, int16_t endY, COLOR_t color)
{
    scrn->drawLine(startX, startY, endX, endY, Dev_ColorTable::toBGR(color));
}


/**
 * @brief Set up display, ensure variables are initialized
 * @param dc - Data/Command
 * @param cs - Chip select for display
 * @param rst - reset
 * @param bl  - backlight
 * @param pspi - pointer to SPI
 */
Eye3::Eye3(const char *name, int dc, int cs, int rst, int bl, SPIClass *pspi)
{
    _name = strdup(name);
    cs_pin_number = cs;
    char buffer[35];
    snprintf(buffer, sizeof(buffer), "%s_EYELID", name);
    _eyeLid= Ellipse2(std::string(buffer));
    snprintf(buffer,sizeof(buffer), "%s_PUPIL", name);
    _pupil = Ellipse2 (std::string(buffer));

    //scrn = new DFRobot_ST7735_128x160_HW_SPI(dc, cs, rst, bl);
    scrn = new CatScreen(dc, cs, rst, bl, pspi);

    updateNeededFlag=false;  // cant do an update yet!
    scrn->begin();
    scrn->fillScreen(Dev_ColorTable::toBGR(COLOR_RGB565_BLUE));

    _centerX = DISP_CENTER_X;
    _centerY = DISP_CENTER_Y;
    _pupil_center_x = _centerX;
    _pupil_center_y = _centerY;
    _eyeLidWidth = (DISP_MAX_X-DISP_MIN_X)/2;
    _eyeLidHeight = (DISP_MAX_Y - DISP_MIN_Y)/2;
    _newDirectionX = 0;
}


Eye3::~Eye3()
{
    return;
}


/**
 * @brief Initial setup - Initialize the parts of the eye
 *   we assume the eyelid is open 100%
 *  input colors should be 'normal' RGB565 format
 * @param eyelidColor the initial color for the eyelid.
 * @param irisColor   the initial color for the iris.
 * @param eyeballColor the initial color for the eyeball
 * @param eyeballDia   the diameter (in screen coords) of the eyeball
 */
bool Eye3::setup(COLOR_t eyelidColor, COLOR_t irisColor, COLOR_t pupilColor, int pupilDiaX, int pupilDiaY)
{
    #ifdef USE_SEPARATE_TASK
    xTaskCreate(runDisplay, "DisplayTask", 4096, this, 5, &myTask);
    trigger = xSemaphoreCreateBinary();
    xSemaphoreGive(trigger);
    #endif

    setEyelidColor(eyelidColor);       // New eyelid color
    setIrisColor(irisColor);         // New iris color
    setPupilColor(pupilColor);
    _newEyelidPcnt = 100;              // New eyelid pcnt
    _newDirectionX = 0;              // -100...0...100

    // Pupil
    _pupil.setup(pupilDiaX, pupilDiaY, _pupil_center_x, _pupil_center_y);
    updateNeededFlag=true;
    return (true);
}


/**
 * @brief Set how far the eyelid is open (y-axis)
 * @param pcnt - the percentage (0..100) the eyelid is open
 */
void Eye3::setOpenPcnt(int pcnt)
{
    _newEyelidPcnt = pcnt;
    updateNeededFlag=true;
}


/**
 * @brief Set the color of the Eyelid
 * @param color - the color of the eyelid in RGB565 format
 */
void Eye3::setEyelidColor(COLOR_t color)
{
    _eyeLidColorInt = Dev_ColorTable::toBGR(color);
    updateNeededFlag=true;
}


/**
 * @brief set the background color
 * @param color - the new IRIS color in RGB565 format
 */
void Eye3::setIrisColor(COLOR_t color)
{
    _irisColorInt = Dev_ColorTable::toBGR(color);
    updateNeededFlag=true;
}

/**
 * Set the color of the pupil
 * @param color - the color of the pupil in RGB565 format
 */
void Eye3::setPupilColor(COLOR_t color)
{
    _pupilColorInt = Dev_ColorTable::toBGR(color);
    updateNeededFlag=true;
}


/**
 * @brief Set the shape of the eye 
 *     These are expressed as percent of max (eyelid) width/height.
 * The a and b values must be 0...100.
 * 
 * @param a - semi-major (horiz) axis, percent of EYELID max height.
 * @param b - semi-minor (vert) axis, percent of EYELID max width.
 */
void Eye3::setPupilShape(int aPcnt, int bPcnt)
{

    _pupilWidth  =  (aPcnt==NO_CHANGE)? _pupilWidth  : (aPcnt*_eyeLidWidth)/100;
    _pupilHeight =  (bPcnt==NO_CHANGE)? _pupilHeight : (bPcnt*_eyeLidHeight)/100;
    float  pupilY = (bPcnt*_eyeLidWidth)/100;
    updateNeededFlag = true;
    _pupil.setShape(_pupilWidth, _pupilHeight);
}


/**
 * @brief Set the direction of the eye
 *    This is done by offsetting the h value of the pupil from center.
 * 
 * @param newdir  is -100 (left) to +100(right) 0 is straight ahead
 */
void Eye3::setPupilDirection(int newDir)
{
    int offset = (newDir * _eyeLidWidth)/100.0; // offset from center
   // Serial.printf("Eye3:pupil center is %d\r\n", _centerX);
    _pupil_center_x = _centerX + offset;
  //  Serial.printf("---- setPupilDirection-  New center is %d\r\n", _pupil_center_x);
    _pupil.set_Position(_pupil_center_x, NO_CHANGE);
    updateNeededFlag = true;
}

/**
 * @brief Set the elevation of the eye (Up/Down)
 *    This is done by offsetting the k value of the pupil from center.
 * 
 * @param newUD - is the percentage above/below center. 
 *    Range -100 to 100, 0 is senter
 */
 void Eye3::setPupilElev(int newUD)
{
    int offset = (newUD * _eyeLidWidth)/100.0; // offset from center
    _pupil_center_y = _centerY + offset;
    _pupil.set_Position(NO_CHANGE, _pupil_center_y);
    updateNeededFlag = true;
}



/**
 * Pick the color for a given x,y position
 *  
 * @param x - the x coordinate (in ellipse space)
 * @param y - the y coordinate (in ellipse space)
 * @return - the GBR565 (internal) color at that point
 */
COLOR_t Eye3::whatColor(int x, int y)
{
    COLOR_t pigment;
    // Outside Eyelid?
    if (_eyeLid.isOutside(x, y))
    {
        pigment = _eyeLidColor;
    }
    else if (_pupil.isInside(x, y))
    {
        pigment = _pupilColor;
    }
    else
    {
        // Serial.print("Iris at "); printPoint(x,y,true);
        pigment = _irisColor;
    }
    //Serial.println ( findColor(pigment));
    return (pigment);
}


/**
 * @brief re-draw the screen, using current parameters
 *
 */
void Eye3::drawEye()
{
    static bool firstTime=true;
    if (firstTime) {
        //_pupil.dumpElipse();
        firstTime=false;
    }

    updateDisplay();
}


/**
 * @brief Update the display upon demand.
 *    it should be run when something changes
 * 
 */
void Eye3::updateDisplay()
{
   uint32_t notifyValue = 0;
    // Serial.println("In updateDisplay");

    // Update the double-buffered info...
    _eyeLidColor = _eyeLidColorInt;
    _irisColor = _irisColorInt;
    _pupilColor = _pupilColorInt;

    // re-define the eyeLid elipse using the current height percentage
    // Serial.print("new Eylid pct is "); Serial.println(_newEyelidPcnt);
    int curHeight = (_newEyelidPcnt * _eyeLidHeight) / 100;
    _eyeLid.setup(_eyeLidWidth, curHeight, DISP_CENTER_X , DISP_CENTER_Y);
    //_eyeLid.dumpElipse();

    int x, y;  // the current line/column
    int prevX; // the next X to start a line at.
    int prevPigment;
    int newPigment = 99999;

    
    //
    // The Y axis (eachline) are plotted from the center
    // outward, evenly. This helps to smooth out
    // Eyeball Animations.
    bool doingTop=true;
    int range = 0;
    while(range < ((DISP_MAX_Y-DISP_MIN_Y)/2) )
    {
        if (doingTop)
            {
                y = DISP_CENTER_Y +range;
                doingTop=false;
                // Serial.printf("PRIMARY (Y=%5d)  y=%5d ", y1, y);
            } else {
                y = DISP_CENTER_Y - range;
                doingTop=true;
                // Serial.printf("...  y=%5d\r\n", y);
                range++;
            }

        // For each line
        prevX = DISP_MIN_X;
        prevPigment = whatColor(prevX, y); // initial color for this line

        // - - - - left to right
        for (x = DISP_MIN_X; x < DISP_MAX_X; x++) 
        {
            newPigment = whatColor(x, y);

            // has color changed? if so, draw prev line segment
            if (newPigment != prevPigment)
            {
               // Serial.printf("LINE %3d Color %5d from %3d to %3d \r\n", y, prevPigment, prevX, x);
                scrn->drawFastHLine(prevX,y,x-prevX,prevPigment);
                prevPigment = newPigment;
                prevX = x;
            }
        }

        // Complete the last segment on the line
        //Serial.printf("LINE %3d Color %5d from %3d to %3d (END)\r\n\r\n", y, prevPigment, prevX, x);
        scrn->drawFastHLine(prevX,y,(x-prevX),prevPigment);
    }
    updateNeededFlag=false;
}


/**
 * @brief print a x,y point
 * @param x - the x coordinate
 * @param y - the Y coordinate
 * @param eolFlag - if true, add EOL
 */
void Eye3::printPoint(int x, int y, bool eolFlag)
{
    Serial.print("(");
    Serial.print(x);
    Serial.print(",");
    Serial.print(y);
    Serial.print(")");
    if (eolFlag)
        Serial.println(" ");
}
