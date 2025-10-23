
/* Extended  Security System Designed by Shakiul karim (Embedded System Engineer)
1. core distribution
2. phone and sms saved in EEPROM
3. Toggle switch(ful features and Beap Mode) state saved in EEPROM
4. toggle switch state saved in a Varible
5. OTP genarate

*/





#include <EEPROM.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <map>

#define RXp2 16
#define TXp2 17



bool calling_secquence_sensor_1 = false;    // initially disabled 
bool calling_secquence_sensor_2 = false;
bool calling_secquence_sensor_3 = false;
bool calling_secquence_sensor_4 = false;
bool calling_secquence_sensor_5 = false;

bool Send_Frist_SMS_content_To_Registered_Number_Control = false;



unsigned long startTime = 0;  
const unsigned long duration = 300000;  // 5 minutes in milliseconds
bool loopEnabled = false;  // Initially disabled
            //void enableLoop() {
                         // loopEnabled = true;
                         // startTime = millis();  // Store start time
                        //  Serial.println("Loop enabled for 5 minutes");
                          //    }

                            
                            
                            
                            
        //void disableLoop() {
                    //loopEnabled = false;
                   // Serial.println("Loop disabled manually or after 5 minutes");
               // }
                          // Function that runs when enabled
         // void runFiveMinuteLoop() {
              //Serial.println("Running loop...");
              //delay(1000);  // Simulating task
          //////}





String callerNumber = ""; // Variable to store the caller number

// Function to parse the caller number
String parseCallerNumber(String clipMessage) {
    int startIdx = clipMessage.indexOf('\"') + 1; // Find the first quote
    int endIdx = clipMessage.indexOf('\"', startIdx); // Find the closing quote
    if (startIdx != -1 && endIdx != -1) {
        return clipMessage.substring(startIdx, endIdx); // Extract the number
    }
    return "Unknown"; // Return "Unknown" if parsing fails
}
////////////////////////////////


////////////////////////////////

int BuzzerPin = 5;

const int inputPin1 = 18;
const int inputPin2 = 19;
const int inputPin3 = 21;
const int inputPin4 = 22;
const int inputPin5 = 23;

int previousState1 = HIGH;
int previousState2 = HIGH;
int previousState3 = HIGH;
int previousState4 = HIGH;
int previousState5 = HIGH;

TaskHandle_t anotherTaskHandle = NULL;

//////////////////////////////////////////////
TaskHandle_t webServerTaskHandle = NULL;
TaskHandle_t softwareSerialTaskHandle = NULL;
//TaskHandle_t anotherTaskHandle = NULL;
//////////////////////////////////////////////



// Define shared flag
bool otpMatched = false; 
bool runAnotherTask = true;
unsigned long otpGeneratedTime = 0; // To store the time when OTP was generated
const unsigned long otpValidityDuration = 2 * 60 * 1000; // 5 minutes in milliseconds
int storedOTP = 0; // Global variable to store the sent OTP                       // stored OTP
String smsContent;

int sended_otp = 0;



bool DTMF_1_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_2_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_3_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_4_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_5_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_6_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_7_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_8_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_9_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_0_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_STAR_OTP_Check_loopEnabled = false;  // Initially disabled
bool DTMF_HASH_OTP_Check_loopEnabled = false;  // Initially disabled



volatile bool receiveDataEnabled = true; 
volatile bool receiveData_From_Sensor_LowLevel_detection_Control = false;
volatile bool receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = false;
int convertedSMScontent = 0;













struct Data {
  char username[20];
  char password[20];
  bool signupDone;
  bool toggleSwitchState; // New field for toggle switch state
};

struct PhoneMessage {
  char phoneNumber[15];
  char message[51];
};

Data storedData;
PhoneMessage phoneMessages[5];

const char* ssid = "Beam Sensor Security System ";
const char* password = "12345678";

AsyncWebServer server(80);

std::map<String, unsigned long> sessionTokens;
const unsigned long sessionTimeout = 60000;



//////////////////////////////////////////////////////////////////////////
void readSIM800LResponse(unsigned long timeout = 3000) {
  unsigned long startTime = millis();
  while (millis() - startTime < timeout) {
    while (Serial2.available()) {
      char c = Serial2.read();
      Serial.write(c); // For debugging — prints response to Serial Monitor
    }
  }
}



////////////////////////////////////////////////////////////////////////



    void Beap_Mode()
        {
                      Serial.println("beap_1");
              digitalWrite(BuzzerPin, 1);
              delay(1000); // 1-second delay
              Serial.println("beap_0");
              digitalWrite(BuzzerPin, 0);
              delay(1000); // 1-second delay
                //delay(1000); // 1-second delay



        }

        void waitFor30Seconds() {
          if (webServerTaskHandle != NULL) {
                vTaskSuspend(webServerTaskHandle);
            }
            if (softwareSerialTaskHandle != NULL) {
                vTaskSuspend(softwareSerialTaskHandle);
            }
            if (anotherTaskHandle != NULL) {
                vTaskSuspend(anotherTaskHandle);
            }

            // Wait for 30 seconds
            for (int i = 0; i < 10; i++) {
                Serial.println(i);
                       // delay(1000); // 1-second delay
        Serial.println("beap_1");
              digitalWrite(BuzzerPin, 1);
              delay(1000); // 1-second delay
              Serial.println("beap_0");
              digitalWrite(BuzzerPin, 0);
              delay(1000); // 1-second delay
                //delay(1000); // 1-second delay
            }

            // Resume tasks
            if (webServerTaskHandle != NULL) {
                vTaskResume(webServerTaskHandle);
            }
            if (softwareSerialTaskHandle != NULL) {
                vTaskResume(softwareSerialTaskHandle);
            }
            if (anotherTaskHandle != NULL) {
                vTaskResume(anotherTaskHandle);
            }



        }
        void turnOffWiFi() {
            WiFi.softAPdisconnect(true);
            WiFi.mode(WIFI_OFF);
            Serial.println("WiFi Access Point turned off");
        }

        void restartWiFi() {
            WiFi.mode(WIFI_AP);
            WiFi.softAP(ssid, password);
            Serial.println("WiFi Access Point restarted");
            Serial.print("AP IP Address: ");
            Serial.println(WiFi.softAPIP());
        }

        String parseSenderNumber(String message) {
            int startIndex = message.indexOf("\"") + 1; // Locate the first quote
            int endIndex = message.indexOf("\"", startIndex); // Locate the closing quote
            if (startIndex != -1 && endIndex != -1) {
                return message.substring(startIndex, endIndex); // Extract the sender's number
            }
            return "Unknown";
        }

////////////////////////// OTP /////////////////////////////////

//unsigned long otpGeneratedTime = 0; // To store the time when OTP was generated
//const unsigned long otpValidityDuration = 5 * 60 * 1000; // 5 minutes in milliseconds
int currentOTP = 0; // To store the OTP

int generateOTP()
 {
    unsigned long currentMillis = millis();
    if (currentOTP == 0 || (currentMillis - otpGeneratedTime >= otpValidityDuration)) {
        // Generate new OTP and update the timestamp
        currentOTP = random(100000, 999999); // Generate a 6-digit OTP
        otpGeneratedTime = currentMillis;   // Update generation time
    }
    return currentOTP; // Return the current OTP
}
////////////////////////////// sendOTP ///////////////////////////////////////////////
void sendOTP(int otp, const String& phoneNumber) {
    if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
        Serial.println("Invalid phone number format.");
        return; // Exit function if the phone number is invalid
    }

    sended_otp = otp; // Store OTP in the global variable

    String message = "Your OTP is: " + String(sended_otp); // Use sended_otp in the message
        Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
    vTaskDelay(2000 / portTICK_PERIOD_MS);

    Serial.print("Sending OTP to: ");
    Serial.println(phoneNumber);

    Serial2.println("AT+CMGF=1"); // Set SMS text mode
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.print("AT+CMGS=\"");
    Serial2.print(phoneNumber);
    Serial2.println("\"");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.println(message); // Send OTP message
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.write(26); // End message with CTRL+Z
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial.println("OTP sent successfully: " + message);
}


            bool OTP_Confirmation_For_Fullfeatures_Mode_CONTROLL_FLAG = false; // Global flag to control OTP sending              // OTP  confirmation for fullfeatures 

                                     void OTP_Confirmation_For_Fullfeatures_Mode(int otp, const String& phoneNumber) {
                                            if (!OTP_Confirmation_For_Fullfeatures_Mode_CONTROLL_FLAG) return; // Check flag before sending OTP

                                            if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
                                                Serial.println("Invalid phone number format.");
                                                return;
                                            }

                                            sended_otp = otp; // Store OTP in the global variable

                                            String message = "Your OTP is: " + String(sended_otp);
                                            Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
                                            vTaskDelay(2000 / portTICK_PERIOD_MS);

                                            Serial.print("Sending OTP to: ");
                                            Serial.println(phoneNumber);

                                            Serial2.println("AT+CMGF=1"); // Set SMS text mode
                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                            Serial2.print("AT+CMGS=\"");
                                            Serial2.print(phoneNumber);
                                            Serial2.println("\"");
                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                            Serial2.println(message); // Send OTP message
                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                            Serial2.write(26); // End message with CTRL+Z
                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                            Serial.println("OTP sent successfully: " + message);

                                            OTP_Confirmation_For_Fullfeatures_Mode_CONTROLL_FLAG = false; // Reset flag after sending OTP
                                        }
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/*
bool FullFeatures_OTP_and_Execution_confirmation = false;
        void Fullfeatures_execution_confirmation_SMS_Content(const String& phoneNumber) {
                                        if (!FullFeatures_OTP_and_Execution_confirmation) return; // Check flag before sending SMS

                                        if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
                                            Serial.println("Invalid phone number format.");
                                            return;
                                        }

                                        String message = "OTP confirmed and System Run FullFeatures Mode.";
                                        
                                        Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
                                        vTaskDelay(2000 / portTICK_PERIOD_MS);

                                        Serial.print("Sending SMS to: ");
                                        Serial.println(phoneNumber);

                                        Serial2.println("AT+CMGF=1"); // Set SMS text mode
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.print("AT+CMGS=\"");
                                        Serial2.print(phoneNumber);
                                        Serial2.println("\"");
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.println(message); // Send predefined SMS message
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.write(26); // End message with CTRL+Z
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial.println("SMS sent successfully: " + message);

                                        FullFeatures_OTP_and_Execution_confirmation = false; // Reset flag after sending SMS
                                    }

                                    */

 bool allowFullFeaturesSMS = false;

void Fullfeatures_execution_confirmation_SMS_Content(const String& phoneNumber) {
    static bool alreadySent = false;  // Prevent multiple SMS in one trigger cycle

    if (!allowFullFeaturesSMS || alreadySent) return;

    if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
        Serial.println("Invalid phone number format.");
        return;
    }

    String message = "OTP confirmed and System Run FullFeatures Mode.";

    Serial2.println("AT+CMGD=1,4");  // Delete ALL messages
    vTaskDelay(2000 / portTICK_PERIOD_MS);

    Serial.print("Sending SMS to: ");
    Serial.println(phoneNumber);

    Serial2.println("AT+CMGF=1");  // Set SMS text mode
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.print("AT+CMGS=\"");
    Serial2.print(phoneNumber);
    Serial2.println("\"");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.println(message);  // Send predefined SMS message
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.write(26);  // End message with CTRL+Z
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial.println("SMS sent successfully: " + message);

    alreadySent = true;         // Prevent re-sending
    allowFullFeaturesSMS = false;  // Block future calls
}


 ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /*
         bool BeapMode_OTP_and_Execution_confirmation = false;
        void BeapMode_execution_confirmation_SMS_Content(const String& phoneNumber) {
                                        if (!BeapMode_OTP_and_Execution_confirmation) return; // Check flag before sending SMS

                                        if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
                                            Serial.println("Invalid phone number format.");
                                            return;
                                        }

                                        String message = "OTP confirmed and System Run Beap Mode.";
                                        
                                        Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
                                        vTaskDelay(2000 / portTICK_PERIOD_MS);

                                        Serial.print("Sending SMS to: ");
                                        Serial.println(phoneNumber);

                                        Serial2.println("AT+CMGF=1"); // Set SMS text mode
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.print("AT+CMGS=\"");
                                        Serial2.print(phoneNumber);
                                        Serial2.println("\"");
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.println(message); // Send predefined SMS message
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.write(26); // End message with CTRL+Z
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial.println("SMS sent successfully: " + message);

                                         BeapMode_OTP_and_Execution_confirmation = false; // Reset flag after sending SMS
                                    }
*/



bool allowBeapModeSMS = false;

void BeapMode_execution_confirmation_SMS_Content(const String& phoneNumber) {
    static bool alreadySent = false;  // Ensure only one SMS per trigger

    if (!allowBeapModeSMS || alreadySent) return;  // Block if not allowed or already sent

    if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
        Serial.println("Invalid phone number format.");
        return;
    }

    String message = "OTP confirmed and System Run Beap Mode.";

    Serial2.println("AT+CMGD=1,4");  // Delete ALL messages
    vTaskDelay(2000 / portTICK_PERIOD_MS);

    Serial.print("Sending SMS to: ");
    Serial.println(phoneNumber);

    Serial2.println("AT+CMGF=1");  // Set SMS text mode
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.print("AT+CMGS=\"");
    Serial2.print(phoneNumber);
    Serial2.println("\"");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.println(message);  // Send predefined SMS message
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.write(26);  // End message with CTRL+Z
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial.println("SMS sent successfully: " + message);

    alreadySent = true;         // Prevent re-sending
    allowBeapModeSMS = false;   // Reset external trigger
}



///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
         bool SystemSailent_OTP_and_Execution_confirmation = false;
        void SystemSailent_execution_confirmation_SMS_Content(const String& phoneNumber) {
                                        if (!SystemSailent_OTP_and_Execution_confirmation) return; // Check flag before sending SMS

                                        if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
                                            Serial.println("Invalid phone number format.");
                                            return;
                                        }

                                        String message = "OTP confirmed and System Sailent-Mode executed.";
                                        
                                        Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
                                        vTaskDelay(2000 / portTICK_PERIOD_MS);

                                        Serial.print("Sending SMS to: ");
                                        Serial.println(phoneNumber);

                                        Serial2.println("AT+CMGF=1"); // Set SMS text mode
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.print("AT+CMGS=\"");
                                        Serial2.print(phoneNumber);
                                        Serial2.println("\"");
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.println(message); // Send predefined SMS message
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.write(26); // End message with CTRL+Z
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial.println("SMS sent successfully: " + message);

                                         SystemSailent_OTP_and_Execution_confirmation = false; // Reset flag after sending SMS
                                         Serial.println("flag reset");
                                    }

        */





/*

                          bool SystemSailent_OTP_and_Execution_confirmation = false;

                                                        void SystemSailent_execution_confirmation_SMS_Content(const String& phoneNumber) {
                                                            static bool alreadySent = false; // Prevent multiple SMS during one flag cycle

                                                            if (!SystemSailent_OTP_and_Execution_confirmation || alreadySent) return;

                                                            if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
                                                                Serial.println("Invalid phone number format.");
                                                                return;
                                                            }

                                                            String message = "OTP confirmed and System Sailent-Mode executed.";

                                                            Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
                                                            vTaskDelay(2000 / portTICK_PERIOD_MS);

                                                            Serial.print("Sending SMS to: ");
                                                            Serial.println(phoneNumber);

                                                            Serial2.println("AT+CMGF=1"); // Set SMS text mode
                                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                                            Serial2.print("AT+CMGS=\"");
                                                            Serial2.print(phoneNumber);
                                                            Serial2.println("\"");
                                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                                            Serial2.println(message); // Send predefined SMS message
                                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                                            Serial2.write(26); // End message with CTRL+Z
                                                            vTaskDelay(100 / portTICK_PERIOD_MS);

                                                            Serial.println("SMS sent successfully: " + message);

                                                            SystemSailent_OTP_and_Execution_confirmation = false;  // Clear external flag
                                                            alreadySent = true;                                    // Lock execution
                                                            Serial.println("Flag reset");
                                                      }

                                        */


 // this is working properly but try new another
bool allowSystemSailentSMS = false;

   void SystemSailent_execution_confirmation_SMS_Content(const String& phoneNumber) {
    static bool alreadySent = false;

    if (!allowSystemSailentSMS || alreadySent) return;  // block if not allowed

    if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
        Serial.println("Invalid phone number format.");
        return;
    }

    String message = "OTP confirmed and System Sailent-Mode executed.";

    Serial2.println("AT+CMGD=1,4");
    vTaskDelay(2000 / portTICK_PERIOD_MS);

    Serial.print("Sending SMS to: ");
    Serial.println(phoneNumber);

    Serial2.println("AT+CMGF=1");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.print("AT+CMGS=\"");
    Serial2.print(phoneNumber);
    Serial2.println("\"");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.println(message);
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.write(26);
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial.println("SMS sent successfully.");

    alreadySent = true;
    allowSystemSailentSMS = false;  // block future calls
}


/*

bool allowSystemSailentSMS = false;

void SystemSailent_execution_confirmation_SMS_Content(const String& phoneNumber) {
  static bool alreadySent = false;

  if (!allowSystemSailentSMS || alreadySent) return;

  if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
    Serial.println("Invalid phone number format.");
    return;
  }

  String message = "OTP confirmed and System Sailent-Mode executed.";

  Serial2.println("AT+CMGD=1,4");
  vTaskDelay(2000 / portTICK_PERIOD_MS);
  readSIM800LResponse();

  Serial.print("Sending SMS to: ");
  Serial.println(phoneNumber);

  Serial2.println("AT+CMGF=1");
  vTaskDelay(100 / portTICK_PERIOD_MS);
  readSIM800LResponse();

  Serial2.print("AT+CMGS=\"");
  Serial2.print(phoneNumber);
  Serial2.println("\"");
  vTaskDelay(500 / portTICK_PERIOD_MS); // Wait for '>' prompt
  readSIM800LResponse();

  Serial2.println(message);
  vTaskDelay(100 / portTICK_PERIOD_MS);

  Serial2.write(26); // Ctrl+Z
  vTaskDelay(5000 / portTICK_PERIOD_MS); // Wait for +CMGS confirmation
  readSIM800LResponse();

  Serial.println("SMS sent successfully.");

  alreadySent = true;
  allowSystemSailentSMS = false;
}

*/










/*
         bool SystemOutDoor_OTP_and_Execution_confirmation = false;
        void SystemOutDoor_execution_confirmation_SMS_Content(const String& phoneNumber) 
                                 {
                                        if (!SystemOutDoor_OTP_and_Execution_confirmation) return; // Check flag before sending SMS

                                        if (phoneNumber.length() < 10 || phoneNumber.length() > 15) 
                                        {
                                            Serial.println("Invalid phone number format.");
                                            return;
                                        }

                                        String message = "OTP confirmed and System Sailent-Mode executed.";
                                        
                                        Serial2.println("AT+CMGD=1,4"); // Delete ALL messages
                                        vTaskDelay(2000 / portTICK_PERIOD_MS);

                                        Serial.print("Sending SMS to: ");
                                        Serial.println(phoneNumber);

                                        Serial2.println("AT+CMGF=1"); // Set SMS text mode
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.print("AT+CMGS=\"");
                                        Serial2.print(phoneNumber);
                                        Serial2.println("\"");
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.println(message); // Send predefined SMS message
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial2.write(26); // End message with CTRL+Z
                                        vTaskDelay(100 / portTICK_PERIOD_MS);

                                        Serial.println("SMS sent successfully: " + message);

                                         SystemOutDoor_OTP_and_Execution_confirmation = false; // Reset flag after sending SMS

                                         //Serial2.println("AT+CMGDA=\"DEL ALL\"");

                                    }

                            */



bool allowSystemOutDoorSMS = false;

void SystemOutDoor_execution_confirmation_SMS_Content(const String& phoneNumber) {
    static bool alreadySent = false;

    if (!allowSystemOutDoorSMS || alreadySent) return;  // Block if not allowed

    if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
        Serial.println("Invalid phone number format.");
        return;
    }

    String message = "OTP confirmed and System OutDoor-Mode executed.";

    Serial2.println("AT+CMGD=1,4");  // Delete all messages
    vTaskDelay(2000 / portTICK_PERIOD_MS);

    Serial.print("Sending SMS to: ");
    Serial.println(phoneNumber);

    Serial2.println("AT+CMGF=1");  // Set SMS text mode
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.print("AT+CMGS=\"");
    Serial2.print(phoneNumber);
    Serial2.println("\"");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.println(message);  // Send predefined message
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.write(26);  // End message with CTRL+Z
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial.println("SMS sent successfully.");

    alreadySent = true;           // Lock further calls
    allowSystemOutDoorSMS = false;  // Reset external trigger
}




 /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////   
                      // bool Send_Frist_SMS_content_To_Registered_Number_Control = false;  // Control variable

                                 void Send_Frist_SMS_content_To_Registered_Number() {
                                          if (!Send_Frist_SMS_content_To_Registered_Number_Control) return;  // Check if sending is enabled

                                          // Get the first (0th) message from EEPROM
                                          int firstMessageAddress = sizeof(storedData);
                                          EEPROM.get(firstMessageAddress, phoneMessages[0]);

                                          const char *message = phoneMessages[0].message;

                                          for (int i = 0; i < 5; i++) {
                                            // Calculate the EEPROM offset for each phone number
                                            int address = sizeof(storedData) + (i * sizeof(PhoneMessage));
                                            EEPROM.get(address, phoneMessages[i]);  // Read each phone number from EEPROM

                                            if (strlen(phoneMessages[i].phoneNumber) > 0) {  // Check if number is valid
                                              Serial.print("Sending SMS to: ");
                                              Serial.println(phoneMessages[i].phoneNumber);

                                              // Set SMS mode to text
                                              Serial2.println("AT+CMGF=1");
                                              vTaskDelay(1000 / portTICK_PERIOD_MS);

                                              // Send the phone number
                                              Serial2.print("AT+CMGS=\"");
                                              Serial2.print(phoneMessages[i].phoneNumber);
                                              Serial2.println("\"");
                                              vTaskDelay(1000 / portTICK_PERIOD_MS);

                                              // Send the first (0th) message content
                                              Serial2.println(message);
                                              vTaskDelay(1000 / portTICK_PERIOD_MS);

                                              // Send Ctrl+Z to send the SMS
                                              Serial2.write(26);
                                              vTaskDelay(5000 / portTICK_PERIOD_MS);

                                              Serial.println("SMS Sent!");
                                            } else {
                                              Serial.print("Skipping empty phone number slot: ");
                                              Serial.println(i + 1);
                                            }
                                          }

                                          Serial.println("Finished sending SMS to all numbers.");
                                          Send_Frist_SMS_content_To_Registered_Number_Control = false;
                                        }




/*
void sendOTP(int otp, const String& phoneNumber) {
    if (phoneNumber.length() < 10 || phoneNumber.length() > 15) {
        Serial.println("Invalid phone number format.");
        return; // Exit function if the phone number is invalid
    }

    String message = "Your OTP is: " + String(otp); // Prepare the message
    Serial.print("Sending OTP to: ");
    Serial.println(phoneNumber);

    Serial2.println("AT+CMGF=1"); // Set SMS text mode
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.print("AT+CMGS=\"");
    Serial2.print(phoneNumber);
    Serial2.println("\"");
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.println(message); // Send OTP message
    vTaskDelay(100 / portTICK_PERIOD_MS);

    Serial2.write(26); // End message with CTRL+Z
    vTaskDelay(1000 / portTICK_PERIOD_MS);

    Serial.println("OTP sent successfully.");
}
*/




/////////////////////////////// varify OTP ////////////////////////

void sendSMS_For_Aleart_ONE_BY_ONE (int index) {                   //////// sending sms to every phone number with every stored smsContent
    if (index < 0 || index >= 5) return; // Ensure valid index

    Serial.print("Sending SMS to: ");
    Serial.println(phoneMessages[index].phoneNumber);

    Serial2.println("AT+CMGF=1"); // Set SMS mode to text
    vTaskDelay(1000 / portTICK_PERIOD_MS); // Wait 1 second

    Serial2.print("AT+CMGS=\"");
   Serial2.print(phoneMessages[index].phoneNumber);
    Serial2.println("\"");
    vTaskDelay(1000 / portTICK_PERIOD_MS); // Wait 1 second

    Serial2.print(phoneMessages[index].message);
    vTaskDelay(500 / portTICK_PERIOD_MS); // Wait 500ms

    Serial2.write(26); // End message with Ctrl+Z
    vTaskDelay(3000 / portTICK_PERIOD_MS); // Wait 3 seconds

    Serial.println("SMS Sent!");

      /*
      for (int i = 0; i < 5; i++) {
    sendSMS(i);
    vTaskDelay(5000 / portTICK_PERIOD_MS); // Wait 5 seconds before sending the next SMS
      }





      */






}
void sendSMSToAll(const char *message) {                                                    // SENDING SMS to every phone number with a specific SMScontent
  for (int i = 0; i < 5; i++) {  // Loop through stored phone numbers
    EEPROM.get(i * sizeof(PhoneMessage), phoneMessages[i]);  // Read from EEPROM

    if (strlen(phoneMessages[i].phoneNumber) > 0) {  // Check if valid number
      Serial.print("Sending SMS to: ");
      Serial.println(phoneMessages[i].phoneNumber);

      Serial2.println("AT+CMGF=1");  // Set SMS mode to text
      vTaskDelay(1000 / portTICK_PERIOD_MS);
      
      Serial2.print("AT+CMGS=\"");
      Serial2.print(phoneMessages[i].phoneNumber);
      Serial2.println("\"");
      delay(1000);

      Serial2.println(message);  // Send the provided message
      delay(1000);

      Serial2.write(26);  // Ctrl+Z to send SMS
      delay(5000);

      Serial.println("SMS Sent!");
    }
  }
}

/*
void callSequence_1(bool &calling_secquence_sensor_1) {
  if (calling_secquence_sensor_1) {
    EEPROM.get(0, storedData);
    Serial.print("Calling: ");
    Serial.println(phoneMessages[0].phoneNumber);

    for (int i = 0; i < 4; i++) {
      Serial2.println("ATD" + String(phoneMessages[0].phoneNumber) + ";");  // Dial
      vTaskDelay(3000 / portTICK_PERIOD_MS);  // Wait for SIM800L response

      unsigned long startTime = millis();
      bool isBusy = false;

      while (millis() - startTime < 30000) {  // Wait up to 30 seconds
        if (Serial2.available()) {
          String receivedMessage = Serial2.readStringUntil('\n');
          receivedMessage.trim();
          Serial.println(receivedMessage);

          if (receivedMessage.indexOf("BUSY") != -1) {  
            Serial.println("Call Busy! Skipping...");
            isBusy = true;
            break;  // Exit wait loop immediately
          }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
      }

      Serial2.println("ATH");  // Hang up the call
      vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait before calling next number

      if (isBusy) {
        break;  // Skip to the next number
      }
    }

    // Call the next 4 phone numbers, 2 times each
    for (int i = 1; i <= 4; i++) {
      EEPROM.get(i, storedData);
      Serial.print("Calling: ");
      Serial.println(phoneMessages[i].phoneNumber);

      for (int j = 0; j < 2; j++) {
        Serial2.println("ATD" + String(phoneMessages[i].phoneNumber) + ";");
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        unsigned long startTime = millis();
        bool isBusy = false;

        while (millis() - startTime < 30000) {
          if (Serial2.available()) {
            String receivedMessage = Serial2.readStringUntil('\n');
            receivedMessage.trim();
            Serial.println(receivedMessage);

            if (receivedMessage.indexOf("BUSY") != -1) {
              Serial.println("Call Busy! Skipping to the next number...");
              isBusy = true;
              break;
            } else if (receivedMessage.indexOf("NO CARRIER") != -1 && isBusy) {
              Serial.println("NO CARRIER after BUSY detected. Moving on...");
              break;  // Skip further processing if NO CARRIER comes after BUSY
            }
          }
          vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        Serial2.println("ATH");  // Hang up
        vTaskDelay(10000 / portTICK_PERIOD_MS);

        if (isBusy) {
          break;  // Move to the next number
        }
      }
    }
  }
}
*/


void callSequence_1(bool &calling_secquence_sensor_1) {                                                                                     // calling Secquence 1
  if (calling_secquence_sensor_1) {
    EEPROM.get(0, storedData);
    Serial.print("Calling: ");
    Serial.println(phoneMessages[0].phoneNumber);

    for (int i = 0; i < 4; i++) {
      Serial2.println("ATD" + String(phoneMessages[0].phoneNumber) + ";");  // Dial
      vTaskDelay(3000 / portTICK_PERIOD_MS);  // Wait for SIM800L response

      unsigned long startTime = millis();
      bool isBusy = false;

      while (millis() - startTime < 30000) {  // Wait up to 30 seconds
        if (Serial2.available()) {
          String receivedMessage = Serial2.readStringUntil('\n');
          receivedMessage.trim();
          Serial.println(receivedMessage);

          if (receivedMessage.indexOf("BUSY") != -1) {  
            Serial.println("Call Busy! Skipping...");
            isBusy = true;
            break;  // Exit wait loop immediately
          }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
      }

      Serial2.println("ATH");  // Hang up the call
      vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait before calling next number

      if (isBusy) {
        break;  // Skip to the next number
      }
    }

    // Call the next 4 phone numbers, 2 times each
    for (int i = 1; i <= 4; i++) {
      EEPROM.get(i, storedData);
      Serial.print("Calling: ");
      Serial.println(phoneMessages[i].phoneNumber);

      for (int j = 0; j < 2; j++) {
        Serial2.println("ATD" + String(phoneMessages[i].phoneNumber) + ";");
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        unsigned long startTime = millis();
        bool isBusy = false;

        while (millis() - startTime < 30000) {
          if (Serial2.available()) {
            String receivedMessage = Serial2.readStringUntil('\n');
            receivedMessage.trim();
            Serial.println(receivedMessage);

            if (receivedMessage.indexOf("BUSY") != -1) {
              Serial.println("Call Busy! Skipping to the next number...");
              isBusy = true;
              break;
            } else if (receivedMessage.indexOf("NO CARRIER") != -1 && isBusy) {
              Serial.println("NO CARRIER after BUSY detected. Moving on...");
              break;  // Skip further processing if NO CARRIER comes after BUSY
            }
          }
          vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        Serial2.println("ATH");  // Hang up
        vTaskDelay(10000 / portTICK_PERIOD_MS);

        if (isBusy) {
          break;  // Move to the next number
        }
      }
    }

    // Print calling sequence completed message
    Serial.println("Calling Sequence Completed.");
    calling_secquence_sensor_1 = false;
      vTaskDelay(30000 / portTICK_PERIOD_MS);
      Send_Frist_SMS_content_To_Registered_Number_Control = true;        // frist calling Secquence will be complete then jump to Sending  SMS  content  secquence 
  }
}


void callSequence_2(bool &calling_secquence_sensor_2) {
  if (calling_secquence_sensor_2) {
    EEPROM.get(0, storedData);
    Serial.print("Calling: ");
    Serial.println(phoneMessages[0].phoneNumber);

    for (int i = 0; i < 4; i++) {
      Serial2.println("ATD" + String(phoneMessages[0].phoneNumber) + ";");  // Dial
      vTaskDelay(3000 / portTICK_PERIOD_MS);  // Wait for SIM800L response

      unsigned long startTime = millis();
      bool isBusy = false;

      while (millis() - startTime < 30000) {  // Wait up to 30 seconds
        if (Serial2.available()) {
          String receivedMessage = Serial2.readStringUntil('\n');
          receivedMessage.trim();
          Serial.println(receivedMessage);

          if (receivedMessage.indexOf("BUSY") != -1) {  
            Serial.println("Call Busy! Skipping...");
            isBusy = true;
            break;  // Exit wait loop immediately
          }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
      }

      Serial2.println("ATH");  // Hang up the call
      vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait before calling next number

      if (isBusy) {
        break;  // Skip to the next number
      }
    }

    // Call the next 4 phone numbers, 2 times each
    for (int i = 1; i <= 4; i++) {
      EEPROM.get(i, storedData);
      Serial.print("Calling: ");
      Serial.println(phoneMessages[i].phoneNumber);

      for (int j = 0; j < 2; j++) {
        Serial2.println("ATD" + String(phoneMessages[i].phoneNumber) + ";");
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        unsigned long startTime = millis();
        bool isBusy = false;

        while (millis() - startTime < 30000) {
          if (Serial2.available()) {
            String receivedMessage = Serial2.readStringUntil('\n');
            receivedMessage.trim();
            Serial.println(receivedMessage);

            if (receivedMessage.indexOf("BUSY") != -1) {
              Serial.println("Call Busy! Skipping to the next number...");
              isBusy = true;
              break;
            } else if (receivedMessage.indexOf("NO CARRIER") != -1 && isBusy) {
              Serial.println("NO CARRIER after BUSY detected. Moving on...");
              break;  // Skip further processing if NO CARRIER comes after BUSY
            }
          }
          vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        Serial2.println("ATH");  // Hang up
        vTaskDelay(10000 / portTICK_PERIOD_MS);

        if (isBusy) {
          break;  // Move to the next number
        }
      }
    }

    // Print calling sequence completed message
    Serial.println("Calling Sequence Completed.");
    calling_secquence_sensor_2 = false;

  }
}


void callSequence_3(bool &calling_secquence_sensor_3) {
  if (calling_secquence_sensor_3) {
    EEPROM.get(0, storedData);
    Serial.print("Calling: ");
    Serial.println(phoneMessages[0].phoneNumber);

    for (int i = 0; i < 4; i++) {
      Serial2.println("ATD" + String(phoneMessages[0].phoneNumber) + ";");  // Dial
      vTaskDelay(3000 / portTICK_PERIOD_MS);  // Wait for SIM800L response

      unsigned long startTime = millis();
      bool isBusy = false;

      while (millis() - startTime < 30000) {  // Wait up to 30 seconds
        if (Serial2.available()) {
          String receivedMessage = Serial2.readStringUntil('\n');
          receivedMessage.trim();
          Serial.println(receivedMessage);

          if (receivedMessage.indexOf("BUSY") != -1) {  
            Serial.println("Call Busy! Skipping...");
            isBusy = true;
            break;  // Exit wait loop immediately
          }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
      }

      Serial2.println("ATH");  // Hang up the call
      vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait before calling next number

      if (isBusy) {
        break;  // Skip to the next number
      }
    }

    // Call the next 4 phone numbers, 2 times each
    for (int i = 1; i <= 4; i++) {
      EEPROM.get(i, storedData);
      Serial.print("Calling: ");
      Serial.println(phoneMessages[i].phoneNumber);

      for (int j = 0; j < 2; j++) {
        Serial2.println("ATD" + String(phoneMessages[i].phoneNumber) + ";");
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        unsigned long startTime = millis();
        bool isBusy = false;

        while (millis() - startTime < 30000) {
          if (Serial2.available()) {
            String receivedMessage = Serial2.readStringUntil('\n');
            receivedMessage.trim();
            Serial.println(receivedMessage);

            if (receivedMessage.indexOf("BUSY") != -1) {
              Serial.println("Call Busy! Skipping to the next number...");
              isBusy = true;
              break;
            } else if (receivedMessage.indexOf("NO CARRIER") != -1 && isBusy) {
              Serial.println("NO CARRIER after BUSY detected. Moving on...");
              break;  // Skip further processing if NO CARRIER comes after BUSY
            }
          }
          vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        Serial2.println("ATH");  // Hang up
        vTaskDelay(10000 / portTICK_PERIOD_MS);

        if (isBusy) {
          break;  // Move to the next number
        }
      }
    }

    // Print calling sequence completed message
    Serial.println("Calling Sequence Completed.");
    calling_secquence_sensor_3 = false;

  }
}



void callSequence_4(bool &calling_secquence_sensor_4) {
  if (calling_secquence_sensor_4) {
    EEPROM.get(0, storedData);
    Serial.print("Calling: ");
    Serial.println(phoneMessages[0].phoneNumber);

    for (int i = 0; i < 4; i++) {
      Serial2.println("ATD" + String(phoneMessages[0].phoneNumber) + ";");  // Dial
      vTaskDelay(3000 / portTICK_PERIOD_MS);  // Wait for SIM800L response

      unsigned long startTime = millis();
      bool isBusy = false;

      while (millis() - startTime < 30000) {  // Wait up to 30 seconds
        if (Serial2.available()) {
          String receivedMessage = Serial2.readStringUntil('\n');
          receivedMessage.trim();
          Serial.println(receivedMessage);

          if (receivedMessage.indexOf("BUSY") != -1) {  
            Serial.println("Call Busy! Skipping...");
            isBusy = true;
            break;  // Exit wait loop immediately
          }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
      }

      Serial2.println("ATH");  // Hang up the call
      vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait before calling next number

      if (isBusy) {
        break;  // Skip to the next number
      }
    }

    // Call the next 4 phone numbers, 2 times each
    for (int i = 1; i <= 4; i++) {
      EEPROM.get(i, storedData);
      Serial.print("Calling: ");
      Serial.println(phoneMessages[i].phoneNumber);

      for (int j = 0; j < 2; j++) {
        Serial2.println("ATD" + String(phoneMessages[i].phoneNumber) + ";");
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        unsigned long startTime = millis();
        bool isBusy = false;

        while (millis() - startTime < 30000) {
          if (Serial2.available()) {
            String receivedMessage = Serial2.readStringUntil('\n');
            receivedMessage.trim();
            Serial.println(receivedMessage);

            if (receivedMessage.indexOf("BUSY") != -1) {
              Serial.println("Call Busy! Skipping to the next number...");
              isBusy = true;
              break;
            } else if (receivedMessage.indexOf("NO CARRIER") != -1 && isBusy) {
              Serial.println("NO CARRIER after BUSY detected. Moving on...");
              break;  // Skip further processing if NO CARRIER comes after BUSY
            }
          }
          vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        Serial2.println("ATH");  // Hang up
        vTaskDelay(10000 / portTICK_PERIOD_MS);

        if (isBusy) {
          break;  // Move to the next number
        }
      }
    }

    // Print calling sequence completed message
    Serial.println("Calling Sequence Completed.");
    calling_secquence_sensor_4 = false;

  }
}

void callSequence_5(bool &calling_secquence_sensor_5) {
  if (calling_secquence_sensor_5) {
    EEPROM.get(0, storedData);
    Serial.print("Calling: ");
    Serial.println(phoneMessages[0].phoneNumber);

    for (int i = 0; i < 4; i++) {
      Serial2.println("ATD" + String(phoneMessages[0].phoneNumber) + ";");  // Dial
      vTaskDelay(3000 / portTICK_PERIOD_MS);  // Wait for SIM800L response

      unsigned long startTime = millis();
      bool isBusy = false;

      while (millis() - startTime < 30000) {  // Wait up to 30 seconds
        if (Serial2.available()) {
          String receivedMessage = Serial2.readStringUntil('\n');
          receivedMessage.trim();
          Serial.println(receivedMessage);

          if (receivedMessage.indexOf("BUSY") != -1) {  
            Serial.println("Call Busy! Skipping...");
            isBusy = true;
            break;  // Exit wait loop immediately
          }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
      }

      Serial2.println("ATH");  // Hang up the call
      vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait before calling next number

      if (isBusy) {
        break;  // Skip to the next number
      }
    }

    // Call the next 4 phone numbers, 2 times each
    for (int i = 1; i <= 4; i++) {
      EEPROM.get(i, storedData);
      Serial.print("Calling: ");
      Serial.println(phoneMessages[i].phoneNumber);

      for (int j = 0; j < 2; j++) {
        Serial2.println("ATD" + String(phoneMessages[i].phoneNumber) + ";");
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        unsigned long startTime = millis();
        bool isBusy = false;

        while (millis() - startTime < 30000) {
          if (Serial2.available()) {
            String receivedMessage = Serial2.readStringUntil('\n');
            receivedMessage.trim();
            Serial.println(receivedMessage);

            if (receivedMessage.indexOf("BUSY") != -1) {
              Serial.println("Call Busy! Skipping to the next number...");
              isBusy = true;
              break;
            } else if (receivedMessage.indexOf("NO CARRIER") != -1 && isBusy) {
              Serial.println("NO CARRIER after BUSY detected. Moving on...");
              break;  // Skip further processing if NO CARRIER comes after BUSY
            }
          }
          vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        Serial2.println("ATH");  // Hang up
        vTaskDelay(10000 / portTICK_PERIOD_MS);

        if (isBusy) {
          break;  // Move to the next number
        }
      }
    }

    // Print calling sequence completed message
    Serial.println("Calling Sequence Completed.");
    calling_secquence_sensor_5 = false;

  }
}

///////////////////////////////////////////////////////////////////


                                                        bool sensorModeControlEnabled = true;  // You can change this to false to disable the function

////////////////////////////////////////////////////////////////////

bool SystemSailent_Controll = false;
                void SystemSailent()
                        {
                            if (!SystemSailent_Controll) return;

                                    // write here for System Sailent execution code ....
                                    receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = false;
                                    receiveData_From_Sensor_LowLevel_detection_Control = false;
                                    sensorModeControlEnabled = false;  // You can change this to false to disable the function


                        }

bool SystemOutDoor_Controll = false;
void SystemOutDoor()
                        {
                            if (!SystemOutDoor_Controll) return;

                                    // write here for System Sailent execution code ....
                                    receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = false;
                                    receiveData_From_Sensor_LowLevel_detection_Control = true;
                                    sensorModeControlEnabled = true;  // You can change this to false to disable the function


                        }


////////////////////////////////////////////////////////////





    bool beepEnabled = false;  // Set to true to allow beeping, false to disable

              void BeapNeeded() {
                if (!beepEnabled) return;  // Exit if beeping is disabled

                Serial.println("Beep...");
                digitalWrite(BuzzerPin, HIGH);  // Turn on buzzer
                vTaskDelay(200 / portTICK_PERIOD_MS);  // Beep duration (200ms)                                                       
                digitalWrite(BuzzerPin, LOW);   // Turn off buzzer
                SystemSailent_Controll = false;
              }


  bool continious_Sound_Enable = false;

              void continious_Sound ()
              {
                  if (!continious_Sound_Enable) return;
                  Serial.println("Sound Sound Sound");
                   digitalWrite(BuzzerPin, HIGH);  // Turn on buzzer 


              }

///////////////////////////////////////////


const char* signupPage = R"(
<!DOCTYPE html>
<html>
  <head>
    <style>
      body {
        background-color: #f0f2f5;
        color: #000;
        display: flex;
        justify-content: center;
        align-items: center;
        height: 100vh;
        margin: 0;
        font-family: 'Arial', sans-serif;
      }
      form {
        background-color: #ffffff;
        padding: 40px;
        border-radius: 8px;
        box-shadow: 0 2px 4px rgba(0, 0, 0, 0.1);
        width: 100%;
        max-width: 400px;
        text-align: center;
      }
      h2 {
        color: #1877f2;
        margin-bottom: 20px;
        font-size: 24px;
      }
      label {
        display: block;
        margin-bottom: 8px;
        text-align: left;
      }
      input[type="text"],
      input[type="password"] {
        width: calc(100% - 22px);
        padding: 12px;
        margin-bottom: 16px;
        border: 1px solid #ddd;
        border-radius: 4px;
        font-size: 16px; 
      }
      input[type="submit"] {
        width: 100%;
        padding: 12px;
        background-color: #1877f2;
        border: none;
        border-radius: 4px;
        color: #ffffff;
        font-size: 16px;
        cursor: pointer;
      }
      input[type="submit"]:hover {
        background-color: #165eab;
      }
    </style>
  </head>
  <body>
    <form action="/signup" method="post">
      <h2>Signup Page</h2>
      <label for="username">Username:</label>
      <input type="text" id="username" name="username">
      <label for="password">Password:</label>
      <input type="password" id="password" name="password">
      <input type="submit" value="Signup">
    </form>
  </body>
</html>

)";

const char* loginPage = R"(
<!DOCTYPE html>
<html>
  <head>
    <style>
      body {
        background-color: #f0f2f5;
        color: #000;
        display: flex;
        justify-content: center;
        align-items: center;
        height: 100vh;
        margin: 0;
        font-family: 'Arial', sans-serif;
      }
      form {
        background-color: #ffffff;
        padding: 40px;
        border-radius: 8px;
        box-shadow: 0 2px 4px rgba(0, 0, 0, 0.1);
        width: 100%;
        max-width: 400px;
        text-align: center;
      }
      h2 {
        color: #1877f2;
        margin-bottom: 20px;
        font-size: 24px;
      }
      label {
        display: block;
        margin-bottom: 8px;
        text-align: left;
      }
      input[type="text"],
      input[type="password"] {
        width: calc(100% - 22px);
        padding: 12px;
        margin-bottom: 16px;
        border: 1px solid #ddd;
        border-radius: 4px;
        font-size: 16px;
      }
      input[type="submit"] {
        width: 100%;
        padding: 12px;
        background-color: #1877f2;
        border: none;
        border-radius: 4px;
        color: #ffffff;
        font-size: 16px;
        cursor: pointer;
      }
      input[type="submit"]:hover {
        background-color: #165eab;
      }
    </style>
  </head>
  <body>
    <form action="/login" method="post">
      <h2>Login Page</h2>
      <label for="username">Username:</label>
      <input type="text" id="username" name="username">
      <label for="password">Password:</label>
      <input type="password" id="password" name="password">
      <input type="submit" value="Login">
    </form>
  </body>
</html>
)";

String generateDashboardPage() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
  <head>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
      body {
        font-family: Arial, sans-serif;
        background-color: skyblue;
        margin: 0;
        padding: 0;
      }

      .container {
        width: 100%;
        max-width: 900px;
        margin: 0 auto;
        padding: 20px;
      }

      .header {
        text-align: center;
        background-color: #3b5998;
        color: white;
        padding: 15px;
        font-size: 24px;
        border-radius: 5px;
      }

      .button-container {
        margin-top: 15px;
        display: flex;
        flex-direction: column;
        gap: 10px;
      }

      .button {
        background-color: #3b5998;
        color: white;
        padding: 15px;
        border: none;
        border-radius: 5px;
        font-size: 18px;
        cursor: pointer;
        transition: background-color 0.3s;
        width: 100%;
        box-sizing: border-box;
      }

      .button:hover {
        background-color: #2d4373;
      }

      .input-container {
        margin: 20px 0;
        background-color: white;
        padding: 20px;
        border-radius: 10px;
        box-shadow: 0 0 10px rgba(0, 0, 0, 0.1);
      }

      .input-pair {
        display: flex;
        flex-direction: row;
        justify-content: space-between;
        gap: 20px;
        margin-bottom: 15px;
        flex-wrap: wrap;
      }

      .input-group {
        flex: 1;
        min-width: 100%;
      }

      @media(min-width: 600px) {
        .input-group {
          min-width: 45%;
        }
      }

      .input-group label {
        font-size: 16px;
        font-weight: bold;
        color: #333;
        display: block;
        margin-bottom: 5px;
      }

      .input-group input {
        width: 100%;
        padding: 10px;
        border: 1px solid #ccc;
        border-radius: 5px;
        font-size: 14px;
      }

      .footer {
        text-align: center;
        margin-top: 20px;
        color: #333;
      }

      .toggle-container {
        display: flex;
        align-items: center;
        justify-content: center;
        margin: 20px 0;
      }

      .toggle-label {
        font-size: 16px;
        margin-right: 10px;
      }

      .toggle-switch {
        position: relative;
        display: inline-block;
        width: 60px;
        height: 34px;
      }

      .toggle-switch input {
        opacity: 0;
        width: 0;
        height: 0;
      }

      .slider {
        position: absolute;
        cursor: pointer;
        top: 0;
        left: 0;
        right: 0;
        bottom: 0;
        background-color: #ccc;
        transition: 0.4s;
        border-radius: 34px;
      }

      .slider:before {
        position: absolute;
        content: "";
        height: 26px;
        width: 26px;
        border-radius: 50%;
        left: 4px;
        bottom: 4px;
        background-color: white;
        transition: 0.4s;
      }

      input:checked + .slider {
        background-color: #3b5998;
      }

      input:checked + .slider:before {
        transform: translateX(26px);
      }
    </style>
  </head>
  <body>
    <div class="container">
      <div class="header">
        <h2>Dashboard</h2>
      </div>

      <div class="button-container">
        <form action="/logout" method="post">
          <input type="submit" class="button" value="Logout">
        </form>
        <form action="/reset" method="post">
          <input type="submit" class="button" value="Reset">
        </form>
      </div>

      <div class="input-container">
        <h3>Phone Numbers and Messages Input</h3>
        <form action="/save" method="post">
  )rawliteral";

  for (int i = 0; i < 5; i++) {
    page += "<div class='input-pair'>";
    page += "<div class='input-group'>";
    page += "<label for='phoneNumber" + String(i) + "'>Phone Number " + String(i + 1) + ":</label>";
    page += "<input type='text' id='phoneNumber" + String(i) + "' name='phoneNumber" + String(i) + "' value='" + String(phoneMessages[i].phoneNumber) + "'>";
    page += "</div>";
    page += "<div class='input-group'>";
    page += "<label for='message" + String(i) + "'>Message " + String(i + 1) + ":</label>";
    page += "<input type='text' id='message" + String(i) + "' name='message" + String(i) + "' value='" + String(phoneMessages[i].message) + "'>";
    page += "</div>";
    page += "</div>";
  }

  page += R"rawliteral(
          <input type="submit" class="button" value="Save">
        </form>
      </div>

      <div class="toggle-container">
        <span class="toggle-label" id="modeLabel">Full Features Mode</span>
        <label class="toggle-switch">
          <input type="checkbox" id="modeToggle" onchange="toggleMode()">
          <span class="slider"></span>
        </label>
      </div>

      <div class="footer">
        <p>&copy; 2025 Community-Based Industrial IoT</p>
      </div>
    </div>

    <script>
      function toggleMode() {
        const modeToggle = document.getElementById('modeToggle');
        const modeLabel = document.getElementById('modeLabel');

        if (modeToggle.checked) {
          modeLabel.textContent = 'Beep Mode';
          fetch('/setMode?mode=beep');
        } else {
          modeLabel.textContent = 'Full Features Mode';
          fetch('/setMode?mode=full');
        }
      }

      window.onload = function() {
        const toggle = document.getElementById('modeToggle');
        const label = document.getElementById('modeLabel');
        toggle.checked = )rawliteral" + String(storedData.toggleSwitchState ? "true" : "false") + R"rawliteral(;
        label.textContent = toggle.checked ? 'Beep Mode' : 'Full Features Mode';
      };
    </script>
  </body>
</html>
  )rawliteral";

  return page;
}






const char* successPage = R"(
<!DOCTYPE html>
<html>
  <head>
    <style>
      body {
        background-color: #f0f2f5;
        color: #000;
        display: flex;
        flex-direction: column;
        align-items: center;
        justify-content: center;
        height: 100vh;
        margin: 0;
        font-family: 'Arial', sans-serif;
        text-align: center;
      }
      h2 {
        color: #1877f2;
        margin: 0;
        font-size: 24px;
      }
      p {
        margin: 10px 0;
        font-size: 16px;
        color: #333;
      }
      img {
        margin-top: 20px;
        max-width: 100px; /* Adjust size as needed */
      }
      a {
        margin-top: 20px;
        font-size: 16px;
        color: #1877f2;
        text-decoration: none;
        border: 1px solid #1877f2;
        padding: 10px 20px;
        border-radius: 5px;
      }
      a:hover {
        background-color: #1877f2;
        color: #ffffff;
      }
    </style>
  </head>
  <body>
    <h2>Save Successful</h2>
    <p>Phone numbers and messages have been saved successfully!</p>
    
    <a href="/dashboard">Back to Dashboard</a>
  </body>
</html>
)";

String generateSessionToken() {
  String token = "";
  for (int i = 0; i < 16; i++) {
    token += String(char(random(97, 123))); 
  }
  return token;
}

void webServerTask(void* pvParameters);
void softwareSerialTask(void* pvParameters);
void anotherTask(void* pvParameters);
void receiveData();

void setup() {


  pinMode(inputPin1, INPUT_PULLUP);
  pinMode(inputPin2, INPUT_PULLUP);
  pinMode(inputPin3, INPUT_PULLUP);
  pinMode(inputPin4, INPUT_PULLUP);
  pinMode(inputPin5, INPUT_PULLUP);

   pinMode(BuzzerPin,OUTPUT); 



  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RXp2, TXp2);
/////////////////////////////////////////// OTP SEED /////////////
randomSeed(analogRead(A0)); // Seed for generating random numbers

///////////////////////////////////////OTP SEED //////////


  //WiFi.softAP(ssid, password);
        turnOffWiFi();





  EEPROM.begin(1024);
  EEPROM.get(0, storedData);




    

  for (int i = 0; i < 5; i++) 
  {
    EEPROM.get(sizeof(Data) + i * sizeof(PhoneMessage), phoneMessages[i]);
  }

  if (storedData.toggleSwitchState != true && storedData.toggleSwitchState != false) 
{
  storedData.toggleSwitchState = false; // Default to Full Features Mode
  EEPROM.put(0, storedData);
  EEPROM.commit();

}



    xTaskCreatePinnedToCore(webServerTask, "WebServerTask", 10000, NULL, 1, &webServerTaskHandle, 0); // Core 0
    xTaskCreatePinnedToCore(softwareSerialTask, "SoftwareSerialTask", 10000, NULL, 3, &softwareSerialTaskHandle, 0); // Core 1
    xTaskCreatePinnedToCore(anotherTask, "AnotherTask", 10000, NULL, 1, &anotherTaskHandle, 1); // Core 1
  /////////////////

      waitFor30Seconds() ;        // Waiting for first Time Boot

restartWiFi();

  Serial2.println("AT+DDET=1");  // DTMF
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    Serial2.println("AT+CMGF=1"); // Set SMS text mode
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    Serial2.println("AT+CSCS=\"GSM\""); // Set character set
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    Serial2.println("AT+CNMI=2,2,0,0,0"); // Enable immediate SMS notifications
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    Serial2.println("AT+CPMS=\"SM\""); // Use SIM storage for SMS
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    Serial2.println("AT+CMGDA=\"DEL ALL\"");
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}

void loop() {
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
//********************************************************(___________Server and Route Configuration_____)*********************************************************************//
void webServerTask(void* pvParameters) {
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    EEPROM.get(0, storedData);
    if (storedData.signupDone) {
      request->redirect("/login");
    } else {
      request->redirect("/signup");
    }
  });

  server.on("/signup", HTTP_GET, [](AsyncWebServerRequest *request) {
    EEPROM.get(0, storedData);
    if (storedData.signupDone) {
      request->redirect("/login");
    } else {
      request->send(200, "text/html", signupPage);
    }
  });

  server.on("/signup", HTTP_POST, [](AsyncWebServerRequest *request) {
    EEPROM.get(0, storedData);
    if (storedData.signupDone) {
      request->send(403, "text/plain", "Signup is already completed.");
      return;
    }

    if (request->hasParam("username", true) && request->hasParam("password", true)) {
      String username = request->getParam("username", true)->value();
      String password = request->getParam("password", true)->value();

      username.toCharArray(storedData.username, 20);
      password.toCharArray(storedData.password, 20);
      storedData.signupDone = true;

      EEPROM.put(0, storedData);
      EEPROM.commit();
      vTaskDelay(100 / portTICK_PERIOD_MS);
      request->redirect("/login");
      } 
      else 
      {
      request->send(400, "text/plain", "Missing username or password");
      }
  });

  server.on("/login", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", loginPage);
  });

  server.on("/login", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (request->hasParam("username", true) && request->hasParam("password", true)) {
      String username = request->getParam("username", true)->value();
      String password = request->getParam("password", true)->value();

      EEPROM.get(0, storedData);

      if (String(storedData.username) == username && String(storedData.password) == password) {
        String token = generateSessionToken();
        sessionTokens[token] = millis();
        AsyncWebServerResponse *response = request->beginResponse(302, "text/plain", "");
        response->addHeader("Set-Cookie", "sessionToken=" + token + "; path=/");
        response->addHeader("Location", "/dashboard");
        request->send(response);
      } else {
        request->send(401, "text/plain", "Invalid username or password");
      }
    } else {
      request->send(400, "text/plain", "Missing username or password");
    }
  });

  server.on("/dashboard", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasHeader("Cookie")) {
      request->redirect("/login");
      return;
    }

    String cookie = request->header("Cookie");
    int start = cookie.indexOf("sessionToken=");
    if (start == -1) {
      request->redirect("/login");
      return;
    }

    start += 13;
    int end = cookie.indexOf(";", start);
    if (end == -1) end = cookie.length();
    String token = cookie.substring(start, end);

    if (sessionTokens.find(token) == sessionTokens.end()) {
      request->redirect("/login");
      return;
    }

    unsigned long currentTime = millis();
    if (currentTime - sessionTokens[token] > sessionTimeout) {
      sessionTokens.erase(token);
      request->redirect("/login");
      return;
    }

    sessionTokens[token] = currentTime;
    request->send(200, "text/html", generateDashboardPage());
  });

  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request) {
    for (int i = 0; i < 5; i++) {
      if (request->hasParam("phoneNumber" + String(i), true) && request->hasParam("message" + String(i), true)) {
        String phoneNumber = request->getParam("phoneNumber" + String(i), true)->value();
        String message = request->getParam("message" + String(i), true)->value();

        phoneNumber.toCharArray(phoneMessages[i].phoneNumber, 15);
        message.toCharArray(phoneMessages[i].message, 500);

        EEPROM.put(sizeof(Data) + i * sizeof(PhoneMessage), phoneMessages[i]);
      }
    }
    EEPROM.commit();
    vTaskDelay(100 / portTICK_PERIOD_MS);
    request->send(200, "text/html", successPage);
  });

  server.on("/logout", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (request->hasParam("token")) {
      String token = request->getParam("token")->value();
      sessionTokens.erase(token);
    }
    request->redirect("/login");
  });

  server.on("/reset", HTTP_POST, [](AsyncWebServerRequest *request) {
    for (int i = 0; i < 512; i++) {
      EEPROM.write(i, 0);
    }
    EEPROM.commit();
    ESP.restart();
  });

server.on("/setMode", HTTP_GET, [](AsyncWebServerRequest *request) {
  if (request->hasParam("mode")) {
    String mode = request->getParam("mode")->value();
    EEPROM.get(0, storedData);

    if (mode == "beep") {
      storedData.toggleSwitchState = true;
    } else if (mode == "full") {
      storedData.toggleSwitchState = false;
    }

    EEPROM.put(0, storedData);
    EEPROM.commit();

    request->send(200, "text/plain", "Mode updated");
  } else {
    request->send(400, "text/plain", "Missing mode parameter");
  }
});


  // Serve the dashboard page
  server.on("/dashboard", HTTP_GET, [](AsyncWebServerRequest *request) {
    EEPROM.get(0, storedData); // Load the latest toggle switch state
    request->send(200, "text/html", generateDashboardPage());
  });


  server.begin();
  vTaskDelete(NULL);
}



//************************************************(___________Software Serial Task_______________)********************************************************//

void softwareSerialTask(void* pvParameters) {

while(1)
{

    if (Serial2.available() > 0) {
        String receivedMessage = Serial2.readStringUntil('\n');
        Serial.print("Received: ");
        Serial.println(receivedMessage);

              vTaskDelay(1000 / portTICK_PERIOD_MS);

                          // Check if the message contains "+CLIP"
        if (receivedMessage.indexOf("+CLIP:") != -1) {
            callerNumber = parseCallerNumber(receivedMessage); // Extract caller number
            Serial.println("Caller Number: " + callerNumber); // Print the extracted caller number
        }

              vTaskDelay(100 / portTICK_PERIOD_MS);
            if (receivedMessage.indexOf("+CMT:") != -1) 
            {
               // Serial.println("SMS received!");

                   // Process the SMS content
                     smsContent = Serial2.readStringUntil('\n'); // Get SMS body
                    //Serial.println("SMS Content: " + smsContent);
                    convertedSMScontent = smsContent.toInt(); // Convert to integer

                  // (Optional) Extract sender details from the +CMT: line
                    String senderNumber = parseSenderNumber(receivedMessage);
                   if (senderNumber != "") 


                   {
                    Serial.println("Sender Number: " + senderNumber);
                   } else 
                
                    {
                    Serial.println("Failed to parse sender number.");
                    }    

                     //processReceivedMessage(smsContent);
            
            }


              
              



           if (receivedMessage.indexOf("RING") != -1) {
            Serial.println("Incoming call detected!");
            Serial2.println("ATA"); // Answer the call
                               // if (anotherTaskHandle != NULL) 
                   // {
                       //  vTaskSuspend(anotherTaskHandle); // Stop the second task
                          // anotherTaskHandle = NULL; // Reset handle
                    // }



        }

                if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 1") != -1) 
                  {
                  Serial.println("RING and +DTMF: 1 detected!");




                    }
                else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 2") != -1)
                {
                    
                    runAnotherTask = false; // Set the flag to stop the second loop
                    Serial.println("RING and +DTMF: 2 detected!");
                      

         } 
                else if (receivedMessage.indexOf("RING") != -1|| receivedMessage.indexOf("+DTMF: 3") != -1)
                {
                    Serial.println("RING and +DTMF: 3 detected!");
                        Serial2.println("ATH"); // Hang up the call
                        vTaskDelay(1000/ portTICK_PERIOD_MS);
                        EEPROM.get(0, storedData);
                        String phoneNumber=(phoneMessages[0].phoneNumber);
                        //String phoneNumber = "+8801840756581";
                                       int otp = generateOTP(); // Generate a new OTP
                                       startTime = millis();  // Store start time

                                        sendOTP(otp, phoneNumber); // Call the function to send OTP
                                        

                } 
                          else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 4") != -1) 
                          {
                              Serial.println("RING and +DTMF: 4 detected!");

                            ///////////////////////////////////////
                           /* int otp = generateOTP();
                              Serial.println("Generated OTP: " + String(otp)); // Print the OTP

                                                EEPROM.get(0, storedData);
                                              Serial.print("Phone Number ");
                                             Serial.println(phoneMessages[0].phoneNumber);
                                            Serial.println(phoneMessages[0].message);

                                        */
                          } 
                                            else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 5") != -1)
                                                            {
 
                                                                  sended_otp = generateOTP();
                                                                  startTime = millis();  // Store start time
                                                                  DTMF_5_OTP_Check_loopEnabled = true;
                                                                                     // loopEnabled = true;
                                                                                   
                                                                                      Serial.println("Loop enabled for 5 minutes");


                                                                                        }

                          else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 6") != -1) 
                          {
                              Serial.println("RING and +DTMF: 6 detected!");
                                receiveDataEnabled = false;


                          } 
                          else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 7") != -1) {
                              Serial.println("RING and +DTMF: 7 detected!");

                              receiveDataEnabled = true;
                          }
                          else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 8") != -1) 
                          {
                              Serial.println("RING and +DTMF: 8 detected!");

                                 Serial2.println("ATH"); // Hang up the call
                                                          vTaskDelay(1000/ portTICK_PERIOD_MS);
                                                          EEPROM.get(0, storedData);
                                                          String phoneNumber=(phoneMessages[0].phoneNumber);
                                                          //String phoneNumber = "+8801840756581";
                                                           int otp = generateOTP(); // Generate a new OTP
                                                           startTime = millis();  // Store start time

                                                          sendOTP(otp, phoneNumber); // Call the function to send OTP
                                                          DTMF_8_OTP_Check_loopEnabled =  true;


                          }
                          else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 9") != -1)
                          {
                              Serial.println("RING and +DTMF: 9 detected!");

                              // storedData.toggleSwitchState = 1;        // Store 1  beap mode
                               // EEPROM.put(0, storedData);               
                               // EEPROM.commit();


                             // Serial2.println("ATH"); // Hang up the call


                                    Serial2.println("ATH"); // Hang up the call
                                                          vTaskDelay(1000/ portTICK_PERIOD_MS);
                                                          EEPROM.get(0, storedData);
                                                          String phoneNumber=(phoneMessages[0].phoneNumber);
                                                          //String phoneNumber = "+8801840756581";
                                                           int otp = generateOTP(); // Generate a new OTP
                                                           startTime = millis();  // Store start time

                                                          sendOTP(otp, phoneNumber); // Call the function to send OTP
                                                          DTMF_9_OTP_Check_loopEnabled = true;



                                      } 
                          else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: 0") != -1) 
                          {
                              Serial.println("RING and +DTMF: 0 detected!");
                              Serial.println("Yes I am Here.. now sending Aleart sms everyOne");

                             // storedData.toggleSwitchState = 0;        // Store 0   fullfeatures mode
                               // EEPROM.put(0, storedData);               
                               // EEPROM.commit();


                               Serial2.println("ATH"); // Hang up the call
                          }

                else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: *") != -1) 
                          {
                                  Serial.println(" Ring and Star Detected * "); 

                                  /* 
                                  storedData.toggleSwitchState = 0;                         // Store 0   fullfeatures mode
                                  EEPROM.put(0, storedData);               
                                  EEPROM.commit();
                                  Serial2.println("ATH"); // Hang up the call
                                  */

                                                          Serial2.println("ATH"); // Hang up the call
                                                          vTaskDelay(1000/ portTICK_PERIOD_MS);
                                                          EEPROM.get(0, storedData);
                                                          String phoneNumber=(phoneMessages[0].phoneNumber);
                                                          //String phoneNumber = "+8801840756581";
                                                           int otp = generateOTP(); // Generate a new OTP
                                                           startTime = millis();  // Store start time

                                                          sendOTP(otp, phoneNumber); // Call the function to send OTP
                                                          ///////////////////////////////
                                                          DTMF_STAR_OTP_Check_loopEnabled = true;
                                                          
                          }

              else if (receivedMessage.indexOf("RING") != -1 || receivedMessage.indexOf("+DTMF: #") != -1) 
                          {

                                Serial.println("RING and +DTMF: # detected!");

                                
                                                          Serial2.println("ATH"); // Hang up the call
                                                          vTaskDelay(1000/ portTICK_PERIOD_MS);
                                                          EEPROM.get(0, storedData);
                                                          String phoneNumber=(phoneMessages[0].phoneNumber);
                                                          //String phoneNumber = "+8801840756581";
                                                           int otp = generateOTP(); // Generate a new OTP
                                                           startTime = millis();  // Store start time

                                                          sendOTP(otp, phoneNumber); // Call the function to send OTP
                               
                               /*
                                storedData.toggleSwitchState = 1;                             // Store 1  beap mode
                                EEPROM.put(0, storedData);               
                                EEPROM.commit();
                                  */


                                  // Serial2.println("ATH"); // Hang up the call

                                  DTMF_HASH_OTP_Check_loopEnabled = true;

                          }


                      }

                      vTaskDelay(10 / portTICK_PERIOD_MS);

                      EEPROM.get(0, storedData);
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                                          receiveData_From_Sensor_LowLevel_detection(); 
                                          receiveData_From_Sensor_Change_detection_for_Beap_Sound();
                                                        continious_Sound ();

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                                        


//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        /*
                          if (storedData.toggleSwitchState) {  
    // Condition when toggleSwitchState is ON (true)
    //Serial.println("Toggle Switch is ON: Executing ON state actions... Beap Mode FUnctionality");
                                    receiveData_From_Sensor_LowLevel_detection_Control = false;
                                     receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = true;


    // Add actions for ON state here
                  } 
                    else {  
                             receiveData_From_Sensor_LowLevel_detection_Control = true;
                              receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = false;


    // Condition when toggleSwitchState is OFF (false)
    //Serial.println("Toggle Switch is OFF: Executing OFF state actions... Fullfeature Mode FUntionalality");
    // Add actions for OFF state here
                                               }

                            */




                                      updateSensorMode();
                                  









                    }
                  }

//****************************************(______________Testing Task_________)******************************************************//
          bool lastToggleState = false;

          void anotherTask(void* pvParameters) 
          {



            while (1) {
            
            //Serial.println(" system Starting . in cycle ");
            //Serial.print("smsContent_printing : ");
            //Serial.println(smsContent);
            //Serial.println(sended_otp);
            //  receiveData();
            //  vTaskDelay(10/ portTICK_PERIOD_MS);
           // EEPROM.put(0, storedData);
            ///EEPROM.commit();

            // Print the value of toggleSwitchState
            //bool toggleState = storedData.toggleSwitchState;
            bool toggleState = storedData.toggleSwitchState;  // Read the current state

        if (toggleState != lastToggleState) {  // Check if state has changed
            Serial.print("Toggle state changed to: ");
            Serial.println(toggleState ? "ON" : "OFF");

            /////////////////////////////////////////
            // DTMF_Star_OTP_Check_loopEnabled = false;  
            /////////////////////////////////////////

                        if (toggleState) {
                // Condition when toggleState is ON
                   DTMF_STAR_OTP_Check_loopEnabled = false;
                   DTMF_HASH_OTP_Check_loopEnabled = false;
               // Serial.println("Executing ON state actions...");
                // Add your specific actions here (e.g., activate a relay, start a task)
            } else {
                // Condition when toggleState is OFF
                  DTMF_STAR_OTP_Check_loopEnabled = false;
                   DTMF_HASH_OTP_Check_loopEnabled = false;
                //Serial.println("Executing OFF state actions...");
                // Add your specific actions here (e.g., deactivate a relay, stop a task)
            }

            lastToggleState = toggleState;  // Update last known state
        }

      


              //Serial.println(storedOTP );

           // Serial.print("Toggle Switch State:");
            //Serial.println(storedData.toggleSwitchState ? "Beep Mode" : "Full Features Mode");
            //Serial.println(toggleState);
            
/*
            EEPROM.get(0, storedData);
            Serial.print("Phone Number 1 ");
            Serial.println(phoneMessages[0].phoneNumber);
            Serial.println(phoneMessages[0].message);
////////////////////////////////////////////////////////////////////
            EEPROM.get(1, storedData);
            Serial.print("Phone Number 2 ");
            Serial.println(phoneMessages[1].phoneNumber);
            Serial.println(phoneMessages[1].message);
/////////////////////////////////////////////////////
            EEPROM.get(2, storedData);
            Serial.print("Phone Number 3 ");
            Serial.println(phoneMessages[2].phoneNumber);
            Serial.println(phoneMessages[2].message);
////////////////////////////////////////////////
            EEPROM.get(3, storedData);
            Serial.print("Phone Number 4 ");
            Serial.println(phoneMessages[3].phoneNumber);
            Serial.println(phoneMessages[3].message);
///////////////////////////////////////////////////////
            EEPROM.get(4, storedData);
            Serial.print("Phone Number 5 ");
            Serial.println(phoneMessages[4].phoneNumber);
            Serial.println(phoneMessages[4].message);


*/

//Serial.println(callerNumber);




                                                 if ( DTMF_2_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                Serial.print("smsContent_printing : ");
                                                                                                        Serial.println(smsContent);
                                                                                                        Serial.println(sended_otp);
                                                                                                        Serial.print("converted sms content : ");
                                                                                                        Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_2_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_2_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }

                                                              /////////////////////////////////////////////////////////////////////////

                                                                                    if ( DTMF_3_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                Serial.print("smsContent_printing : ");
                                                                                                        Serial.println(smsContent);
                                                                                                        Serial.println(sended_otp);
                                                                                                        Serial.print("converted sms content : ");
                                                                                                        Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_3_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_3_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }

                                              /////////////////////////////////////////////////////////////////////////////////////////////
                                                                  if ( DTMF_4_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                Serial.print("smsContent_printing : ");
                                                                                                        Serial.println(smsContent);
                                                                                                        Serial.println(sended_otp);
                                                                                                        Serial.print("converted sms content : ");
                                                                                                        Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_4_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_4_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    
                                                    ///////////////////////////////////////////////////////////////////////
                                                                                    if ( DTMF_5_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                Serial.print("smsContent_printing : ");
                                                                                                        Serial.println(smsContent);
                                                                                                        Serial.println(sended_otp);
                                                                                                        Serial.print("converted sms content : ");
                                                                                                        Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_5_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_5_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }
                                                          ///////////////////////////////////////////////////////////////////////////////////////////


                                                                          if ( DTMF_6_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                Serial.print("smsContent_printing : ");
                                                                                                        Serial.println(smsContent);
                                                                                                        Serial.println(sended_otp);
                                                                                                        Serial.print("converted sms content : ");
                                                                                                        Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_6_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_6_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }




                                            if ( DTMF_7_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                Serial.print("smsContent_printing : ");
                                                                                                        Serial.println(smsContent);
                                                                                                        Serial.println(sended_otp);
                                                                                                        Serial.print("converted sms content : ");
                                                                                                        Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_7_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_7_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      } 

                                           if ( DTMF_8_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                               // Serial.print("smsContent_printing : ");
                                                                                                       // Serial.println(smsContent);
                                                                                                      //  Serial.println(sended_otp);
                                                                                                       // Serial.print("converted sms content : ");
                                                                                                       // Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {          // Beap_Mode(); 

                                                                                                                                 SystemOutDoor_Controll = true;
                                                                                                                                 DTMF_9_OTP_Check_loopEnabled = false;

                                                                                                                                          EEPROM.get(0, storedData);
                                                                                                                                           String phoneNumber=(phoneMessages[0].phoneNumber);
                                                                                                                                           allowSystemOutDoorSMS = true;
                                                                                                                                           SystemOutDoor_execution_confirmation_SMS_Content(phoneNumber);
                                                                                                                                           allowSystemOutDoorSMS = false;
                                                                                                                                           
                                                                                                                    
                                                                                                                     }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_8_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                         // DTMF_8_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }
                                   if ( DTMF_9_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                               // Serial.print("smsContent_printing : ");
                                                                                                        //Serial.println(smsContent);
                                                                                                        //Serial.println(sended_otp);
                                                                                                        //Serial.print("converted sms content : ");
                                                                                                       // Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {          // Beap_Mode();          
                                                                                                                       EEPROM.get(0, storedData);
                                                                                                                       String phoneNumber=(phoneMessages[0].phoneNumber);
                                                                                                                               SystemSailent_Controll = true;

                                                                                                                                allowSystemSailentSMS = true;
                                                                                                                                SystemSailent_execution_confirmation_SMS_Content(phoneNumber);
                                                                                                                                allowSystemSailentSMS = false;

                                                                                                                                
                                                                                                                                
                                                                                                                    
                                                                                                                     }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_9_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                          sended_otp = generateOTP();
                                                                         // DTMF_9_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }

                              if ( DTMF_0_OTP_Check_loopEnabled) {
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                //Serial.print("smsContent_printing : ");
                                                                                                        //Serial.println(smsContent);
                                                                                                       // Serial.println(sended_otp);
                                                                                                        //Serial.print("converted sms content : ");
                                                                                                       // Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           Beap_Mode();           }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_0_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          DTMF_0_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      } 


                                   if ( DTMF_STAR_OTP_Check_loopEnabled) {                                                         // fullFeatures Condition execute loop
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                                //Serial.print("smsContent_printing : ");
                                                                                                       //Serial.println(smsContent);
                                                                                                        //Serial.println(sended_otp);
                                                                                                        //Serial.print("converted sms content : ");
                                                                                                       // Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {           //Beap_Mode();          
                                                                                                                        storedData.toggleSwitchState = 0;                         // Store 0   fullfeatures mode
                                                                                                                        EEPROM.put(0, storedData);               
                                                                                                                        EEPROM.commit();
                                                                                                                        //Serial2.println("ATH"); // Hang up the call
                                                                                                                     EEPROM.get(0, storedData);
                                                                                                                     String phoneNumber=(phoneMessages[0].phoneNumber);
                                                                                                                     

                                                                                                                      allowFullFeaturesSMS = true;
                                                                                                                        Fullfeatures_execution_confirmation_SMS_Content(phoneNumber);
                                                                                                                        allowFullFeaturesSMS = false;
                                                                                                                    
                                                                                                                    
                                                                                                                     }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_STAR_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          //DTMF_STAR_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }

                                     if ( DTMF_HASH_OTP_Check_loopEnabled) {                                                                  // BeapMode Condition Execution
                                                                            //runFiveMinuteLoop();  // Run the loop when enabled
                                                                              //Serial.println("loopEnabled...");
                                                                                               // Serial.print("smsContent_printing : ");
                                                                                                       // Serial.println(smsContent);
                                                                                                       // Serial.println(sended_otp);
                                                                                                       // Serial.print("converted sms content : ");
                                                                                                        //Serial.println(convertedSMScontent);
                                                                                                        if(convertedSMScontent == sended_otp)
                                                                                                                    {          // Beap_Mode();          
                                                                                                                    
                                                                                                                      storedData.toggleSwitchState = 1;                             // Store 1  beap mode
                                                                                                                      EEPROM.put(0, storedData);               
                                                                                                                      EEPROM.commit();
                                                                                                                      EEPROM.get(0, storedData);
                                                                                                                      String phoneNumber=(phoneMessages[0].phoneNumber);
                                                                                                                      allowBeapModeSMS = true;
                                                                                                                      BeapMode_execution_confirmation_SMS_Content(phoneNumber);
                                                                                                                       allowBeapModeSMS = false;


                                                                                                                     }

                                                                                }

                                                                             // Auto-disable after 5 minutes
                                                                      
                                                                      if ( DTMF_HASH_OTP_Check_loopEnabled && millis() - startTime > duration) { 
                                                                         // disableLoop();
                                                                         sended_otp = generateOTP();
                                                                          //DTMF_HASH_OTP_Check_loopEnabled = false;
                                                                          Serial.println(sended_otp);
                                                                      }                                     

//////////////////////////////////////////////////////////////////////// sensor event with calling secquence ////////////////////////////////////////////////////////////////////////////////////////

                                                                callSequence_1(calling_secquence_sensor_1);
                                                                callSequence_2(calling_secquence_sensor_2);
                                                                callSequence_3(calling_secquence_sensor_3);
                                                                callSequence_4(calling_secquence_sensor_4);
                                                                callSequence_5(calling_secquence_sensor_5);
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                                                                           Send_Frist_SMS_content_To_Registered_Number();  
                                                                                   BeapNeeded();
                    
                                                                        SystemSailent();
                                                                            SystemOutDoor(); 
                                                                                  continious_Sound ();


                                                        

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                //Serial.println("loop continue....");
                //Serial.println(sended_otp);
            
            }

          }
//****************************************************(________Sensors Present State_________)******************************************************//
 /*      
       void receiveData_From_Sensor_LowLevel_detection() {
  if (!receiveData_From_Sensor_LowLevel_detection_Control) return;  // Skip function if disabled

  // Read current states of input pins
  int currentState1 = digitalRead(inputPin1);
  int currentState2 = digitalRead(inputPin2);
  int currentState3 = digitalRead(inputPin3);
  int currentState4 = digitalRead(inputPin4);
  int currentState5 = digitalRead(inputPin5);

  // Check if inputPin1 is LOW
  if (currentState1 == HIGH) {
    Serial.println("Input 1 is LOW this is from low lwvel detection");
    calling_secquence_sensor_1 = true;
    continious_Sound_Enable = true;
    //sendFirstMessageToFiveNumbers();  // Send SMS to 5 numbers using 0th message
  }

  // Check if inputPin2 is LOW
  if (currentState2 == HIGH) {
    Serial.println("Input 2 is LOW this is from low level detection");
    calling_secquence_sensor_2 = true;  // Set flag for sensor 2
    continious_Sound_Enable = true;
  }

  // Check if inputPin3 is LOW
  if (currentState3 == HIGH) {
    Serial.println("Input 3 is LOW this is from low level detection ");
    calling_secquence_sensor_3 = true;  // Set flag for sensor 3
    continious_Sound_Enable = true;
  }

  // Check if inputPin4 is LOW
  if (currentState4 == HIGH) {
    Serial.println("Input 4 is LOW this is from low level detection");
    calling_secquence_sensor_4 = true;  // Set flag for sensor 4
    continious_Sound_Enable = true;
  }

  // Check if inputPin5 is LOW
  if (currentState5 == HIGH) {
    Serial.println("Input 5 is LOW this is from low level detection ");
    calling_secquence_sensor_5 = true;  // Set flag for sensor 5
    continious_Sound_Enable = true;
  }
}
*/
////////////////////////////////////////////////////////////////////////////////////////////////////// 15ms checking loop///////////////////////////////////
void receiveData_From_Sensor_LowLevel_detection() {
  if (!receiveData_From_Sensor_LowLevel_detection_Control) return;  // Skip function if disabled

  unsigned long startTime;

  // Check inputPin1
  if (digitalRead(inputPin1) == HIGH) {
    startTime = millis();
    while (digitalRead(inputPin1) == HIGH) {
      if (millis() - startTime >= 150) {
        Serial.println("Input 1 is LOW this is from low level detection");
        calling_secquence_sensor_1 = true;
        continious_Sound_Enable = true;
        break;
      }
    }
  }

  // Check inputPin2
  if (digitalRead(inputPin2) == HIGH) {
    startTime = millis();
    while (digitalRead(inputPin2) == HIGH) {
      if (millis() - startTime >= 150) {
        Serial.println("Input 2 is LOW this is from low level detection");
        calling_secquence_sensor_2 = true;
        continious_Sound_Enable = true;
        break;
      }
    }
  }

  // Check inputPin3
  if (digitalRead(inputPin3) == HIGH) {
    startTime = millis();
    while (digitalRead(inputPin3) == HIGH) {
      if (millis() - startTime >= 150) {
        Serial.println("Input 3 is LOW this is from low level detection");
        calling_secquence_sensor_3 = true;
        continious_Sound_Enable = true;
        break;
      }
    }
  }

  // Check inputPin4
  if (digitalRead(inputPin4) == HIGH) {
    startTime = millis();
    while (digitalRead(inputPin4) == HIGH) {
      if (millis() - startTime >= 150) {
        Serial.println("Input 4 is LOW this is from low level detection");
        calling_secquence_sensor_4 = true;
        continious_Sound_Enable = true;
        break;
      }
    }
  }

  // Check inputPin5
  if (digitalRead(inputPin5) == HIGH) {
    startTime = millis();
    while (digitalRead(inputPin5) == HIGH) {
      if (millis() - startTime >= 150) {
        Serial.println("Input 5 is LOW this is from low level detection");
        calling_secquence_sensor_5 = true;
        continious_Sound_Enable = true;
        break;
      }
    }
  }
}
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

 void receiveData_From_Sensor_Change_detection_for_Beap_Sound() {
  if (!receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control) return;               // Skip function if disabled

//Serial.println("ReciveData Function");
          int currentState1 = digitalRead(inputPin1);
          int currentState2 = digitalRead(inputPin2);
          int currentState3 = digitalRead(inputPin3);
          int currentState4 = digitalRead(inputPin4);
          int currentState5 = digitalRead(inputPin5);

          if (currentState1 != previousState1) {
            Serial.println(currentState1 == LOW ? "Input 1 is LOW" : "Input 1 is HIGH");
            previousState1 = currentState1;
                          // Sensor 1

            // calling_secquence_sensor_1 = true;
            Serial.println ("Beap....Beap...Beap");
            //SystemSailent_Controll = true;
                                 
                                         beepEnabled = true;
                                        vTaskDelay(500/ portTICK_PERIOD_MS);

                                        beepEnabled = false;
           


          }

          if (currentState2 != previousState2) {
            Serial.println(currentState2 == LOW ? "Input 2 is LOW" : "Input 2 is HIGH");
            previousState2 = currentState2;
                                      // sensor 2
                                      //calling_secquence_sensor_2 = true;
                                      Serial.println ("Beap2...");
                                     // SystemSailent_Controll = true;
                                                                             beepEnabled = true;
                                        vTaskDelay(500/ portTICK_PERIOD_MS);

                                        beepEnabled = false;
                                      

          }

          if (currentState3 != previousState3) {
            Serial.println(currentState3 == LOW ? "Input 3 is LOW" : "Input 3 is HIGH");
            previousState3 = currentState3;
                                        // sensor 3
                                       // calling_secquence_sensor_3 = true;
                                       //Serial.println ("Beap");
                                       Serial.println ("Beap3......");
                                       //SystemSailent_Controll = true;
                                        beepEnabled = true;
                                        vTaskDelay(500/ portTICK_PERIOD_MS);

                                        beepEnabled = false;

          }

          if (currentState4 != previousState4) {
            Serial.println(currentState4 == LOW ? "Input 4 is LOW" : "Input 4 is HIGH");
            previousState4 = currentState4;
                                          // sensor 4
                                         // calling_secquence_sensor_4 = true;
                                         Serial.println ("Beap4.....");
                                         //SystemSailent_Controll = true;
                                                                                 beepEnabled = true;
                                        vTaskDelay(500/ portTICK_PERIOD_MS);

                                        beepEnabled = false;
          }

          if (currentState5 != previousState5) {
            Serial.println(currentState5 == LOW ? "Input 5 is LOW" : "Input 5 is HIGH");
            previousState5 = currentState5;
                                            // sensor 5
                                           // calling_secquence_sensor_5 = true;
                                           Serial.println ("Beap5.....");
                                           //SystemSailent_Controll = true;
                                                                                    beepEnabled = true;
                                        vTaskDelay(500/ portTICK_PERIOD_MS);

                                        beepEnabled = false;
          }
            // EEPROM.get(0, storedData);
            // Serial.print("Phone Number ");
            // Serial.println(phoneMessages[0].phoneNumber);
              // Serial.println(phoneMessages[0].message);



        }

       
       
       
       /*
        void receiveData() {
          if (!receiveDataEnabled) return;  // Skip function if disabled
          //Serial.println("ReciveData Function");
          int currentState1 = digitalRead(inputPin1);
          int currentState2 = digitalRead(inputPin2);
          int currentState3 = digitalRead(inputPin3);
          int currentState4 = digitalRead(inputPin4);
          int currentState5 = digitalRead(inputPin5);

          if (currentState1 != previousState1) {
            Serial.println(currentState1 == LOW ? "Input 1 is LOW" : "Input 1 is HIGH");
            previousState1 = currentState1;
                          // Sensor 1

             calling_secquence_sensor_1 = true;


          }

          if (currentState2 != previousState2) {
            Serial.println(currentState2 == LOW ? "Input 2 is LOW" : "Input 2 is HIGH");
            previousState2 = currentState2;
                                      // sensor 2
                                      calling_secquence_sensor_2 = true;

          }

          if (currentState3 != previousState3) {
            Serial.println(currentState3 == LOW ? "Input 3 is LOW" : "Input 3 is HIGH");
            previousState3 = currentState3;
                                        // sensor 3
                                        calling_secquence_sensor_3 = true;
          }

          if (currentState4 != previousState4) {
            Serial.println(currentState4 == LOW ? "Input 4 is LOW" : "Input 4 is HIGH");
            previousState4 = currentState4;
                                          // sensor 4
                                          calling_secquence_sensor_4 = true;
          }

          if (currentState5 != previousState5) {
            Serial.println(currentState5 == LOW ? "Input 5 is LOW" : "Input 5 is HIGH");
            previousState5 = currentState5;
                                            // sensor 5
                                            calling_secquence_sensor_5 = true;
          }
            // EEPROM.get(0, storedData);
            // Serial.print("Phone Number ");
            // Serial.println(phoneMessages[0].phoneNumber);
              // Serial.println(phoneMessages[0].message);



        }
          */

        //*************************************************************(______________Report Generate___________)*****************************************************//

        String generateReport() {

          int currentState1 = digitalRead(inputPin1);
          int currentState2 = digitalRead(inputPin2);
          int currentState3 = digitalRead(inputPin3);
          int currentState4 = digitalRead(inputPin4);
          int currentState5 = digitalRead(inputPin5);


          String report = "Input States:\n";
          report += "Input 1: " + String(digitalRead(inputPin1) == LOW ? "LOW" : "HIGH") + "\n";
          report += "Input 2: " + String(digitalRead(inputPin2) == LOW ? "LOW" : "HIGH") + "\n";
          report += "Input 3: " + String(digitalRead(inputPin3) == LOW ? "LOW" : "HIGH") + "\n";
          report += "Input 4: " + String(digitalRead(inputPin4) == LOW ? "LOW" : "HIGH") + "\n";
          report += "Input 5: " + String(digitalRead(inputPin5) == LOW ? "LOW" : "HIGH") + "\n";
          return report;
        }
        //*************************************************************************(____________SMS function______________________)*********************************************************************//




                                                              void updateSensorMode() {
                                                                if (!sensorModeControlEnabled) return;  // Skip if control is disabled

                                                                if (storedData.toggleSwitchState) {  
                                                                  // Beep Mode
                                                                  receiveData_From_Sensor_LowLevel_detection_Control = false;
                                                                  receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = true;
                                                                  //Serial.println("Beep Mode Activated!");
                                                                } else { 

                                                                  // Full Feature Mode
                                                                  receiveData_From_Sensor_LowLevel_detection_Control = true;
                                                                  receiveData_From_Sensor_Change_detection_for_Beap_Sound_Control = false;
                                                                  //Serial.println("Full Feature Mode Activated!");

                                                                }
                                                              }





