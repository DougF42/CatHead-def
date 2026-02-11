//=============================================================================
//
//       FILE : ThisNode.cpp
//
//    PROJECT : SMAC Framework - Example 1
//
//      NOTES : This is the PIO firmware for the SMAC Node of Example 1.
//
//              About this template:
//              - The SMAC System uses Espressif's ESP-NOW protocol between Node Modules and the Relayer Module.
//              - Device is the base class from which your custom Devices are derived.
//              - This "template" creates a Node with a single Device, a LightSensor.
//              - Node Modules first attempt to connect to the Relayer Module.
//              - Once connected, the LightSensor Device "measures" a value and outputs a "Data String" with its value.
//              - The above operation is performed periodically to maintain continuous data.
//              - All Device data can be visualized with gauges and graphs using the SMAC Interface (a Chrome browser app).
//              - The SMAC System is bidirectional. You can send commands to both Nodes and individual Devices.
//              - Commands can be sent directly from the SMAC Interface using buttons, dials, sliders, etc.
//              - The Node and Device base classes handle standard commands and child classes can handle custom commands.
//
//              Devices in this example:
//                LightSensor -- Demo to show how sensor data can be sent to the SMAC Interface
//
//  DEBUGGING : Set the global <Debugging> to true to see debugging info in Serial Monitor.
//              Be sure to set <Debugging> to false for production builds!
//
//     AUTHOR : Bill Daniels
//              Copyright 2025-2026, D+S Tech Labs, Inc.
//              All Rights Reserved
//
//=============================================================================

//--- Includes --------------------------------------------

#include "ThisNode.h"
// #include "freertos/task.h"
// Place your Device includes here
#include "Cateye_config.h"
#include "Dev_EyeControl.h"
#include "Dev_ColorTable.h"
#include "Dev_Seq2.h"
#include "Dev_Matrix_Lidar.h"



//--- Debugging -------------------------------------------
#define TEST_PIN_ASSINGMENTS false
#define THIS_NODE_ID   5
bool  Debugging = false;  // ((( Set to false for production builds )))



//=========================================================
// TEST PIN ASSIGNMENTS
// This toggles a pin until a char is seen on the keyboard
//=========================================================
void ThisNode::test_pin(int pinNo,const  char *label)
{
  Serial.printf(" Now testing %s (on pin %d)\r\n", label, pinNo);
  int ch;

  // Purge serial 
  while (Serial.available()!=0) ch=Serial.read();
  pinMode(pinNo, OUTPUT);

  // Loop until we get a char from the keyboard
  while (Serial.available()==0)
  {
    digitalWrite(pinNo, HIGH);
    delay(50);
    digitalWrite(pinNo, LOW);
    delay(50);
  }

}


//--- Constructor -----------------------------------------

ThisNode::ThisNode ()
{
  // Start with a bad status
  goodToGo = false;

#if TEST_PIN_ASSINGMENTS
  // DEBUG PINS#define TFT_MOSI    GPIO_NUM_9
  test_pin(TFT_MOSI, "SPI - MOSI");
  test_pin(TFT_MISO, "SPI - MISO");
  test_pin(TFT_CLK, "SPI - Clock");
  test_pin(TFT_DC, "SPI - DC");
  test_pin(TFT1_CS, "Chip select 1");
  test_pin(TFT2_CS, "Chip select 2");
  test_pin(TFT_RST, "Reset");
  test_pin(TFT_BL, "Backlight");
#endif

  // SMAC Systems can have up to 20 Nodes.
  // Set the Name and unique Node index for this Node (0-19).
  // The Node indexes for a SMAC System with multiple Nodes must be unique and cannot be duplicated.

  //--- Create the Node Instance ---
  //                          ┌───────────── The Name of your Node
  //                          │         ┌─── The Unique Node Index (0-19)
  //                          │         │
  thisNode = new Node ("cateye",    THIS_NODE_ID);
  if (thisNode == nullptr) return;



  //=======================================================
  // Create or Start/Begin any infrastructure your Devices
  // may need. Then, if necessary, pass those references
  // to your Devices' constructors.
  //=======================================================
  // ...
  // ...
  pinMode(TFT1_CS, OUTPUT);
  pinMode(TFT2_CS, OUTPUT);


  //=======================================================
  // Add all Devices to your Node
  //=======================================================
  // thisNode->AddDevice (new LightSensor ("Light Sensor", 6));  // Gets assigned Device ID 00

  Serial.println(" CatFace NODE is initialized. adding Face device");

  // - - LEFT EYE
  Dev_EyeControl *left = nullptr;
  left = new Dev_EyeControl(SMAC_LEFT_EYE_NAME, TFT_DC, TFT1_RST,
                            TFT_BL, TFT1_CS, &SPI);
  left->setup();
  thisNode->AddDevice(left);

  // - - RIGHT EYE
  Dev_EyeControl *right = nullptr;
  right = new Dev_EyeControl(SMAC_RIGHT_EYE_NAME, TFT_DC, TFT2_RST,
                             TFT_BL, TFT2_CS, &SPI);
  right->setup();
  thisNode->AddDevice(right);
  
  // - - Color Table
  Dev_ColorTable *colorTable = nullptr;
  colorTable = new Dev_ColorTable("Colors");
  thisNode->AddDevice(colorTable);

  // - - Sequencer
  Dev_Seq2 *seq2 = new Dev_Seq2("SEQ2",THIS_NODE_ID );
  thisNode->AddDevice(seq2);

  // - - LIDAR
  Dev_Matrix_Lidar *lidar = new Dev_Matrix_Lidar("LIDAR", eMatrix_8X8, I2C_SDA_PIN, I2C_SCL_PIN, 0x33);
  thisNode->AddDevice(lidar);

  // Startup is good
  goodToGo = true;
}

//--- GetNode ---------------------------------------------

Node  *ThisNode::GetNode ()
{
  return thisNode;
}

//--- GoodToGo --------------------------------------------

bool  ThisNode::GoodToGo ()
{
  return goodToGo;
}

//--- AuxLoop ---------------------------------------------
// If you have any "loop()" code that is outside the SMAC System, place it here.
// It will be called in the main loop() function.
void ThisNode::AuxLoop()
{
#define DUMP_INTERVAL_MSEC 2000
#if CHECK_MEMORY_LEAKS
  static unsigned long lastMemDump = 0L;
  unsigned long elapsed = millis() - lastMemDump;
  if (elapsed > DUMP_INTERVAL_MSEC)
  {
    showMemory(); // report available memory
    lastMemDump = millis();
  }
#endif

}

#if CHECK_MEMORY_LEAKS
//- - - - SHOW AVAIL MEMORY 
 void ThisNode::showMemory()
 {
   Serial.print("FREE HEAP SIZE:"); Serial.print(esp_get_free_heap_size()); Serial.print(" bytes ");
   Serial.print(" Task High-Water mark: "); Serial.print(uxTaskGetStackHighWaterMark(NULL)); Serial.println(" bytes");
   return;
 }
#endif
