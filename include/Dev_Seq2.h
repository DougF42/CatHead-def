/**HEADER
 * 
 */
/**
 * Sequencer 2 - store and replay sequences from FLASH.
 *
 * GENERAL:
 * This stores - and replays - a sequence of commands at a controlled
 * rate.
 * Each Sequence (e.g.: Blink the eyes) is stored in its own file
 * on the built-in flash drive; the total number of sequences, and
 * how long they can be, is (for practical purposes) limited by
 * size of the flash drive.
 *
 * FILE NAMES:
 *  This code does not recognize subdirectories. Each sequence
 * file has the suffix ".seq".  Files with other names are not
 * sequences, and not usable by this device.
 *
 * FORMAT:
 *   The sequence is stored as 1 command per line, where a line can
 * be terminated by any combination of CR and LF.  Lines that are
 * too short (or empty) are ignored.
 *   A line with a '#' in the first char is a comment.
 *   All other lines will conform to this format:\
 *     <delay>|dd|cccc[|params...]
 *            <delay> is how long to wait before issuing this command.
 *            dd      is the device this command is meant for.
 *            cccc    is the command (as defined by the target device)
 *            [|params]
 *                    this is optional, only used if parameters are
 *                    needed for the command. SMAC specifies multiple
 *                    parameters are separated by commas.
 *
 * General Operation:
 * SEQUENCING:
 *   Sequencing is performed by the DoImmediate function, which keeps its
 * own delay timer.
 *    
 *    When a sequence is started, it's file is opened, and the first command
 *  is loaded into an internal 'line' buffer. The delay time is set to 0.
 *    DoImmediate is called.
 *
 *    DoImmediate:
 *      (0) If the delay time has not expired, do nothing.
 *      (1) Sends the current command to the CommandQueue.
 *      (2) Reads the next command from flash. (this becomes the current commnad)
 *      (3) IF the delay is 0, then we go to step 1.
 *      (4)    Otherwise, set the <delay> from the command.
 * 
 * LISTINGS:
 *    The 'DoPeriodic' function is used to produce directory and file listings. It
 *  will produce one line of listing per 'DoPeriodic' period. This was done
 *  so that long listings will not overwelm the ESPNOW system, and also to allow
 *  the device to continue to operate normally.
 *
 * PARTITIONS:
 *   The default partition on the Flash drive does NOT include a partition for
 * LittleFS (the file system we are using on the flash drive) files. Therefore it
 * will be necessary for the programmer to specify a custom partition. Here are
 * the steps:
 *  (1) In the root directory, create a *.csv partition file. A partition
 * must be included with a type 'data' and subtype 'littlefs'. The following
 * is the one I used for developing this device (I used
 * the name 'partWithSpiffs.csv')
 
 # Name,    Type,   SubType,  Offset,    Size,      Flags
 nvs,       data,   nvs,       36K,       20K,
 factory,   app,    factory,   64K,     2000K,
 littleFS,  data,   littlefs,     ,     1000k,

 * In addition, you must add the following to your platformio.ini file:
 board_build.filesystem = littlefs
 board_build.partitions = partWithSpiffs.csv

 * CREATING SEQUENCE FILES:
 * Create a subdirectory in your project (at the same level as the 'src' and
 * 'Include' directories named 'data'.
 *   (You should put any pre-defined sequence files in this directory to be
 * uploaded to the Flash drive).
 *
 * To UPLOAD the files from 'data' to your flash drive:
 *  (1) in platformio, go to the 'platformio' page (Icon in the left column).
 *  (2) in the left window, look for the board or env: section name for your
 *      device, and expand it.
 *  (3) Under 'Platform' (exand it if necesssary), select 'Upload File System Image'.
 *      This will build the flash image AND write your files into the ESP32 device.
 *
 * You normally only need to do these steps once on a device, (NOT every
 * time yyou upload a new version of the firmware!) UNLESS you change the
 * actual content of the files.
 *
 * Note that there *are* commands for this device that allow you to load 
 * sequences 'on the fly' using SMAC commands. Such sequences are permament
 * EXCEPT that they would be lost if you perform the 'Upload File System Image'
 * function (Step 4 above!).
 *
 */
#pragma once

#include <FS.h>
#include <LittleFS.h>
#include "SMAC/Node.h"
#include "SMAC/Device.h"

/**
 * // Version history
 * 2.1.2 - release.
 * 2.1.3 - add 'count' to srun command.
 *         and change file name for data/Cylon to all lower case.
 */
#define DEV_SEQ2_VERSION  "v2.1.3"
#define MAX_LINE_LENGTH  (MAX_VALUES_LENGTH+14) // C|dd|nn|cccc|.....

class Dev_Seq2 : public Device 
{
    private:
        char myNodeId[3];
        char fname[80];   // namme of the active file (if open)
        int seqCount;      // how many times to repeat the sequence.
        File thisFile;    // the active file fd. nullptr if not open.
        char lineBuf[80]; // A Line buffer for reading from a file
  
        char commandBuf[MAX_LINE_LENGTH+1]; // where to build the 'next' command
        int64_t lastTime;  // For timing sequences - when was the last seqeuence done? (uSeconds)
        int64_t requestedDelay;
        bool readNextLine(); // Read the next line from the file. If success, there is a
                             // null-terminated raw line in the 'fileBuf.
                             
        // These control listings (DoPeriodic)
        bool requestedListFlag; // True if we requested a list of sequences available
        bool haveAllParamFlag;  // True if we want *all* files (and subdirectories) listed
        bool requestedShowFlag;  // True if we requested a sequence list.
        ProcessStatus showNextDirEntry(); 
        ProcessStatus showNextLine();
        bool parseSeqLine();
        ProcessStatus isProcessRunning(const char *fname=nullptr);

        ProcessStatus cmd_help();
        ProcessStatus cmd_srun(char *params);
        ProcessStatus cmd_stop();
        ProcessStatus cmd_list(char *params);
        ProcessStatus cmd_show(char *params);
        ProcessStatus cmd_sdel(char *params);
        ProcessStatus cmd_news(char *params);
        ProcessStatus cmd_addc(char *params);

    public:
        Dev_Seq2(const char *name, int nodeID);
        ProcessStatus  DoImmediate    () override;       // Override this method for processing your device continuously
        ProcessStatus  DoPeriodic     () override;       // Override this method for processing your device periodically
        ProcessStatus  ExecuteCommand (char *command, char *params=NULL) override;
};
