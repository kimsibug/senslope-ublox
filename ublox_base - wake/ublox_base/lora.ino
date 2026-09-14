void send_rtcm(){
	  uint8_t buf[BUFLEN];
	  uint8_t* bufptr;
	  int bytesRead;
	  int bytesLeft;
	  if (U_SERIAL.available())
	  {
	    digitalWrite(LED, HIGH);
	    bytesRead = U_SERIAL.readBytes((char *) buf, BUFLEN); // If timeout is set properly, this should read an entire burst from
	                                                       // the M8P.
	    Serial.println(bytesRead);  //This is useful for debugging if the serial monitor is open. It doesn't add much overhead to the
	                  //program.

	    // Process the entire received buffer (buf) in individual 200 byte packets.
	    //  bufptr points to the start of the bytes to be transmitted. It is moved through buf until all bytes are transmitted.
	    bufptr = buf;
	    bytesLeft = bytesRead;
	    while(bytesLeft > 0) {
		      if( bytesLeft < 200)
		      {
		        rf95.send(bufptr, bytesLeft);
		        bytesLeft = 0;
		      }
		      else
		      {
		        rf95.send(bufptr, 200);
		        bufptr += 200;
		        bytesLeft -= 200;
		      }
	    }

	   } else {
	   	Serial.println("no rtcm");
	   } 
	  digitalWrite(LED, LOW);
}


void streamRTCM()
{
    Serial.println("Streaming RTCM...");

    unsigned long start = millis();

    while ((millis() - start) < STREAM_WINDOW)
    {
        Watchdog.reset();  
        send_rtcm();
    }

    Serial.println("Finished streaming RTCM.");
}


void initializeLoRa()
{
    pinMode(LED, OUTPUT);

    pinMode(RFM95_RST, OUTPUT);
    digitalWrite(RFM95_RST, HIGH);

    Serial.println("Feather LoRa TX");

    // Manual reset
    digitalWrite(RFM95_RST, LOW);
    delay(10);
    digitalWrite(RFM95_RST, HIGH);
    delay(10);

    while (!rf95.init())
    {
        Serial.println("LoRa radio init failed");
        while (1);
    }

    Serial.println("LoRa radio init OK!");

    if (!rf95.setFrequency(RF95_FREQ))
    {
        Serial.println("setFrequency failed");
        while (1);
    }

    Serial.print("Set Freq to: ");
    Serial.println(RF95_FREQ);

    rf95.setModemConfig(RH_RF95::Bw500Cr45Sf128);
    rf95.setTxPower(23, false);

    U_SERIAL.setTimeout(SER_TIMEOUT);
}