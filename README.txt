VERSION 2.1.2

CATSEYE - Use the ESP32 to drive a pair of small color LED panels to simulate a 
          cat's eye. A 30-pin ESP32 (no suffix) was used - 4mb flash, 512K RAM.
		These are controlled thru commands via SMAC over WiFi.
   
   2/8/2026 - fatcat... 
   				(1) Update SMAC code - move ThisNode.* to './src'
				(2) Change the display to use Adafruit #3533 
                       (0.96" 160x80 Color TFT with microSD) based on ST7735. This uses rev B.
					        'learn' page: https://learn.adafruit.com/adafruit-mini-tft-0-dot-96-inch-180x60-breakout
				(3) Add LIDAR interface
				(3) Change to using Adafriut Graphics library?
LIBRARIES:
	We have the following submodules:
	
	* [submodule "lib/DFRobot_MatrixLidar"]
          path = lib/DFRobot_MatrixLidar
          url = git@github.com:DFRobot/DFRobot_MatrixLidar.git
	  
	* [submodule "lib/DFRobot_GDL"]
	  path = lib/DFRobot_GDL
	  url = https://github.com/DFRobot/DFRobot_GDL.git

The following will clone the repository AND retrieve the submodules:
    git clone --submodules --recurse-submodules <repository-url>    
= = = = = = = = = = = = = = =
Pin Wiring:
	Library: DFRobot GDL.
		 WIKI: https://github.com/DFRobot/DFRobot_GDL/raw/master/image/Rect.jpg
		 CODE: https://github.com/dfrobot/DFRobot_GDL
		 NOTE: For Head#1, we use a custom definition of the eyeball displays.

		WIRING:   pin usage is defined by macros begining TFT_* in Cataeye_config.h
		EXCEPT for the Chip Select lines (Yellow), all wires for the two LCD displays
		(left and right) are paralleled.

		  Name    Color    GPIO  Definition or Function
		(on LCD)
		  ----    -------   ---  ---------------------------
		  Vcc     Purple    X    3.3V from ESP32 breakout
		  GND     White     X    GND on ESP32 breakout board
		  DIN     GRN       23   (TFT_MOSI)
		  CLK     ORAN      18   (TFT_CLK)
		  CS1     YELLOW     4   TFT1_CS   (Chip select for left eye)
		  CS2     YELLOW    16   TFT2_CS   (chip select for right eye)
		  D/C     Blue      22   TFT_DC    (Command/Data pin)
		  Reset1   Brown     14   TFT1_RST (Reset)
		  Reset2  Brown     26    TFT2_RST (Reset)
		  Grey    BackLt    17   TFT_BL    (Backlight control)

		  NOTE: GPIO 9 (TFT_MISO) is not used with this LCD type.

= = = = = = = = = = = = = = =
Graphics:
	Download library from https://github.com/cdjq/DFRobot_GDL
	#include "DFRobot_GDL.h"

	  SOURCE:  Please download FireBeetle Covers-OLED12864 Display 
	    library first. （https://github.com/DFRobot/DFRobot_OLED12864)

	    Note: 'Catseye' is a front end to talk to the waveshare LCD. 
		The device reverses the BGR565 to a GBR565 encoding (hence the 
		toGBR routine).
		The X display screen is from 0 to 160.
		The Y display screen is from 25 to `103.
	
	DFR0507 "Firebeatle" ESP32,
		- with battery charger
		- OLED 12864 display (128x64) w SSD1360 driver.
		       (I2C interface at ???) (Fully compatable with Gravity OLED-2864)
		- GT30L24A3W Chineese/foriegn font library chip [wont use] (SPI)
	        -  with BMA220 3-axis accelerometer  [I2C at ???
		
	
DEEP SLEEP - discussed in DFRobot's article: (Not currently in use)
       https://wiki.dfrobot.com/FireBeetle_Board_ESP32_E_SKU_DFR0654

= = = = = = = = = = = = = = =
SMAC interface: 
    * The NODE number 5 (SMAC_NODE_ID).
	* The NODE name is 'CATEYES'.
	* ALL device-specific  commands, AND the color 
	      names, are NOT case sensitive.

	* ERRORS are reported as follows:
		05|dd|EROR: <text of error>|<timestamp>

	* DEVICES:
	*     left(device 0) controls the left eye
	*     right(device 1) controls the right eye
	*     colors(device 2) is used to request a list of colors.


	colors device (device 2)
		This is used to maintain the list of known colors. Currently,
		The DoPeriodic() function, if enabled (default
		is disabled ) OR if the DOPP command is sent, it transmits a
		list of all known colors as follows:

				EXAMPLE:
				◀── C|05|02|COLR
				──▶ D|05|02|BLACK,0000|2147738
				──▶ D|05|02|NavyBlue,000F|2147739
				──▶ D|05|02|darkGreen,03E0|2147748
				──▶ D|05|02|Teal,03EF|2147749
				──▶ D|05|02|DeepRed,7800|2147750
				──▶ D|05|02|purple,780F|2147759
				──▶ D|05|02|OliveGreen,7BE0|2147760
				──▶ D|05|02|lightWhite,C618|2147769
				──▶ D|05|02|DarkGray,7BEF|2147770
				──▶ D|05|02|blue,001F|2147772
				──▶ D|05|02|green,07E0|2147780
				──▶ D|05|02|cyanBlue,07FF|2147781
				──▶ D|05|02|red,F800|2147782
				──▶ D|05|02|magenta,F81F|2147791
				──▶ D|05|02|yellow,FFE0|2147792
				──▶ D|05|02|Orange,FD20|2147793
				──▶ D|05|02|white,FFFF|2147802
				──▶ D|05|02|Pink,FE19|2147803
				──▶ D|05|02|SkyBlue,867D|2147813
				──▶ D|05|02|END,0|2147815
		The last entry will always have the color name  "END".

	Device 0 (Left Eye) and Device 1 (Right Eye):
		Periodically: (disabled by default).
			* Output is a record that gives the current settings for that eye.
			* Colors in commands represent 8-bit RGB. They can be
			  encoded in any of the following formats:
			  0xFFFF    Hex value  (1st 2 characters are 0x)
			  0888888   Octal value (1st char is 0, 2nd is a digit)
			  d12345678 Decimal value (1st digit is not 0).
			  red      The name of the color. Not case sensitive.
			
			  
			* Each periodic report has the following format:
				D05|dd|<open Pcnt>, <Eyelid color>, <iris color>, <pupil color>, <left/right position>, <up/Down position>
		Commands:

		EOPN   <value>    set the open percentage (0...100)

		SLID   <value>    Set the color of the Eyelid.
				
		IRIS   <color>    Set the Color of the Iris(s).
				
		SPUP   <color>    Set the color of the Pupil(s).				

		SHAP   <a_pcnt> <b_pcnt>
				 Set the shape of the pupil, a and b are the major/minor axis respecitivly.
				 The a_pcnt and b_pcnt are 0..100, a percentage of the max eyelid width
				and height.
						
		SPOS   <pcnt>   Set the direction of the pupil (left to right). <pcnt> is 
				-100 (full left) to 100 (full right), [based on max eyelid width].
				0 is straight ahead.
		ELEV   <pcnt>   Set the elevation of the pupil (up to down). <pcnt> is
				-100 (full down) to 100 (full up). [based on max eyelid height].
				0 is level.
		
		WINK   <time>   A Wink closes the eyelid, then opens it back to the
		                SAME position it was before the wink. <time> is how
				long a delay (in millisecs) between each step.
				(The	wink is done in 10 steps from current open pcnt to 0,
				   then back to the original open position.)


Device 3: (seq2)
   This device allows ANY sequence of commands (for this node) to be stored in FLASH, and be played back
        at a given rate.

   The sequence of commands is stored as lines of ascii text, in a SPIFFS file - the sequence name is
       the name of the file (ext: .seq).
	   Lines can be terminated with either '\r'(carrige return) or '\n' (Line feed).
	   Lines begining with '#', and lines that are shorter than ??? are ignored.
       
   It operats by using the 'DoPeriodic' function to read each line and 'push' it to command buffer for
       execution after the required delay.

   
FORMAT: for Each command (as stored in the sequence file) 
	<delay>|dd|cccc|<params>The line is terminated by either a '\n' (linefeed) OR  '\r' (CR).	
 	        multiple '\r' or '\n' are ignored. Short lines are ignored
	   	<delay-ms> is how long to wait after performing the previous command, to issuing this command.
		dd        The device this command is aimed at.
		cccc      A command, as defined by the device.
		<params>  Any parameters needed, as defined by the command.
 
DoPeriodic:
	(1) adds the current line to the command buffer.
	(2) Reads the next line (IF ANY)
	(3) decodes the delay, sets the doPeriodic period to match.
	(4) creates the next command ready to send.

COMMANDS for this device.
    help        print a brief list of commands
    srun <name>[,<count>]
		Run the sequence <name>, repeating it <count> times.
    stop        Stop all operations - close current file.
    list        directory list of sequence files in flash. (only files ending in .seq)
    list all    directory List of ALL files and directories in flash.
    show <name> show the commands in the named sequence file
    sdel <name> delete a sequence file
    news <name> start defining a new sequence
    addc <delay>,<device>,<command>,params...
		Note that because this is a 'parameter' string, SMAC requires
		us to use commas - the sequencer will replace these with
		vertical bars (where needed) before storing it in the file.

= = = = = = = = = = = = = = = = = = = = = = = = 
= = = =   LIDAR 8x8 (DFRobot SEN0628)
Device #4

Uses DFRobot's library:  
	clone from github (github.com/DFRobot/DFRobot_MatrixLidar) under '*/lib' directory.
