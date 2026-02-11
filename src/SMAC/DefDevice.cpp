/**
 * @file DefDevice.cpp
 * @author Doug Fajardo
 * @brief 
 * @version 0.1
 * @date 2025-06-13
 * 
 * @copyright Copyright (c) 2025
 * 
 * This superclass 
 * scanParam - scans the argument list, separating it into null-terminated
 *             tokens, using '|' as a delimiter.  It returns 'argCount' (the 
 *             number of tokens found) and  'argList', an array of pointers to each token.
 * 
 * Various 'get...' ) functions to convert a string into one a number of different data types,
 *              with syntax checking specific to each data type.
 * 
 *              1st parameter is the index of the parameter (in arglist) to be scanned.
 *                     NOTE: scanParam MUST be called once before any of these 'get...' functions!!!
 *              2nd parameter is pointer to where the result should be stored. This must point
 *                  to existing memory of a suitable size for the requested data type.
 *              3d  parametr is a short 'header' string used to identify what is being
 *                  parsed in case of an error message. (see return value below)
 * 
 *              return value: 'NODATA' or SYSTEM_DATA' as appropriate.
 *                 IF SYSTEM_DATA, a message is placed in the DataPacket.value indicating the
 *                 problem. The message will be in this format:
 *                     ERR|<3dParam>|<text describing the error>
 * 8/16/2024 add getULONG
 */
#include "DefDevice.h"

/**
 * @brief Construct a new Def Device:: Def Device object
 * 
 * @param _node   - poitner to the node controlling this device.
 * @param inName  - Name of the device.
 */
DefDevice::DefDevice(const char *inName) : Device(inName)
{
    return;
}


DefDevice::~DefDevice()
{
    return;
}


/**
 * @brief Scan the parameter list and arguments.
 * 
 * The params string is broken in to tokens separated 
 * by space or ','. These are replaced by a Null, makeing each
 * a proper null-terminated token. A pointer to each 
 * is added to 'arglist' and argCount is updated.
 * 
 *    IF we reach DEFDEVICE_MAX_ARGS, then we stop -
 *  the last argument will be the entire remaining
 *  line, regardless of content. In normal usage, this
 *  should not happen.
 * 
 * @return int number of parameters found. (This is
 *    the same as the argCount)
 * 
 * //extern SMACDataPacket  SMACData;
 */
int DefDevice::scanParam(char *command, char *params)
{
    argCount   =0;
    char *aPtr =nullptr;
    bool first =true;

    arglist[argCount++] = command; // For historical reasons... dont ask
    while (argCount < DEFDEVICE_MAX_ARGS )
    {        
        if (first) 
        {
            aPtr=strtok(params, ",");
            first=false;
        } else {
            aPtr = strtok(nullptr, ",");
        }
        if ( (aPtr==nullptr) || (*aPtr=='\0') ) break;
        arglist[argCount++] = aPtr;
    }
    return(argCount);
}


/**
 * @brief INTERNAL USE ONLY - verify that the argument number is valid.
 * 
 * @param argno        - the index of the argument (in 'arglist').
 * @return ProcessStatus  - Either SYSTEM_DATA (if error) or NODATA
 */
ProcessStatus   DefDevice::argCountCheck(int argno, const char *msg)
{
    if ((argno >=  argCount) | (argno<0))
    {
        sprintf(SMACData.values, "ERROR: %s Missing argument no %d", msg, argno);
        return(SYSTEM_DATA);
    }
    return(NODATA);
}


/**
 * @brief Determine if we have a specific command
 * This does a caseless compare between the CommandPacket.command and a candidate command string.
 * 
 * @param cmd     - the command we are looking for. Only uip to 4 chars are used.
 * @return true   - the command matches.
 * @return false  - not a match.
 *   - TBD: Should this be a macro?
 */
bool  DefDevice::isCommand(const char *target)
{
    return(0==strncasecmp(arglist[0], target, 4));
}


/**
 * @brief Get a 8bit unsigned integer
 * @param arg        index of the argument to scan
 * @param result     where to store the result (if no error)
 * @param msg        Header for error messages
 * @return    Either SUCCCESS_NODATA or SYSTEM_DATA
 */
ProcessStatus DefDevice::getUInt8(int arg, uint8_t *result, const char *msg)
{
   if (SYSTEM_DATA == argCountCheck(arg,msg)) return(SYSTEM_DATA);

    // Must be positive digits
    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr))
        {
            sprintf(SMACData.values, "ERROR: %s argument %d is not an unsigned int", msg, arg);
            return (SYSTEM_DATA);
        }
    }

    long long tmpRes;
    tmpRes = strtoll(arglist[arg], nullptr, 10);
    if (tmpRes > (1L<<16) )
    {
        sprintf(SMACData.values, "ERROR: %s Missing argument no %d");
        return(SYSTEM_DATA);
    }

    *result = (uint8_t)tmpRes;
    return (NODATA); // OKAY
}


/**
 * @brief  get a long long int value
 * 
 * @param arg        index of the argument to scan
 * @param result     where to store the result (if no error)
 * @param msg        Header for error messages
 * @return    Either SUCCCESS_NODATA or SYSTEM_DATA
 * @return ProcessStatus 
 */
ProcessStatus DefDevice::getLLint(int arg, long long *result, const char *msg)
{
    if (SYSTEM_DATA == argCountCheck(arg,msg)) return(SYSTEM_DATA);

    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr))
        {
            sprintf(SMACData.values, "ERROR: %s argument %d is not an unsigned int\n", msg, arg);
            return (SYSTEM_DATA);
        }
    }

    *result = strtoll(arglist[arg], nullptr, 10);
    return (NODATA);
}



ProcessStatus DefDevice::getUint16(int arg, uint16_t *result, const char *msg)
{
    
    if (SYSTEM_DATA == argCountCheck(arg,msg)) return(SYSTEM_DATA);

    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr))
        {
            sprintf(SMACData.values, "ERROR: %s argument %d is not an unsigned int\n", msg, arg);
            return (SYSTEM_DATA);
        }
    }
    *result=atoi(arglist[arg]);
    return (NODATA);

}


ProcessStatus DefDevice::getInt16(int arg, int16_t *result, const char *msg)
{
    
    if (SYSTEM_DATA == argCountCheck(arg,msg)) return(SYSTEM_DATA);

    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr) && (! *ptr=='-'))
        {
            sprintf(SMACData.values, "ERROR: %s argument %d is not a signed int\n", msg, arg);
            return (SYSTEM_DATA);
        }
    }
    *result=atoi(arglist[arg]);
    return (NODATA);

}

/**
 * Get a 'int' (signed).
 *   An int is A Sign(+ or -) plus digits.
 */

ProcessStatus DefDevice::getInt(int arg, int *result, const char *msg)
{
    if (SYSTEM_DATA == argCountCheck(arg, msg))
        return (SYSTEM_DATA);

    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr & (*ptr != '-' && *ptr != '+')))
        {
            sprintf(SMACData.values, "ERROR: %s argument %d is not an unsigned int\n", msg, arg);
            return (SYSTEM_DATA);
        }
    }
    *result = atoi(arglist[arg]);
    return (NODATA);
}




/**
 * @brief Get an unsigned int (32 bits)
 *    Must be all digits!
 * If an error is detected, a diagnostic
 * is queued in DataPacket.value
 * 
 * @param arg        index of the argument to scan
 * @param result     where to store the result (if no error)
 * @param msg        Header for error messages
 * @return    Either SUCCCESS_NODATA or SYSTEM_DATA
 */
ProcessStatus DefDevice::getUint32(int arg, uint32_t *result, const char *msg)
{
    if (SYSTEM_DATA == argCountCheck(arg, msg))
        return (SYSTEM_DATA);
    
    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr))
        {            
            Serial.printf("ERROR: %s Bad integer value for argument %d: '%s'", msg, arg, arglist[arg]);
            return (SYSTEM_DATA);
        }
    }

    *result = strtol(arglist[arg], nullptr, 10);
    return (NODATA);
}

ProcessStatus DefDevice::getULONG(int arg, unsigned long *result, const char *msg)
{
    if (SYSTEM_DATA == argCountCheck(arg, msg))
    {
        Serial.println("getULONG - wrong arg count. wanted "); Serial.println(arg); Serial.print(" Limit:"); Serial.println(argCount);
        sprintf(SMACData.values,"ERROR: Wrong argcount(getULONG) ");
        return (SYSTEM_DATA);
    }
    
    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr))
        {            
            sprintf(SMACData.values, "ERROR: %s Bad unsigned integer value for argument %d: '%s'", msg, arg, arglist[arg]);
            return (SYSTEM_DATA);
        }
    }

    *result = strtol(arglist[arg], nullptr, 10);


    return (NODATA);
}


/**
 * @brief Get a signed integer (32 bit)
 *
 * @param arg        index of the argument to scan
 * @param result     where to store the result (if no error)
 * @param msg        Header for error messages
 * @return    Either SUCCCESS_NODATA or SYSTEM_DATA
 */
ProcessStatus DefDevice::getInt32(int arg, int32_t *result, const char *msg)
{
    if (SYSTEM_DATA == argCountCheck(arg, msg))
        return (SYSTEM_DATA);

    Serial.printf("getInt32: argument is %s\r\n", arglist[arg]);
    for (char *ptr = arglist[arg]; *ptr != '\0'; ptr++)
    {
        if (!isDigit(*ptr) && (*ptr != '+') && (*ptr != '-'))
        {
            sprintf(SMACData.values, "ERROR: %s Argument %d is not a int\n", msg, arg);
            return (SYSTEM_DATA);
        }
    }

    *result = strtol(arglist[arg], nullptr, 10);
    return (NODATA);
}


/**
 * @brief Get a 'double' value
 * 
 * @param arg        index of the argument to scan
 * @param result     where to store the result (if no error)
 * @param msg        Header for error messages
 * @return    Either SUCCCESS_NODATA or SYSTEM_DATA
 */
ProcessStatus DefDevice::getDouble(int arg, double *result, const char *msg)
{
   if (SYSTEM_DATA == argCountCheck(arg,msg)) return(SYSTEM_DATA);

    errno = 0;
    double tmpVal =strtod(arglist[arg], nullptr);
    if (errno!=0)
        {
            sprintf(SMACData.values, "ERROR: %s Invalid double for argument no %d", msg, arg);
            return(SYSTEM_DATA);
        }

    *result=tmpVal;
    return(NODATA);
}


/**
 * @brief Get the Bool value
 *     values recognized - 0, 1, Y(es) N(o), T(rue), F(alse)
 * 
 * @param arg        index of the argument to scan
 * @param result     where to store the result (if no error)
 * @param msg        Header for error messages
 * @return    Either SUCCCESS_NODATA or SYSTEM_DATA
 */
ProcessStatus DefDevice::getBool(int arg, bool *result, const char *msg)
{
    ProcessStatus retval=NODATA;
   if (SYSTEM_DATA == argCountCheck(arg,msg)) return(SYSTEM_DATA);

    char firstChar = toupper(arglist[arg][0]); // Just use 1st char
    if ( (firstChar == '0') || (firstChar=='N') || (firstChar=='F') )
    {
        *result=false;

    }  else if ( (firstChar == '1') || (firstChar=='Y') || (firstChar=='T') )
    {
        *result=true;

    }  else {
        sprintf(SMACData.values, "ERROR: %s Unknown boolean value for argument %d",
                 msg, arg);
        return(SYSTEM_DATA);
    }
    return(NODATA);
}

