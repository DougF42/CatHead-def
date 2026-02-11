/**
 * 
 */
/**
 *  EYE control
 *    This class is an SMAC device for controlling one Eye3 instance.
 * 
 *    (It replaces DEV_FACE, which was designed to control both eyes together)
 */
#pragma once

#include "Eye3.h"
#include "SMAC/DefDevice.h"
#include "Dev_ColorTable.h"
#include <queue>

#define DEV_FACE_VERSION "1.5.0"

class Dev_EyeControl : public DefDevice
{
private:
    Eye3 *myEye;
 
    //bool     changedFlag[2]; // bitwise flags - see .cpp file for defs
    COLOR_t _eyeLidColorInt;  // New eyelid color
    COLOR_t _irisColorInt;    // New iris color
    COLOR_t _pupilColorInt;   // New pupil color

    // = = = SEQUENCER DEFINITIONS= = = = = = = = = = = = = = = = = = = = = = = =
    // (The sequencer is run via the 'DoImmediate' function call)
    //
    // This defines the entries for sequencer action
    // There will be a separate queue for the left and right
    // eyes.
    // TIME DELAY - is always the delay since the last 'do immediate'.
    typedef enum
    {
        TARG_LID,   // change eyelid color
        TARG_IRIS,  // change iris color
        TARG_PUPIL, // change pupil color
        TARG_OPEN,   // set open percent
        TARG_SHAPE_A, // set the major axis
        TARG_SHAPE_B, // set the minor axis
        TARG_PUP_DIR, // set the direction of the eyes
        TARG_PUP_ELEV, // set the elevation of the eyes
    } target_t;
    
    typedef struct
    {
        unsigned long delay; // how long before next? can be '0' (immediate).
        uint long value; // The value for the given target
        target_t target;
    } sequencer_t;

    std::queue<sequencer_t> seqQueue;
    unsigned long lastSeqTime;
    void run_sequencer();

public:
    Dev_EyeControl(const char *inName,  int dc,  int reset_pin,
        int bl_pin, int chipSelectPin, SPIClass *pspi);

    ~Dev_EyeControl();
    void setup();
    //ProcessStatus DoPeriodic() override;   // useed for wink
    ProcessStatus ExecuteCommand(char *command, char *params) override;  // changes....
    ProcessStatus DoImmediate()       override;     // update display if needed.
    ProcessStatus DoPeriodic()        override;     // report current configuration
    ProcessStatus cmd_help           (int argCnt, char **argv); 
    ProcessStatus cmd_setOpenPcnt    (int argCnt, char **argv);
    ProcessStatus cmd_setEyelidColor (int argCnt, char **argv);
    ProcessStatus cmd_setIrisColor   (int argCnt, char **argv);
    ProcessStatus cmd_setPupilColor  (int argcnt, char **argv);
    ProcessStatus cmd_setPupilShape  (int argcnt, char **argv);
    ProcessStatus cmd_setPupilPos    (int argcnt, char **argv);
    ProcessStatus cmd_setPupilElev   (int argc, char **argv);
    ProcessStatus cmd_getColor       (int argcnt, char **argv);
    ProcessStatus cmd_wink           (int argcnt, char **argv);
};