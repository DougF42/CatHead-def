//=========================================================
//
//     FILE : Dev_Matrix_Lidar.h
//
//  PROJECT : Any (SMAC Framework)
//
//    NOTES : This class implements a SMAC Device for the
//            DFRobot VL53L7CX 8x8 Matrix ToF Distance Sensor
//            Product : https://www.dfrobot.com/product-2999.html
//            Wiki    : https://wiki.dfrobot.com/SKU_SEN0628_Matrix%20Laser%20Ranging%20Sensor
//
//   AUTHOR : Bill Daniels
//            Copyright 2026, D+S Tech Labs, Inc.
//            All Rights Reserved
//
//=========================================================

#ifndef DEV_MATRIX_LIDAR_H
#define DEV_MATRIX_LIDAR_H

//--- Includes --------------------------------------------

#include "SMAC/Device.h"
#include <DFRobot_MatrixLidar.h>


//=========================================================
//  class Dev_Matrix_Lidar
//=========================================================

class Dev_Matrix_Lidar : public Device
{
  protected:
    bool                     goodToGo = false;
    eMatrix_t                matrixMode;
    DFRobot_MatrixLidar_I2C  *matrixLidar;
    uint16_t                 distanceBuffer[64];
    int                      dataIndex;
    uint16_t                 value;
    char                     hexString[4];

  public:
    Dev_Matrix_Lidar (const char *inName, eMatrix_t matrixMode=eMatrix_8X8, int i2c_SDAPin=8, int i2c_SCLPin=9, uint8_t i2cAddress=0x33);

    //--- Overrides ---
    ProcessStatus  DoPeriodic     ();  // override
    // ProcessStatus  ExecuteCommand (char *command, char *params);  // override
};

#endif
