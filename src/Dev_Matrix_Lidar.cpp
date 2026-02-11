//=========================================================
//
//     FILE : Dev_Matrix_Lidar.cpp
//
//  PROJECT : Any (SMAC Framework)
//
//   AUTHOR : Bill Daniels
//            Copyright 2026, D+S Tech Labs, Inc.
//            All Rights Reserved
//
//=========================================================

//--- Includes --------------------------------------------

#include <Arduino.h>
#include "Dev_Matrix_Lidar.h"

//--- Constructor ------------------------------------------

Dev_Matrix_Lidar::Dev_Matrix_Lidar (const char *inName, eMatrix_t inMatrixMode, int i2c_SDAPin, int i2c_SCLPin, uint8_t i2cAddress)
                 :Device (inName)
{
  // Only need Periodic Processing
  immediateEnabled = false;
  periodicEnabled  = true;
  SetRate (3600);

  // Set Version for this Device
  strcpy (version, "1.0.0");  // no more than 9 chars

  // Create Lidar object
  Wire.setPins (i2c_SDAPin, i2c_SCLPin);
  matrixLidar = new DFRobot_MatrixLidar_I2C (i2cAddress, &Wire);

  if (matrixLidar->begin() != 0)
    return;

  // Config matrix mode
  matrixMode = inMatrixMode;
  if (matrixLidar->setRangingMode (matrixMode) != 0)
    return;

  // Good startup
  goodToGo = true;
}



//=========================================================
//  Device class overrides
//=========================================================

//--- DoPeriodic ------------------------------------------

ProcessStatus  Dev_Matrix_Lidar::DoPeriodic ()
{
  // Check startup status
  if (!goodToGo)
    strcpy (SMACData.values, "ERROR: Dev_Matrix_Lidar could not start");
  else
  {
    // Get matrix of data
    matrixLidar->getAllData (distanceBuffer);

    // Load SMAC data:
    // Each distance value is in millimeters (20~4000) (0x0014 ~ 0x0FA0)
    // We transfer this data as 3-char hex tuples
    // For example, for the 8x8 Matrix, data would be 64 3-char hex values (192-chars total):
    //   SMACData.values = 2060BA08206A08A06907A0801F60B907005D05F08A05108117D1A91B02ED0EC0660670500E10930B121320A2962A60600A107607207A18205D07307505C05605705605B05905B05D03D03F04104304404304103F02B02A02F02E02E02D02C02C
    strcpy (SMACData.values, "");
    for (dataIndex=0; dataIndex<(matrixMode==eMatrix_4x4 ? 16:64); dataIndex++)
    {
      value = distanceBuffer[dataIndex];
      if (value > 4095) value = 4095;  // Max of 0xFFF, this is ~13'5"

      sprintf (hexString, "%03X", value);
      strcat (SMACData.values, hexString);
    }
  }

  return WIDGET_DATA;
}
