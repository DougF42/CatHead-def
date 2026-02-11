/**
 * @file EyeDev.cpp
 * @author Doug F (doug@fajaardo.hm)
 * @brief 
 * @version 0.1
 * @date 2025-06-19
 * 
 * @copyright Copyright (c) 2025
 * 
 * This device controls one of the eyes.
 * NOTE: We are a 'Friend' to the Eye3 class!
 */
#include <Arduino.h>
#include "Dev_ColorTable.h"
#include "Dev_EyeControl.h"
#include "SMAC/Node.h"


/** = = = = = = = = = = = = = = = = =
 * @brief Construct a new Face Device:: Face Device object
 * 
 * @param inName Name of this device 'face'
 * @param lEye   - pointer to initialized left eye
 * @param rEye  - pointer to initialized right eye
 */

Dev_EyeControl::Dev_EyeControl( const char *inName, 
    int dc,  int reset_pin, int bl, int chipSelectPin, SPIClass *pspi)
    : DefDevice( inName)
{
    strncpy(version, DEV_FACE_VERSION, MAX_VERSION_LENGTH);
    lastSeqTime  = millis();

    myEye = new Eye3(inName, dc, chipSelectPin, reset_pin, bl, pspi);
    processPeriod = 1800L;  // default rate -  1 sample every 2 seconds
    periodicEnabled = false;

};


Dev_EyeControl::~Dev_EyeControl()
{
    return;
}


/**
 * @brief Initialize the screen colors and set initial state
 * 
 * 
 */
void Dev_EyeControl::setup()
{
    // a default setup for the eyes.
    myEye->setup(COLOR_RGB565_BLACK, COLOR_RGB565_GREEN, COLOR_RGB565_BLACK, 10, 20); // take default colors!
    myEye->setPupilShape(10.0, 55.0);
}


/** = = = = = = = = = = = = = = = = =
 * @brief process the next sequencer command
 * 
 */
void Dev_EyeControl::run_sequencer() {
    unsigned long now=millis();
    unsigned long elapsed;
    sequencer_t curSeq;

    if (! seqQueue.empty())
    {
        // Serial.printf("RUN sequence 1 step. Que currently has %lu steps", seqQueue.size());
        curSeq=seqQueue.front(); // peek at 1st entry
        elapsed = now -lastSeqTime;
        if ((curSeq.delay == 0) || (elapsed >= curSeq.delay))
        { // Time to 'do' this event.

            switch (curSeq.target)
            {
            case (TARG_LID):
                myEye->setEyelidColor(curSeq.value);
                break;

            case (TARG_IRIS):
                myEye->setIrisColor(curSeq.value);
                break;

            case (TARG_PUPIL):
                myEye->setPupilColor(curSeq.value);
                break;

            case (TARG_OPEN):
                myEye->setOpenPcnt(curSeq.value);
                break;

            case (TARG_SHAPE_A):
                myEye->setPupilShape(curSeq.value, NO_CHANGE);
                break;

            case (TARG_SHAPE_B):
                myEye->setPupilShape(NO_CHANGE, curSeq.value);
                break;

            case (TARG_PUP_DIR):
                // TODO:
                myEye->setPupilDirection(curSeq.value);
                break;

            case (TARG_PUP_ELEV):
                myEye->setPupilElev(curSeq.value);
                break;
            }
            seqQueue.pop();
            lastSeqTime = now;
        } // end of time-to-do-this-event
    }
}


/** = = = = = = = = = = = = = = = = =
 * @brief Updatethe display IF any changes
 *   also sends the color list.
 * 
 * @return ProcessStatus 
 */
ProcessStatus Dev_EyeControl::DoImmediate()
{
    ProcessStatus retVal = NODATA;

    run_sequencer();   // causes the sequencer to process next entry, if any

    if (myEye->updateIsNeeded())
    {
        myEye->updateDisplay();
        // Serial.println("Update eye");
    }

    return(retVal);
}

/** = = = = = = = = = = = = = = = = =
 * This periodically outputs the current
 * eye position, opening and color values
 * (Currently, the eye position is not implemented)
 */
ProcessStatus Dev_EyeControl::DoPeriodic()  
{
    // Open Pcnt, Eyelid color, Iris color, pupil color, lr_position, ud_position
    sprintf(SMACData.values, "%d,%04X,%04X,%04X,%d,%d,",
            myEye->getEyelidPcnt(),
            myEye->getEyelidColor(),
            myEye->getIrisColor(),
            myEye->getPupilColor(),
            0, // not implemented - placeholder
            0  // not implemented - placeholder
    );
    return(WIDGET_DATA);
}


/** = = = = = = = = = = = = = = = = =
 * Decode incoming commands and call the appropriate function
 * commands are in the 'CommandData' structure
 * Resonses are placed in the 'DataPacket' structure
 * Returns NO_HANDLED if the command is unknown, otherwise return
 *      the status from the individual commands
 */
ProcessStatus Dev_EyeControl::ExecuteCommand(char *command, char *params)
{
    ProcessStatus retVal;

    // Any generic 'device' commands?
    retVal = Device::ExecuteCommand(command, params);
    if (retVal == NOT_HANDLED)
    {
        scanParam(command, params);
        Serial.printf("Command string is: %s \r\n", command); // for debug

        if (isCommand("EOPN"))
            retVal = cmd_setOpenPcnt(argCount, arglist);
        else if (isCommand("SLID"))
            retVal = cmd_setEyelidColor(argCount, arglist);
        else if (isCommand("IRIS"))
            retVal = cmd_setIrisColor(argCount, arglist);
        else if (isCommand("SPUP"))
            retVal = cmd_setPupilColor(argCount, arglist);
        else if (isCommand("SHAP"))
            retVal = cmd_setPupilShape(argCount, arglist);
        else if (isCommand("SPOS"))
            retVal = cmd_setPupilPos(argCount, arglist);
        else if (isCommand("ELEV"))
            retVal = cmd_setPupilElev(argCount, arglist);
        else if (isCommand("WINK"))
            retVal = cmd_wink(argCount, arglist);
        else if ( isCommand("HELP") || isCommand("?") )
            retVal = cmd_help(argCount, arglist);

        else
        {
            // UNKNOWN command
            Serial.println("ERROR: Unknown command to Dev_EyeControl\r\n");
            sprintf(SMACData.values, "ERROR: Unknown Command");
            retVal = SYSTEM_DATA;
        }
    }
    Serial.printf("EXECUTE RETURNS %d\r\n", retVal);
    return (retVal);
}

/** = = = = = = = = = = = = = = = = =
 * HELP command - when requested, output
 *   the full list of available commands
 * 
 */
ProcessStatus Dev_EyeControl::cmd_help(int argCount, char **argv)
{
    sprintf(SMACData.values, "EOPN <pcnt>  - how wide the EYELID is open"); node->SendData(deviceID, false);
    sprintf(SMACData.values, "SLID <color> - color of the EYELID");         node->SendData(deviceID, false);
    sprintf(SMACData.values, "IRIS <color> - color of the IRIS");           node->SendData(deviceID, false);
    sprintf(SMACData.values, "SPUP <color> - color of the PUPIL");          node->SendData(deviceID, false);
    sprintf(SMACData.values, "SHAP <a_pcnt>,<b_pcnt> Shape of the PUPIL");  node->SendData(deviceID, false);
    sprintf(SMACData.values, "SPOS <pcnt>  - Position of the PUPIL");       node->SendData(deviceID, false);
    sprintf(SMACData.values, "ELEV <pcnt>  - elevation of the PUPIL" );     node->SendData(deviceID, false);
    sprintf(SMACData.values, "WINK <time>  - Cause the eye to wink");       node->SendData(deviceID, false);    sprintf(SMACData.values, "CYLN <time>  - Move eye like a cylong");      node->SendData(deviceID, false);

    return(NODATA);
}

/** = = = = = = = = = = = = = = = = =
 * @brief How wide open is the eye?
 * EOPN|<pcnt>>
 *      arg is percentage 0..100
 *
 * @param argCnt - how many arguments
 * @param argv   - list of arguments
 * @return ProcessStatus
 */
ProcessStatus Dev_EyeControl::cmd_setOpenPcnt(int argCnt, char **argv)
{
    ProcessStatus retVal = NODATA;
    uint32_t tmpPcnt = 100;
    Serial.printf("EOPN command. argCount= %d  argv[0]=%s ", argCnt, argv[0]);
    if  (argCnt>1) Serial.printf("   Argv[1]=%s", argv[1]);
    if (argCnt == 2)
    {
        retVal = getUint32(1, &tmpPcnt, "Eye:");
        if (retVal == NODATA)
        {
            myEye->setOpenPcnt(tmpPcnt);
        } else {
            return(retVal);
        }
    } else if (argCnt != 1)
    {
        retVal=SYSTEM_DATA;
        sprintf(SMACData.values,"ERROR:Wrong number of arguments");
    }

    return (retVal);
}


/** = = = = = = = = = = = = = = = = =
 * @brief Set the EYELID color. If NO color arguments, return the current colors
 *  SLID|<left>|[<right>]
 *      arg is tehe name of the color
 *      if <right> is ommitted, then set both to <left>
 * @param argCnt - how many arguments
 * @param argv   - list of arguments
 * @return ProcessStatus
 */
ProcessStatus Dev_EyeControl::cmd_setEyelidColor(int argCnt, char **argv)
{
    ProcessStatus retVal = NODATA;
    COLOR_t thisColor;

    if (argCnt == 2)
    { // decode left color
        thisColor = Dev_ColorTable::findColorCode(argv[1]);
        if (thisColor != NOCOLOR)
        {
            myEye->setEyelidColor(thisColor);
            retVal = NODATA;
        } else {
            sprintf(SMACData.values, "ERROR: unknown color ");
            retVal = SYSTEM_DATA;
        }

    } else if (argCnt != 1) {
        sprintf(SMACData.values, "ERROR:Wrong number of arguments");
        retVal = SYSTEM_DATA;
    }

    return (retVal);
}

/** = = = = = = = = = = = = = = = = =
 * @brief Set the IRIS color
 * IRIS|<color>
 *      <color> is the name of the color.
 *    If <color> is ommitted, return the current color.
 *      
 * @param argCnt - how many arguments
 * @param argv   - list of arguments
 * @return ProcessStatus
 */
ProcessStatus Dev_EyeControl::cmd_setIrisColor(int argCnt, char **argv)
{
    COLOR_t thisColor = NOCOLOR;
    ProcessStatus retVal = NODATA;
    Serial.println("IN setIrisColor");
    Serial.print(" Arg count is "); Serial.println(argCnt);


   if (argCnt == 2)
    { // decode left color
        thisColor = Dev_ColorTable::findColorCode(argv[1]);
        if (thisColor != NOCOLOR)
        {
            myEye->setIrisColor(thisColor);
            retVal = NODATA;
        } else {
            sprintf(SMACData.values, "ERROR: unknown color ");
            retVal = SYSTEM_DATA;
        }

    } else if (argCnt != 1) {
        sprintf(SMACData.values, "ERROR:Wrong number of arguments");
        retVal = SYSTEM_DATA;
    }

    return (retVal);
}


/** = = = = = = = = = = = = = = = = =
 * @brief Set the PUPIL Color
 *  SPUP|<color>>
 *      arg is tehe name of the color
 *      if <right> is ommitted, then set both to <left>
 * @param argCnt - how many arguments
 * @param argv   - list of arguments
 * @return ProcessStatus
 */
ProcessStatus Dev_EyeControl::cmd_setPupilColor(int argCnt, char **argv)
{//  
     COLOR_t thisColor = NOCOLOR;
    ProcessStatus retVal = NODATA;
    Serial.println("IN setPupilColor");
    Serial.print(" Arg count is "); Serial.println(argCnt);


   if (argCnt == 2)
    { // decode left color
        thisColor = Dev_ColorTable::findColorCode(argv[1]);
        if (thisColor != NOCOLOR)
        {
            myEye->setPupilColor(thisColor);
            retVal = NODATA;
        } else {
            sprintf(SMACData.values, "ERROR: unknown color ");
            retVal = SYSTEM_DATA;
        }

    } else if (argCnt != 1) {
        sprintf(SMACData.values, "ERROR:Wrong number of arguments");
        retVal = SYSTEM_DATA;
    }

    return (retVal);
}


/** = = = = = = = = = = = = = = = = =
 * @brief Set the shape of the pupil
 *     The shape is a percentage of the elid width/height.
 * 
 * FORMAT:   shap|<a_pcnt>,<b_pcnt>
 *    <a_pcnt> is the percentage (0..100) of the Eyelid_width
 *    <b_pcnt> is the percentage (0..100) of the Eyelid_height.
 */
ProcessStatus Dev_EyeControl::cmd_setPupilShape(int argcnt, char **argv)
{
    ProcessStatus retVal = NODATA;
    uint32_t apcnt;
    uint32_t bpcnt;
    retVal = getUint32(1, &apcnt, "Pupil:");
    if (retVal != NODATA) return(retVal);
    if ((apcnt < 0)|| (apcnt >100))
    {
        sprintf(SMACData.values, "ERROR: Bad value for pupil major axis - must be 0..100");
        return(SYSTEM_DATA);
    }

    retVal = getUint32(2, &bpcnt, "Pupil:");
    if (retVal != NODATA) return(retVal);
    if ((bpcnt < 0)|| (bpcnt >100))
    {
        sprintf(SMACData.values, "ERROR: Bad value for pupil major axis - must be 0..100");
        return(SYSTEM_DATA);
    }

    myEye->setPupilShape(apcnt, bpcnt);
    return(retVal);
    
}


/** = = = = = = = = = = = = = = = = =
 * @breif Set the position of the pupil
 *    The position is a percentage offset from center,
 *  using the eyelid width as max.
 * 
 * FORMAT: C|05|dd|SPOS|<pcnt>
 *     <pcnt> is -100 to 100 with 0 as center.
 */
ProcessStatus Dev_EyeControl::cmd_setPupilPos(int argcnt, char **argv)
{
    ProcessStatus retVal = NODATA;
    int32_t lr;
    retVal = getInt32(1, &lr, "Position");

    
    if (retVal != NODATA) 
    {
        return(retVal);
    }

    if ((lr < -100) || (lr > 100))
    {
        sprintf(SMACData.values, "ERROR: Bad value for Position. Must be -100...100");
        return(SYSTEM_DATA);
    }

    Serial.print("Dev_EyeControl::set position - position is "); Serial.println(lr);
    myEye->setPupilDirection(lr);
    return(retVal);
}


/** = = = = = = = = = = = = = = = = =
 * @Brief set the eyelid elevation
 *   The elevation is a percentage offset from center,
 *  using the eyelid height as max.
 * 
 * FORMAT: C|05|ELEV|<pcnt>
 * 
 */
 ProcessStatus Dev_EyeControl::cmd_setPupilElev(int argc, char **argv)
 {
    ProcessStatus retVal = NODATA;
    int32_t elev;
    retVal = getInt32(1, &elev, "Position");
    if (retVal != NODATA) return(retVal);
    if ((elev < -100) || (elev > 100))
    {
        sprintf(SMACData.values, "ERROR: Bad value for Position. Must be -100...100");
        return(SYSTEM_DATA);
    }

    myEye->setPupilElev(elev);
    return(retVal);
}


/** = = = = = = = = = = = = = = = = =
 * @brief initiate a winkon either the left or right eye
 *   FORMAT:  wink <time>
 * 
 * The wink takes 10 steps, at intervals of 'time'.
 * Wink is a sequence where we close - then open back up -
 * one (or both) eyelids.
 *
 */
ProcessStatus Dev_EyeControl::cmd_wink(int argcnt, char **argv)
    {
        int pickEyes = 0; // 0x1=left 0x2=right 0x3=both 0 = none selected
        ProcessStatus retVal = NODATA;        
        long unsigned int stepTime=0;
        sequencer_t seq;
        Serial.print(" In WINK - argcnt is "); Serial.println(argcnt);

        if (argcnt != 2)
        {
            sprintf(SMACData.values, "Error: Wrong argument count");
            retVal = SYSTEM_DATA;
        }
        else
        {
            retVal = getULONG(1, &stepTime, "step time");
            if (retVal == NODATA)
            {
                // - - - Close the eyelid
                for (int step = 100; step > 0; step -= 10)
                {
                    seq.delay = stepTime;
                    seq.target = TARG_OPEN;
                    seq.value = myEye->getEyelidPcnt() * step / 100;
                    //Serial.printf("PUSH CLOSED int no %d: Delay: %ld  OPEN  %lu\r\n", step, seq.delay, seq.value);
                    seqQueue.push(seq);
                }

                // - - - open the eyelid
                for (int step = 0; step <= 100; step += 10)
                {

                    seq.delay = stepTime;
                    seq.target = TARG_OPEN;
                    seq.value = myEye->getEyelidPcnt() * step / 100;
                    //Serial.printf("PUSH open: int no %d: Delay: %ld  OPEN  %lu\r\n", step, seq.delay, seq.value);
                    seqQueue.push(seq);
                }
            }

        }

        return (retVal);
    }
