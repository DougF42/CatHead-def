/**HEADER
 * 
 */
/**
 * 
 */
#include "Dev_Seq2.h"
#include <FS.h>
#include <SPIFFS.h>
#include "esp_spiffs.h"
#include <sys/unistd.h>
#include <sys/stat.h>
#include "esp_err.h"
#include "esp_log.h"
#include <stdio.h>

const char *TAG = "Dev_Seq2";
extern RingBuffer      *CommandBuffer;

#define CONFIG_EXAMPLE_SPIFFS_CHECK_ON_START true

/** = = = = = = = = = = = = = = = = = = 
 * To run commands into EXECUTE_COMMAND, 
 * they can not be constance (e.g. literals).
 * 
 */
static char *ENPP = strdup("ENPP");
static char *DIPP = strdup("DIPP");
static char *ENIP = strdup("ENIP");
static char *DIIP = strdup("DIIP");


/** = = = = = = = = = = = = = = = = = = 
 * Initialize
 */
Dev_Seq2::Dev_Seq2(const char *name, int nodeId) : Device(name)
{
    sprintf(myNodeId, "%02d", nodeId);
    strncpy(version, DEV_SEQ2_VERSION, MAX_VERSION_LENGTH);
    immediateEnabled      = false;
    periodicEnabled       = false;
    processPeriod         = 10; 
    lastTime              = esp_timer_get_time();
    requestedDelay        = 0;
    requestedListFlag     = false;
    haveAllParamFlag      = false;
    bool requestedShowFlag = false;

    // Initialize SPIFFS
    if (!LittleFS.begin(false,"/littleFS",5,"littleFS") )
    {
        sprintf(SMACData.values, "ERROR: Failed to mount SPIFFS file system!");
        Serial.printf("Seq2 device: %s\r\n",SMACData.values);
        node->SendData(deviceID, false, false);
    }
    return;
}


/** = = = = = = = = = = = = = = = = = = 
 * @brief: A utility to read the next line of text from the
 * (already open) file into the 'lineBuf' buffer.
 * 
 * 
 *  This routine replaces the first CR ('\r') or LF ('\n') character with a NULL,
 *  terminating the line and ignoring multiple <CR>/<LF>.
 * 
 * The format of the line from the file is:
 *     <delay>|dd|cccc[ |...params ] <terminator>
 *            <delay>       is time to delay in msecs.
 *            <dd>          is the device for this command
 *            <cccc>        is the command
 *            [|...params]  are optional parameters for the command, if any.
 *            <terminator>  is any combination of <cr> and <lf>
 *
 * @return true normally,  false if read failed (end of file or error)
 * 
 * TODO: IGNORE LINES THAT ARE EMPTY OR TOO SHORT
 */
bool Dev_Seq2::readNextLine()
{

   if (! thisFile.available()) 
    {   // End of file
        thisFile.close();
        return(false);
    }

    // Read...
    String aLine;
    if (thisFile.available()) 
        {
            aLine = thisFile.readStringUntil('\n');

        } else {
            return(false);
        }
        
    strncpy(lineBuf, aLine.c_str(), sizeof(lineBuf));    

    // Place a null terminator at the first CR or LF
    char *ch;
    if (NULL != (ch = strstr(lineBuf, "\r\n" )))
    {
        *ch='\0';
    }

    return(true);
}



/** = = = = = = = = = = = = = = = = = = 
 * @Brief take the raw line from the lineBuf,
 * and parse and reformat it.
 * 
 * returns true normally, false if not 
 * a command line (a comment or too short)
 * 
 * This sets the requested delay, and
 *    writes the command into our commandBuf.
 */
bool  Dev_Seq2::parseSeqLine()
{
    bool res=false;
    if ((lineBuf[0] == '#') || (strlen(lineBuf) < MIN_COMMAND_LENGTH))
        return(false);
    char *dly = strtok(lineBuf, "|");
    char *rest = strtok(nullptr, "\r\n");
    requestedDelay = strtoll(dly,nullptr, 10);
    snprintf(commandBuf, MAX_LINE_LENGTH, "C|%s|%s", myNodeId, rest);
   // Serial.print("IN parseSeqLine - delay is "); Serial.println(requestedDelay);
    return(true);
}

/** = = = = = = = = = = = = = = = = = = 
 * @Brief: This is only called when a sequence is being 
 * executed. It fires off the next command when an appropriate
 * time interval has occured.
 * 
 * When called,
 *  - IF enough elapsed time has passed -
 * (1) push ther current command to the CommandBuffer ringbuffer.
 * (2) Load the next command from the file.
 * (3) Get the delay from this 'next' command,
 *    and set our period to match.
 */
ProcessStatus Dev_Seq2::DoImmediate()
{

    // CHECK ELAPSED TIME
    ProcessStatus retVal = NOT_HANDLED;

    int64_t elapsed = (millis() - lastTime);
    if (elapsed < requestedDelay)
    {
        return (NODATA);
    }

    lastTime = millis();

    // Issue the command
    CommandBuffer->PushString(commandBuf);

    // read the next command and decode it
    while (retVal == NOT_HANDLED)
    { // get next command line (if any)
        if (!readNextLine())
        { // End of file
            seqCount--;
            if (seqCount <= 0)
            { // all donewith last sequence
                Serial.printf("***End of sequence***\r\n");
                node->SendData(deviceID, true);
                thisFile.close();
                requestedDelay = (now - lastTime) + 10;
                retVal = Device::ExecuteCommand(DIIP);
            }
            else
            {
                // Play it again, Sam!
                thisFile.close();
                thisFile = LittleFS.open(fname, "r");
                retVal = NOT_HANDLED;
            }
        }
        else if (parseSeqLine())
        {
            retVal = NODATA;
        }
    }

    ///Serial.println("EXIT DoImmediate");
    return (retVal);
}


/** = = = = = = = = = = = = = = = = = = 
 * @brief: Send listings.
 *   This is norrmally disabled. It is enabled 
 * by the 'show' or 'list' command to 
 * display either a directory listing OR
 * the content of a file.
 * 
 * This is done here to prevent a 
 * potentially long listing from overwellming
 * the ESPNOW network AND to allow other commands
 * to be processed while the listing is being
 * recived.
 * 
 * It transmits one line of listing per pass.
 * 
 * (Note: These listings are considered Widget output!)
 * 
 * IF doing a 'list', (requestedListFlag), then the
 * 'thisFile' object must be opened before DoPeriodic 
 * is invoked.
 * 
 * IF doing a 'show <file>', then 'thisFile' must be
 * opened for reading. 
 */
ProcessStatus Dev_Seq2::DoPeriodic()
{

    ProcessStatus retVal = WIDGET_DATA;

    if (requestedListFlag)
    {
        retVal = showNextDirEntry();

    } else if (requestedShowFlag)
    {   // show content of the file
        retVal = showNextLine();

    } else {
        // Nothing to do - turn it off!
        Serial.println("DoPeriodic - OOPS!");
        retVal = Device::ExecuteCommand(DIPP);
    }

    return(retVal);

}


/**
 * Called by DoPeriodic to output the next file or directory
 *    Dev_Seq2::thisFile - points to the 'root' of the directory
 *                         to be listed.
 *    
 * At end-of-listing, we close 'thisFile' and disble DoPeriodic.
 */
ProcessStatus Dev_Seq2::showNextDirEntry()
{
    ProcessStatus retVal = WIDGET_DATA;
    File aFile = thisFile.openNextFile();

    if (!aFile)
    { // all done.
        thisFile.close();
        requestedListFlag = false;
        haveAllParamFlag = false;
        periodicEnabled = false;
        requestedShowFlag = false;
        snprintf(SMACData.values, sizeof(SMACData.values), "**END**");
        node->SendData (deviceID, true); 
        retVal = Device::ExecuteCommand(DIPP);        
    }
    else
    { // is a directory ?
        if (aFile.isDirectory())
        { // sub directory
            if (!haveAllParamFlag)
            { // dont list the directory
                retVal = NODATA; // Dont show a directory
            }
            else
            {
                snprintf(SMACData.values, sizeof(SMACData.values), "Dir:  %s", aFile.name());
                retVal = WIDGET_DATA;
            }
        }
        else
        { // a file
            char *suffix;
            suffix = strrchr(aFile.name(), '.');
            bool haveSuffix = (suffix != nullptr) && (0 == strcasecmp(suffix, ".seq"));

            if (haveAllParamFlag)
            { // PRINT AS IS with 'file' label
                snprintf(SMACData.values, sizeof(SMACData.values), "File: %s", aFile.name());
                retVal = WIDGET_DATA;
            }
            else if (haveSuffix)
            { // Strip and print
                *suffix = '\0';
                snprintf(SMACData.values, sizeof(SMACData.values), "%s", aFile.name());
                retVal = WIDGET_DATA;
            }
            else
            { // Skip this one
                retVal = NODATA;
            }
        }
    }
    return (retVal);
}

/**
 * @brief Called by DoPeriodic to list the next line in a file
 *    Dev_Seq2::thisFile is open to the 
 * @return ProcessStatus
 */
ProcessStatus  Dev_Seq2::showNextLine()
{
    ProcessStatus retVal;
    if (! readNextLine())
        {  // At end of file
            thisFile.close();
            requestedShowFlag = false;
            requestedListFlag = false;
            //def: periodicEnabled = false;
            sprintf(SMACData.values, "*** END ***");
            node->SendData (deviceID, true);
            retVal = Device::ExecuteCommand(DIPP);
        }
        else
        {  // here comes another line
            snprintf(SMACData.values, sizeof(SMACData.values), lineBuf);
            retVal = WIDGET_DATA;
        }
    return(retVal);
}

/**
 * @brief: Determine if a sequence is already running an if a file exists
 * @param fname - Pointer to the file name to check. If nullptr, then 
 *     this test is skipped.
 * 
 * @return WIDGET_DATA (with an error message is on SMACData) 
 *   or NODATA (nothing is currently running, and the file (if any) exists)
 */
ProcessStatus Dev_Seq2::isProcessRunning(const char *fname)
{
    ProcessStatus retVal = NODATA;

    if ((periodicEnabled) || (immediateEnabled) )
    {
        sprintf(SMACData.values, "ERROR: A sequence is running!");
        retVal = WIDGET_DATA;
    }
    else if (thisFile)
    {
        sprintf(SMACData.values, "ERROR: a sequence file is already open!");
        retVal = WIDGET_DATA;
    }
    else if ( (fname != nullptr) && (! LittleFS.exists(fname)) )
    {
        sprintf(SMACData.values, "ERROR: File '%s' does not exist", fname);
        Serial.println(SMACData.values);
        retVal = WIDGET_DATA;
    }
    return(retVal);
}


/** = = = = = = = = = = = = = = = = = = 
 * @brief: Decode and execute our own commands -
 *    help        print a brief list of commands
 *    srun <name>
 *    stop        Stop all operations - close current file.
 *    list        list all known sequences.
 *    show <name> show the commands in the named sequence file
 *    sdel <name> delete a sequence file
 *    news <name> start defining a new sequence
 *    addc <delay>|<device>|<command>|params...
 */
#define isCommand(_targ_) (0==strcasecmp(_targ_, command))
ProcessStatus Dev_Seq2::ExecuteCommand(char *command, char *params)
{
    ProcessStatus retVal = NODATA;
    retVal = Device::ExecuteCommand(command, params);
    if (retVal != NOT_HANDLED)
    {
        return (retVal);
    }
    Serial.printf("EXEC: command is '%s'\r\n", command);

    if (isCommand("help"))
        retVal = cmd_help();
    else if (isCommand("srun"))
        retVal = cmd_srun(params);
    else if (isCommand("stop"))
        retVal = cmd_stop();
    else if (isCommand("list"))
        retVal = cmd_list(params);
    else if (isCommand("show"))
        retVal = cmd_show(params);
    else if (isCommand("sdel"))
        retVal = cmd_sdel(params);
    else if (isCommand("news"))
        retVal = cmd_news(params);
    else if (isCommand("addc"))
        retVal = cmd_addc(params);
    else {
        sprintf(SMACData.values, "ERROR: Unkown command");
        retVal = WIDGET_DATA;
    }
    return(retVal);

}

/** = = = = = = = = = = = = = = = = = = 
 * @brief Output a list of our internal commands,
 *    (just to remind the operator...)
 * FORMAT:   help
 */
ProcessStatus Dev_Seq2::cmd_help()
{
    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "help           print this help message");
    node->SendData(deviceID, false, false);

    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "srun <name>    run the named sequence");
    node->SendData(deviceID, false, false);

    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "stop           Stop a running sequence, or close the current file");
    node->SendData(deviceID, false, false);

    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "list           List all known sequences");
    node->SendData(deviceID, false, false);

    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "show <name>    Show the commands in the named sequence");
    node->SendData(deviceID, false, false);

    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "news <name>    start defining a named sequence");
    node->SendData(deviceID, false, false);

    snprintf(SMACData.values, MAX_VALUES_LENGTH,
             "addc <delay>|<device>|<command>|params    Add a command to the sequence");
    node->SendData(deviceID, false, false);

    node->SendData(deviceID, false, false);
    return (NODATA);
}

/** = = = = = = = = = = = = = = = = = =
 * @brief: Start running a sequence.
 *    Sequences are files on the SPIFF file system.
 * with a .seq suffix.
 *
 * FORMAT: SRUN|<name>
 *              <name> is the name of the sequqence file,
 *                    without the .seq suffix.
 */
ProcessStatus Dev_Seq2::cmd_srun(char *params)
{
    ProcessStatus retVal = NODATA;
    if ((params == nullptr) || (*params == '\0'))
    {
        snprintf(SMACData.values, sizeof(SMACData.values), "ERROR: Missing sequence name!");
        retVal = SYSTEM_DATA;
    }
    else
    {
        seqCount = 1; // default
        params = strtok(params, ",");
        char *countString = strtok(nullptr, ",");

        if (countString != nullptr)
        { // extract the count
            seqCount = strtol(countString, nullptr, 10);
            if (seqCount < 1)
            {
                sprintf(SMACData.values, "ERROR: Invalid count");
                retVal=SYSTEM_DATA;
            }
        }

        if (retVal == NODATA)
        {
            snprintf(fname, sizeof(fname), "/%s.seq", params);
            retVal = isProcessRunning(fname);
            if (retVal == NODATA)
            {
                thisFile = LittleFS.open(fname, "r");
                if (!thisFile.available())
                {
                    snprintf(SMACData.values, sizeof(SMACData.values), "ERROR:Failed to open file %s for reading", fname);
                    retVal = WIDGET_DATA;
                }
                else
                {
                    retVal = NOT_HANDLED;
                    while (retVal == NOT_HANDLED)
                    {
                        if (!readNextLine())
                        { // End of file!
                            snprintf(SMACData.values, sizeof(SMACData.values), "Error: in SRUN - failed to read first line of sequence!");
                            Serial.printf("%s\r\n", SMACData.values);
                            retVal = WIDGET_DATA;
                        }
                        else
                        { // Parse the line
                            Serial.println("Running parseSeqLine");
                            if (parseSeqLine())
                            { // success - we have the first command
                                retVal = NODATA;
                                lastTime = millis();
                            }
                        }
                    }

                    if (retVal == NODATA)
                    {
                        retVal = Device::ExecuteCommand(ENIP);
                    }
                }
            }
        }
    }

    return (retVal);
}

/** = = = = = = = = = = = = = = = = = =
 * @brief: STOP either loading a sequence OR running one.
 *
 */
ProcessStatus Dev_Seq2::cmd_stop()
{
    ProcessStatus  retVal;
    if (thisFile)
    {
        thisFile.close();        
    }

    requestedShowFlag = false;
    haveAllParamFlag = false;
    Device::ExecuteCommand(DIPP);
    node->SendData (deviceID, false);  // Send Data to Interface
    retVal=Device::ExecuteCommand(DIIP);
    return (retVal);
}


/** = = = = = = = = = = = = = = = = = =
 * @brief: LIST all sequence files on the SPIFF file system.
 * FORMAT: LIST  
 *         LIST|ALL
 *  This command causes DoPeriodic to print a list of
 * the files in the 'LittleFS' file system. 
 * 
 * IF the optional 'ALL' is ommitted, then we
 * ONLY list files ending in .seq,  and swe strip the suffix 
 * from the listing. The format is JUST the simple name
 * of the sequence.
 * 
 * IF the optional 'ALL' argument is present, then we 
 * show ALL files (regardless of suffix). This listing is 
 * in two columns - the first indicates if it is a file 
 * or a directory, the second is the full filename (including
 * the suffix)
 * 
 * DoPeriodic is used to send one line at a time to keep
 * a lengthy listing from overloading the ESPNOW system, 
 * and to keep from blocking other commands.
 */
ProcessStatus Dev_Seq2::cmd_list(char *params)
{
    ProcessStatus retVal = NODATA;
    if (NODATA == (retVal = isProcessRunning()))
    {
        if (params != nullptr)
            haveAllParamFlag = (0 == strcasecmp(params, "all"));

        if (periodicEnabled || immediateEnabled)
        {
            sprintf(SMACData.values, "ERROR: A sequence is running!");
            retVal = WIDGET_DATA;
        }
        else
        {
            thisFile = LittleFS.open("/");
            if (!thisFile)
            {
                sprintf(SMACData.values, "ERROR: Failed to open the root LittleFS directory");
                Serial.println(SMACData.values);
                retVal = WIDGET_DATA;
            }
            else if (!thisFile.isDirectory())
            {
                thisFile.close();
                sprintf(SMACData.values, "ERROR: '/' is not a directory!");
                Serial.println(SMACData.values);
                retVal = WIDGET_DATA;
            }
        }

        if (retVal == NODATA)
        {
            periodicEnabled = true;
            requestedListFlag = true;
            retVal=   Device::ExecuteCommand(ENPP);
        }
    }
    return (retVal);
}

/** = = = = = = = = = = = = = = = = = =
 * @brief: SHOW Display the sequences in a file
 *  FORMAT: SHOW|<name>
 *              <name> is the name of the sequqence file,
 *                     WITHOUT the .seq suffix.
 * We open the indicated file, and enable DoPeriodic to start
 * listing it one line at a time.
 * 
 * The last line will be:  "**END**".
 * 
 */
ProcessStatus Dev_Seq2::cmd_show(char *params)
{
    ProcessStatus retVal = NODATA;
    if ((params == nullptr) || (*params == '\0'))
    {
        snprintf(SMACData.values, sizeof(SMACData.values), "ERROR: File name is required for this command");
        retVal = WIDGET_DATA;
    }
    else
    {
        snprintf(fname, sizeof(fname), "/%s.seq", params);
        if (NODATA == (retVal = isProcessRunning(fname)))
        {
            thisFile = LittleFS.open(fname, "r");
            if (!thisFile.available())
            {
                sprintf(SMACData.values, "ERROR: Failed to access file");
                retVal = WIDGET_DATA;
            }
            else
            {
                requestedShowFlag = true;
                retVal = Device::ExecuteCommand(ENPP);

            }
        }
    }

    return (retVal);
}

/** = = = = = = = = = = = = = = = = = =
 * @brief: Delete a sequence from Flash.
 *   Format:SDEL|<name>
 *               <name> is the name of the sequqence file, without
 *                    the .seq suffix.
 * This command can not be used while loading a new sequence
 * OR if a sequence is running!
 */
ProcessStatus Dev_Seq2::cmd_sdel(char *params)
{

    ProcessStatus retVal = NODATA;

    if (params == nullptr)
    {
        sprintf(SMACData.values, "ERROR: Missing sequence file name");
        retVal = WIDGET_DATA;
    }
    else
    {
        snprintf(fname, sizeof(fname), "/%s.seq", params);
        if (NODATA == (retVal=isProcessRunning(fname)) )
        {
            if (!LittleFS.remove(fname))
            {
                snprintf(SMACData.values, sizeof(SMACData.values), "ERROR: remove of file %d failed!", fname);
                retVal = WIDGET_DATA;
            }
        }
    }
    Serial.printf("Return value is: %d\r\n", retVal);
    return (retVal);
}

/** = = = = = = = = = = = = = = = = = =
 * @brief NEWS - create a NEW sequence.
 * FORMAT: NEWS|<name>
 *              <name> is the name of the sequence file to create.
 *                     without the .seq suffix.
 * The <name>.seq file must not prewviously exist.
 * This command can not be used when already loading a new sequence
 * OR if a sequence is running!
 */
ProcessStatus Dev_Seq2::cmd_news(char *params)
{
    ProcessStatus retVal = NOT_HANDLED;

    if ((params == nullptr) || (*params == '\0'))
    {
        sprintf(SMACData.values, "ERROR: Missing file name parameter");
        retVal = WIDGET_DATA;
    }
    else
    {
        snprintf(fname, sizeof(fname), "/%s.seq", params);

        if (NODATA == (retVal = isProcessRunning()))
        {
            if (LittleFS.exists(fname))
            {
                snprintf(SMACData.values, sizeof(SMACData.values), "ERROR: Seqeuence %s already exists", fname);
                retVal = WIDGET_DATA;
            }
            else
            {
                thisFile = LittleFS.open(fname, "w");
                if (!thisFile)
                {
                    snprintf(SMACData.values, sizeof(SMACData.values), "ERROR: Could not open file %s for writing.", fname);
                    retVal = WIDGET_DATA;
                }
                else
                {
                    retVal = NODATA;
                }
            }
        }
    }
    return (retVal);
}

    /** = = = = = = = = = = = = = = = = = =
     * @brief ADDC - add a sequence to the current sequence file.
     * FORMAT:   ADDC|<delay>,<dd>,<cccc>[,params...]
     *                <delay>       is time to delay in msecs.
     *                <dd>          is the device for this command
     *                <cccc>        is the command
     *               [|...params]  are optional parameters for the command, if any.
     *
     * We reformat the 'params' string, replacing 1st three commas with vertical
     * bar to make it conform with the normal SMAC format.
     *
     * The sequence file must have been created and opened by the NEWS command.
     *   This can not
     */
    ProcessStatus Dev_Seq2::cmd_addc(char *params)
    {
        ProcessStatus retVal = NOT_HANDLED;
        if ( (params == nullptr) || (*params == '\0') )
        {
            sprintf(SMACData.values, "ERROR: Missing sequence command!");
            retVal = WIDGET_DATA;
        }
        else if (periodicEnabled|| immediateEnabled)
        {
            sprintf(SMACData.values, "ERROR: A sequence is running!");
            retVal = WIDGET_DATA;
        }
        else if (! thisFile)
        {
            sprintf(SMACData.values, "ERROR: Sequence file not open. Use 'news' first!");
            retVal = WIDGET_DATA;
        }
        else
        {
            if (nullptr == strchr(params, ','))
            {
                sprintf(SMACData.values, "ERROR: Bad format!");
                retVal = WIDGET_DATA;
            }
            else
            {
                // Reformat-
                char *dly = strtok(params, ",");
                char *cmd = strtok(nullptr, ",");
                char *remain = strtok(nullptr, "\r\n");

                thisFile.printf("%s|%s|%s\n", dly, cmd, remain);
                retVal = NODATA;
            }
        }
        return (retVal);
    }
