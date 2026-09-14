void setupTime()
{
    unsigned long startHere = millis();
    int done = 0;
    int MM = 0, DD = 0, YY = 0, hh = 0, mm = 0, ss = 0, dd = 0;
    Serial.println(F("\nSet time and date in this format: YYYY,MM,DD,hh,mm,ss,dd[0-6]Mon-Sun"));
    Serial.println(F("15 secs only"));
   
    do
    {
	    if (Serial.available())
	    {
	        YY = Serial.parseInt();
	        MM = Serial.parseInt();
	        DD = Serial.parseInt();
	        hh = Serial.parseInt();
	        mm = Serial.parseInt();
	        ss = Serial.parseInt();
	        dd = Serial.parseInt();
	        delay_millis(10);
	        adjustDate(YY, MM, DD, hh, mm, ss, dd);
	        readTimeStamp();
	        Serial.print("Current timestamp: ");
	        Serial.println(Ctimestamp);
	        done = 1;
	    }else{
	    	delay(10);
	    }
	} while (((millis() - startHere) < 120000) && done == 0); //2 minutes
}


void adjustDate(int year, int month, int date,
                int hour, int min, int sec, int weekday)
{
    Serial.println("Writing RTC...");

    DateTime dt(year, month, date, hour, min, sec, weekday);

    rtc.setDateTime(dt);

    delay(100);

    DateTime verify = rtc.now();

    Serial.print("Verify Year: ");
    Serial.println(verify.year());

    Serial.print("Verify Month: ");
    Serial.println(verify.month());

    Serial.print("Verify Day: ");
    Serial.println(verify.date());
}

float readTemp()
{
    float temp;
    rtc.convertTemperature();
    temp = rtc.getTemperature();
    return temp;
}

char new_temp[15];
char *readTempRTC()
{
    char tmp[10];
    rtc.convertTemperature();
    float temp = rtc.getTemperature();
    snprintf(tmp, sizeof tmp, "%.2f", temp);
    strncpy(new_temp, tmp, sizeof(tmp));
    return new_temp;
}

void readTimeStamp()
{
    DateTime now = rtc.now(); //get the current date-time
    String ts = String(now.year());

    if (now.month() <= 9)
    {
        ts += "0" + String(now.month());
    }
    else
    {
        ts += String(now.month());
    }

    if (now.date() <= 9)
    {
        ts += "0" + String(now.date());
    }
    else
    {
        ts += String(now.date());
    }

    if (now.hour() <= 9)
    {
        ts += "0" + String(now.hour());
    }
    else
    {
        ts += String(now.hour());
    }

    if (now.minute() <= 9)
    {
        ts += "0" + String(now.minute());
    }
    else
    {
        ts += String(now.minute());
    }

    if (now.second() <= 9)
    {
        ts += "0" + String(now.second());
    }
    else
    {
        ts += String(now.second());
    }

    ts.remove(0, 2); //remove 1st 2 data in ts
    ts.toCharArray(Ctimestamp, 13);
}

char *readDateTime()
{
    static char storeDt[50];
    storeDt[0] = '\0';

    DateTime now = rtc.now(); //get the current date-time
    String ts = String(now.year());

    if (now.month() <= 9)
    {
        ts += "0" + String(now.month());
    }
    else
    {
        ts += String(now.month());
    }

    if (now.date() <= 9)
    {
        ts += "0" + String(now.date());
    }
    else
    {
        ts += String(now.date());
    }

    if (now.hour() <= 9)
    {
        ts += "0" + String(now.hour());
    }
    else
    {
        ts += String(now.hour());
    }

    if (now.minute() <= 9)
    {
        ts += "0" + String(now.minute());
    }
    else
    {
        ts += String(now.minute());
    }

    if (now.second() <= 9)
    {
        ts += "0" + String(now.second());
    }
    else
    {
        ts += String(now.second());
    }

    ts.remove(0, 2); //remove 1st 2 data in ts
    // ts.toCharArray(Ctimestamp, 13);
    ts.toCharArray(storeDt, 13);

    return storeDt;
}

int samplingTime(){
	DateTime now = rtc.now();
	if ((now.minute() == 0) || (now.minute() == 30)){
		return 1;
	// } else if ((now.minute() == 5) || (now.minute() == 35)){
	// 	return 1;
	} else if ((now.minute() == 10) || (now.minute() == 40)){
		return 1;
	// } else if ((now.minute() == 15) || (now.minute() == 45)){
	// 	return 1;
	} else if ((now.minute() == 20) || (now.minute() == 50)){
		return 1;
	// } else if ((now.minute() == 25) || (now.minute() == 55)){
	// 	return 1;

	} else {
		return 0;
	}
}


void setNextBaseAlarm()
{
    rtc.clearINTStatus();
    delay(100);

    DateTime now = rtc.now();

    switch (baseConfig.wakeInterval)
    {
        case 10:

            if (now.minute() < 9)
                store_rtc = 9;
            else if (now.minute() < 19)
                store_rtc = 19;
            else if (now.minute() < 29)
                store_rtc = 29;
            else if (now.minute() < 39)
                store_rtc = 39;
            else if (now.minute() < 49)
                store_rtc = 49;
            else if (now.minute() < 59)
                store_rtc = 59;
            else
                store_rtc = 9;

            break;

        case 15:

            if (now.minute() < 14)
                store_rtc = 14;
            else if (now.minute() < 29)
                store_rtc = 29;
            else if (now.minute() < 44)
                store_rtc = 44;
            else if (now.minute() < 59)
                store_rtc = 59;
            else
                store_rtc = 14;

            break;

        default:    //30 minutes

            if (now.minute() < 29)
                store_rtc = 29;
            else if (now.minute() < 59)
                store_rtc = 59;
            else
                store_rtc = 29;

            break;
    }

    rtc.enableInterrupts(store_rtc, 0);

    Serial.print("Next alarm at minute ");
    Serial.println(store_rtc);
}

void enable_rtc_interrupt()
{
    rtc.enableInterrupts(store_rtc, 00); // interrupt at (minutes, seconds)
    if (DEBUG == 1)
    {
        Serial.print("Next alarm: ");
    }
    if (DEBUG == 1)
    {
        Serial.println(store_rtc);
    }
    readTimeStamp();
}

void delay_millis(int _delay)
{
  uint8_t delay_turn_on_flag = 0;
  unsigned long _delayStart = millis();
  // Serial.println("starting delay . . .");
  do
  {
    if ((millis() - _delayStart) > _delay)
    {
      _delayStart = millis();
      delay_turn_on_flag = 1;
      // Serial.println("delay timeout!");
    }
  } while (delay_turn_on_flag == 0);
}

void wake()
{
  //detach the interrupt in the ISR so that multiple ISRs are not called
  rtcWake = true;
  //detachInterrupt(RTCINTPIN);
}

void init_Sleep()
{
    // Keep the external 32 kHz oscillator running in standby
    SYSCTRL->XOSC32K.reg |=
        SYSCTRL_XOSC32K_RUNSTDBY |
        SYSCTRL_XOSC32K_ONDEMAND;

    // attachInterrupt() initially assigns EIC to GCLK0.
    // Reassign EIC to GCLK1, which uses the 32 kHz clock.
    REG_GCLK_CLKCTRL =
        GCLK_CLKCTRL_ID(GCM_EIC) |
        GCLK_CLKCTRL_GEN_GCLK1 |
        GCLK_CLKCTRL_CLKEN;

    while (GCLK->STATUS.bit.SYNCBUSY)
    {
        // Wait for synchronization
    }

    EIC->WAKEUP.reg |= EIC_WAKEUP_WAKEUPEN4;

    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
}

void sleepNow()
{
    rf95.sleep();

    Serial.println("MCU is going to sleep . . .");
    Serial.flush();

    //rtcWake = false;

    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

    __DSB();
    __WFI();

    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;

    Serial.println("MCU woke from sleep.");
}

void debugMenu()
{
    while (true)
    {
        Serial.println();
        Serial.println("========================================");
        Serial.println("          BASE DEBUG MODE");
        Serial.println("========================================");

        Serial.print("Current Wake Interval : ");
        Serial.print(baseConfig.wakeInterval);
        Serial.println(" minutes");

        Serial.print("Current RTC Time      : ");
        printCurrentDateTime();

        Serial.println();
        Serial.println("A - Manual RTCM Stream (6 min)");
        Serial.println("B - Change Wake Interval");
        Serial.println("C - Show RTC Time");
        Serial.println("D - Set RTC Time");
        Serial.println("X - Exit Debug Mode");

        Serial.println();
        Serial.print("Select option: ");

        while (Serial.available())
            Serial.read();

        while (!Serial.available());

        char choice = toupper(Serial.read());

        while (Serial.available())
            Serial.read();

        switch (choice)
        {
            case 'A':
                manualRTCMTest();
                break;

            case 'B':
                changeWakeInterval();
                break;

            case 'C':
                Serial.println();
                Serial.print("Current RTC Time: ");
                printCurrentDateTime();

                Serial.println();
                Serial.println("Press ENTER to continue...");
                while (!Serial.available());
                while (Serial.available()) Serial.read();
                break;

            case 'D':
                setupTime();
                break;

            case 'X':
                Serial.println();
                Serial.println("Leaving Debug Mode...");
                return;

            default:
                Serial.println();
                Serial.println("Invalid option.");
                break;
        }
    }
}


void printCurrentDateTime()
{
    DateTime now = rtc.now();

    Serial.print("Year: ");
    Serial.println(now.year());

    Serial.print("Month: ");
    Serial.println(now.month());

    Serial.print("Date: ");
    Serial.println(now.date());

    Serial.print("Hour: ");
    Serial.println(now.hour());

    Serial.print("Minute: ");
    Serial.println(now.minute());

    Serial.print("Second: ");
    Serial.println(now.second());
}


void loadBaseConfig()
{
    baseConfig = baseConfigFlash.read();

    if (baseConfig.wakeInterval != 10 &&
        baseConfig.wakeInterval != 15 &&
        baseConfig.wakeInterval != 30)
    {
        baseConfig.wakeInterval = 30;
        baseConfigFlash.write(baseConfig);
    }
}


void changeWakeInterval()
{
    Serial.println();
    Serial.println("Select Wake Interval");
    Serial.println("0 - 30 minutes");
    Serial.println("1 - 15 minutes");
    Serial.println("2 - 10 minutes");

    while (Serial.available()) Serial.read();
    while (!Serial.available());

    char c = Serial.read();

    switch (c)
    {
        case '0':
            baseConfig.wakeInterval = 30;
            break;

        case '1':
            baseConfig.wakeInterval = 15;
            break;

        case '2':
            baseConfig.wakeInterval = 10;
            break;

        default:
            Serial.println("Invalid selection.");
            return;
    }

    baseConfigFlash.write(baseConfig);

    Serial.print("Wake interval saved: ");
    Serial.print(baseConfig.wakeInterval);
    Serial.println(" minutes");
}


void manualRTCMTest()
{
    Serial.println();
    Serial.println("Streaming RTCM for 6 minutes...");

    streamRTCM();

    Serial.println("Finished.");
}


void RTCInit(uint8_t rtcPin)
{
    pinMode(rtcPin, INPUT);

    // Clear any pending SAMD21 EIC flag for EXTINT4 / D6
    REG_EIC_INTFLAG = EIC_INTFLAG_EXTINT4;

    attachInterrupt(
        digitalPinToInterrupt(rtcPin),
        wake,
        FALLING
    );
}
