#include "Wire.h"
#include <TimeLib.h>
#include <DS1307RTC.h>
#include <stdio.h>
#include <string.h>
#include <avr/sleep.h>
#include <avr/power.h>

#define DS3231_I2C_ADDRESS 0x68
#define interruptPin 17

#define btnUp 0
#define btnEnter 1
#define btnDn 2

//Pin 12 connected to ST_CP/RCK of 74HC595
#define latchPin 12
//Pin 11 connected to SH_CP/SCK of 74HC595
#define clockPin 11
//Pin 14 connected to DS/SER of 74HC595
#define dataPin 10

//Time element global variable
tmElements_t tm;

//time in milliseconds button must be pushed to change modes
const int keyPressDuration = 1000;

int iState = 0;         //State value for hour/minute adjust modes
int startPressed = 0;    // the time button was pressed
int endPressed = 0;      // the time button was released

// turns a standard byte into a BCD equivalent
byte DecToBcd(byte val)
{
 return( ((val/10) << 4) | (val%10) );
}

byte n_decToBcd(byte val) 
{ 
return ((val/10*16) + (val%10) ); 
}

//Prints two digits of an RTC output, as serialwriteline breaks
void print2digits(int number) 
 {
  if (number >= 0 && number < 10) 
    {
    Serial.write('0');
    }
  Serial.print(number);
}

//Called to update and shift current values to drivers
void updateTubes()
{
if (RTC.read(tm)) 
  {
  Serial.print("Time = ");
  print2digits(tm.Hour);
  Serial.write(':');
  print2digits(tm.Minute);
  Serial.write(':');
  print2digits(tm.Second);
  Serial.println(); 
  digitalWrite(latchPin, LOW);
  delay(2);
  //byte bSeconds = DecToBcd(tm.Second);
  //byte bMinutes = DecToBcd(tm.Minute);
  //byte bHours = DecToBcd(tm.Hour);
  byte bSeconds = n_decToBcd(tm.Second);
  byte bMinutes = n_decToBcd(tm.Minute);
  byte bHours =   n_decToBcd(tm.Hour);
  // swap reversed digits for V1.0 PCB
  bHours = (bHours >> 4) + (bHours << 4);
  bMinutes = (bMinutes >> 4) + (bMinutes << 4);
  /*
  Serial.print(bHours, BIN);
  Serial.print(" : ");
  Serial.print(bMinutes, BIN);
  Serial.print(" : ");
  Serial.println(bSeconds, BIN);
  */
  shiftOut(dataPin, clockPin, MSBFIRST, bSeconds);
  shiftOut(dataPin, clockPin, MSBFIRST, bMinutes);
  shiftOut(dataPin, clockPin, MSBFIRST, bHours); 
  delay(2); 
  digitalWrite(latchPin, HIGH);
  }   
else 
  {
  if (RTC.chipPresent()) 
    {
    Serial.println("The RTC is stopped.  Please run the SetTime");
    Serial.println("example to initialize the time and begin running.");
    Serial.println();
    } 
    else 
    {
    Serial.println("RTC read error!  Please check the circuitry.");
    Serial.println();
    }
  }
}

void incrementHour()
{
if (RTC.read(tm)) 
  {
  if(tm.Hour==23)
    {
    tm.Hour=0;
    }
    else
    {
    tm.Hour=tm.Hour+1;
    }
  //update RTC here
  RTC.write(tm);
  updateTubes(); 
  //bool blResult = RTC.write(tm);
  //Serial.println(blResult);
  }
}

void decrementHour()
{
if (RTC.read(tm)) 
  {
  if(tm.Hour==0)
    {
    tm.Hour=23;
    }
    else
    {
    tm.Hour=tm.Hour-1;
    }
  //update RTC here 
  RTC.write(tm); 
  //Update display
  updateTubes();
  }
}

void incrementMinute()
{
if (RTC.read(tm)) 
  {  
  if (tm.Minute==59)
    {
    tm.Minute=0;
    }
    else
    {
    tm.Minute=tm.Minute+1;
    } 
  //update RTC here 
  RTC.write(tm);
  //Update display
  updateTubes(); 
  }
}

void decrementMinute()
{
if (RTC.read(tm)) 
  {
  if (tm.Minute==0)
    {
    tm.Minute=59;
    }
    else
    {
    tm.Minute=tm.Minute-1;
    } 
  //update RTC here 
  RTC.write(tm);
  //Update display
  updateTubes();
  }  
}

//Handles interrupt triggered by 1HZ square wave on DS3231
//TODO: Attach interrupt to other functionvoid updateTubes?
void handleInterrupt() 
{
 sleep_disable();
//Serial.println("interrupt triggered");
updateTubes();
}

void setup() {
  pinMode(interruptPin, INPUT_PULLUP);
  pinMode(latchPin, OUTPUT);
  pinMode(dataPin, OUTPUT);  
  pinMode(clockPin, OUTPUT);
  pinMode(btnUp, INPUT_PULLDOWN);
  pinMode(btnEnter, INPUT_PULLDOWN);  
  pinMode(btnDn, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(interruptPin), handleInterrupt, FALLING);
  Serial.begin(9600);
  Serial.println("initializing");
  Wire.begin();
  delay(250);
  Wire.beginTransmission(DS3231_I2C_ADDRESS); //device address and STSRT command are queued
  Wire.write(0x0E); //Control Register Address is queued
  Wire.write(0x00); //Data for Control Register is queued
  Wire.endTransmission(); //queued information are transferred under ACK; STOP
}

void loop() {
//State 0: ignore up/dn buttons
startPressed = millis();
if(iState == 0)
  {
  if(digitalRead(btnEnter))
    {
     while(digitalRead(btnEnter))
     {
      delay(100);
     }
     endPressed = millis();
     if(endPressed - startPressed > keyPressDuration)
       {
       detachInterrupt(digitalPinToInterrupt(interruptPin)); 
       iState = 1; 
       Serial.println("Hour mode adjust entered");
       }
    }
  }
//state 1: hours adjust  
if(iState == 1)
  {
  if(digitalRead(btnUp))
      {
      delay(100);
      if(digitalRead(btnUp))
        {
        incrementHour();
        Serial.println("Increment hour"); 
        }
      }
      //send command to increase hours 
    if(digitalRead(btnDn))
      {
      delay(100);
      if(digitalRead(btnDn))
        {
        decrementHour();  
        Serial.println("Decrement hour"); 
        //send command to decrease hours 
        }
      }
  if(digitalRead(btnEnter))
    {
     //Make sure button held down
     while(digitalRead(btnEnter))
       {
        delay(50);
       }
     endPressed = millis();
     if(endPressed - startPressed > keyPressDuration)
       {
       iState = 2;  
       Serial.println("Minute mode adjust entered"); 
       }
    }  
  }
//state 2: minute adjust
if(iState == 2)
  {
  if(digitalRead(btnUp))
    {
    delay(100);
    if(digitalRead(btnUp))
      {
      incrementMinute();
      Serial.println("Increment minute"); 
      }
    }
    //send command to increase hours 
  if(digitalRead(btnDn))
    {
    delay(100);
    if(digitalRead(btnDn))
      {
      decrementMinute();  
      Serial.println("Decrement minute"); 
      //send command to decrease hours 
      }
    }
  if(digitalRead(btnEnter))
    {
     while(digitalRead(btnEnter))
       {
        delay(50);
       }
     endPressed = millis();
     if(endPressed - startPressed > keyPressDuration)
       {
       //Turn interrupt back on for normal operation
       attachInterrupt(digitalPinToInterrupt(interruptPin), handleInterrupt, FALLING);
       iState = 0; 
       Serial.println("Normal Mode entered, interrupt attached to 1HZ pin");   
       }
    }  
  }
delay(250);
/*   
set_sleep_mode(SLEEP_MODE_PWR_SAVE);
//SLEEP_MODE_IDLE         -the least power savings
//SLEEP_MODE_ADC
//SLEEP_MODE_PWR_SAVE
//SLEEP_MODE_STANDBY
//SLEEP_MODE_PWR_DOWN     -the most power savings
sleep_enable();
sei();
sleep_cpu();
*/
}
