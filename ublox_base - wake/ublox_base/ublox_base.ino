// LoRa Transmit Program Version 3
// ublox base - with wake intervals
// Edited by Kim Sibug | July 27, 2026


#include <Arduino.h>   // required before wiring_private.h
#include "wiring_private.h" // pinPeripheral() function
#include <SPI.h>
#include <RH_RF95.h>
#include <Wire.h> //Needed for I2C to GNSS
#include <SparkFun_u-blox_GNSS_Arduino_Library.h>

#include <LowPower.h>
#include <EnableInterrupt.h>
#include <FlashStorage.h>
#include "Sodaq_DS3231.h"
#include <Adafruit_SleepyDog.h>

typedef struct
{
    uint8_t wakeInterval;   // 10, 15, or 30 minutes
} BaseConfig;

FlashStorage(baseConfigFlash, BaseConfig);

BaseConfig baseConfig;

SFE_UBLOX_GNSS myGNSS;

volatile bool rtcWake = false;

#define RTCM_START 0xd3
#define BUFLEN 1000 //max size of data burst we can handle
#define STREAM_WINDOW 360000UL //RTCM sending duration via LoRa
#define SER_TIMEOUT 500 //Timeout in millisecs for reads into buffer from serial - needs to be longer than bit time at our baud
                        //rate and any other delay between packets from GPS

// for feather m0
#define RFM95_CS 8
#define RFM95_RST 4
#define RFM95_INT 3
#define RF95_FREQ 433.0
RH_RF95 rf95(RFM95_CS, RFM95_INT);

char Ctimestamp[13] = "";
uint16_t store_rtc = 00; //store rtc alarm
#define DEBUG 1
#define RTCINTPIN 6

/*
// We will use Serial2 - Rx on pin 11, Tx on pin 10
Uart Serial2 (&sercom1, 11, 10, SERCOM_RX_PAD_0, UART_TX_PAD_2);
void SERCOM1_Handler()
{
  Serial2.IrqHandler();
}
*/
#define U_SERIAL Serial1 // uses Feather's Rx/Tx pins
//U_SERIAL.begin(115200)
// The LED is turned on when 1st byte is received from the serial port. It is turned off after the last byte is transmitted over LoRa.
#define LED 13
//unsigned long start;s
void debugMenu();
void changeWakeInterval();
void showRTCTime();
void setupTime();
void manualRTCMTest();
void initializeLoRa();
void streamRTCM();
void loadBaseConfig();

void setup()
{
  Serial.begin(115200);
  U_SERIAL.begin(115200); 

  initializeLoRa();

  Wire.begin();
  
  rtc.begin();
  //rtc interrupt
  // attachInterrupt(RTCINTPIN, wake, FALLING);
  RTCInit(RTCINTPIN);
  init_Sleep(); //initialize MCU sleep state
  
  loadBaseConfig();  

  readTimeStamp();
  Serial.print("Current timestamp: ");
  Serial.println(Ctimestamp);

  delay(3000);

      if (Serial)
      {
          debugMenu();
      }

  setNextBaseAlarm();

  //attachInterrupt(RTCINTPIN, wake, FALLING);
  sleepNow();


}

void loop()
{
    if (rtcWake)
        {
            // Wake indication
        rtcWake = false;

        rtc.clearINTStatus();

        digitalWrite(LED, HIGH);
        delay(1000);
        digitalWrite(LED, LOW);

        streamRTCM();

        setNextBaseAlarm();
    }

    sleepNow();
}
