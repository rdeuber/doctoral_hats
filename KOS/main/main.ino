#include <Arduino.h>
#include <U8x8lib.h>
#include <SPI.h>
#include <MFRC522.h>

#define RST_PIN_READER         22
#define SS_PIN_READER          5
#define CS_PIN_DISP            26
#define DC_PIN_DISP            21
#define RST_PIN_DISP           25

// Reader.
MFRC522 mfrc522(SS_PIN_READER, RST_PIN_READER); 

// Display.
U8X8_SSD1322_NHD_256X64_4W_HW_SPI u8x8(CS_PIN_DISP, DC_PIN_DISP, RST_PIN_DISP);

bool _isCumulusScanned = false;

String _recentScannedItem = "";

String _str1 = "";
String _str2 = "";


void setup() {
  // Initialize serial.
	Serial.begin(9600);
	while (!Serial);

  // Initialize SPI.
	SPI.begin();

  // Initialize reader.
	mfrc522.PCD_Init();
	delay(4);				// Allow time after init to be ready.
	mfrc522.PCD_DumpVersionToSerial();

  // Initialize display.
	u8x8.begin();
  u8x8.setPowerSave(0);
  u8x8.setFont(u8x8_font_courB18_2x3_f);
  u8x8.setContrast(100);
  printDoubleLine("Scan loyalty", "card to begin!");
}


void checkItem(const String& content) {
  String code = content; // Copy scanned UID content.
  Serial.print("CheckItem function called.");
  getContentResponse(code);

  Serial.println();
  Serial.print(_str1);
  Serial.println();
  Serial.print(_str2);
  
  // Check if the item has been scanned already.
  if (code == _recentScannedItem) {
    if (code == "04 33 A0 2C 30 02 89") { // butter.
      
      printDoubleLine( "All hail", "the king!");
      delay(3000);
      
      printDoubleLine( "Scan another", "item ...");
      return;
    } else if (code == "04 53 0C D8 30 02 89") { // judas.
      
      printDoubleLine( "Wasters gonna", "waste!");
      delay(3000);
      
      printDoubleLine( "Scan another", "item ...");
      return;
    } else if (code == "04 62 5A A8 8F 61 80") { // burger.
      
      printDoubleLine( "What about", "health?");
      delay(3000);
      
      printDoubleLine( "Scan another", "item ...");
      return;
    } else if (code == "04 63 9A CA 30 02 89") { // croissant.
      
      printDoubleLine( "Barr na", "maidine duit!");
      delay(3000);
      
      printDoubleLine( "Scan another", "item ...");
      return;
    } else if (code == "04 F3 42 CA 30 02 89") { // paper 1.
      
      printDoubleLine( "It's grand!", "");
      delay(3000);
      
      printDoubleLine( "Scan another", "item ...");
      return;
    }
    printDoubleLine( "Already scanned", "tu dipwit!");
    delay(3000);
    
    printDoubleLine( "Scan another", "item ...");
    return;
  }
  
  Serial.println(code.c_str());
  Serial.println();
  
  printDoubleLine(_str1, _str2);
  delay(3000);
  
  printDoubleLine( "Scan another", "item ...");
}


void getContentResponse(const String& code) {
  if (code == "A3 6A CC A9") { // cumulus.
  _str1 = "Waste or Taste?";
  _str2 = "G.O.A.T. decides!";
  } else if (code == "04 63 62 41 22 02 89") { // pear.
  _str1 = "Not the health";
  _str2 = "lab!";
  } else if (code == "04 AE BA A7 8F 61 81") { // yogurt.
  _str1 = "Can't live";
  _str2 = "without!";
  } else if (code == "04 3C A8 AB 8F 61 80") { // milk.
  _str1 = "Jummy Irish Cow";
  _str2 = "Juice!";
  } else if (code == "04 63 9A CA 30 02 89") { // croissant.
  _str1 = "A Gipfeli... You";
  _str2 = "are not Swiss!";
  } else if (code == "04 53 0C D8 30 02 89") { // judas.
  _str1 = "Alltime classic";
  _str2 = "here to stay!";
  } else if (code == "04 93 34 37 30 02 89") { // banana.
  _str1 = "Travelled too";
  _str2 = "far!";
  } else if (code == "04 A2 A0 47 4F 61 80") { // paper 2.
  _str1 = "Not rECOmmended";
  _str2 = "by reviewers";
  } else if (code == "04 33 A0 2C 30 02 89") { // butter.
  _str1 = "Kerrygold for";
  _str2 = "the win!";
  } else if (code == "04 F3 42 CA 30 02 89") { // paper 1.
  _str1 = "Rest In Pieces";
  _str2 = "";
  } else if (code == "04 62 5A A8 8F 61 80") { // burger.
  _str1 = "Tasty Irish Beef";
  _str2 = "";
  } else {
  _str1 = "Unknown item.";
  _str2 = "";

  }
}


void printDoubleLine(const String& input1, const String& input2) {
  const char* finalResult1 = input1.c_str();
  const char* finalResult2 = input2.c_str();

  u8x8.clear();
  u8x8.drawString(0, 0, finalResult1);
  u8x8.drawString(0, 4, finalResult2);
}


void loop() {
	// Reset the loop if no new card present on the reader.
	if ( ! mfrc522.PICC_IsNewCardPresent()) {
		return;
	}

	// Select one of the cards.
	if ( ! mfrc522.PICC_ReadCardSerial()) {
		return;
	}
  
	 // Show UID on serial monitor.
  Serial.print("UID tag :");
  String content= "";
  
  for (byte i = 0; i < mfrc522.uid.size; i++) 
  {
     Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
     Serial.print(mfrc522.uid.uidByte[i], HEX);
     content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " "));
     content.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  content.toUpperCase();
  Serial.println();

  // check if cumulus is scanned first: (otherwise say it has been scanned already).
  if (content.substring(1) == "A3 6A CC A9") {
    if (_isCumulusScanned) {
      printDoubleLine("Card already", "scanned!");
      delay(3000);
      
      printDoubleLine("Scan another", "item ...");
      return;
    }
    _isCumulusScanned = true;
  }

  if ((content.substring(1) != "A3 6A CC A9") && (_isCumulusScanned == false)) return;

 checkItem(content.substring(1));
  _recentScannedItem = content.substring(1);
}
