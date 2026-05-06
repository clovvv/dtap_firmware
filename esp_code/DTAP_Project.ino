#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h> 
// Download this library
#include "DFRobot_RGBLCD1602.h"

// Initialize LCD: 16 chars, 2 lines.
DFRobot_RGBLCD1602 lcd(0x60, 16, 2); 


const char* ssid = "Kta"; 
const char* password = "kkkkkkkk"; 

WebServer server(80); 
const int fsrPin = A0; 


void handleRoot() {
  int fsrReading = analogRead(fsrPin); 
  String pressureState = "No pressure"; 
  
  if (fsrReading >= 100 && fsrReading < 1000) pressureState = "Light touch"; 
  else if (fsrReading >= 1000 && fsrReading < 2500) pressureState = "Medium squeeze";
  else if (fsrReading >= 2500) pressureState = "Hard squeeze"; 

  // Update LCD whenever the webpage is requested
  updateLCD(fsrReading, pressureState);

  String html = "<!DOCTYPE html><html><head>";
  html += "<meta http-equiv=\"refresh\" content=\"1\">";
  html += "<style>body { font-family: Arial, sans-serif; text-align: center; margin-top: 50px; }</style>"; 
  html += "</head><body>";
  html += "<h1>ESP32 Force Sensor</h1>";
  html += "<p style='font-size: 24px;'>Raw Value: <b>" + String(fsrReading) + "</b></p>"; 
  html += "<p style='font-size: 24px;'>Status: <span style='color: blue;'><b>" + pressureState + "</b></span></p>"; 
  html += "</body></html>";
  server.send(200, "text/html", html); 
}

// New helper function to keep the code clean
void updateLCD(int val, String state) {
  lcd.setCursor(4, 0);
  lcd.print("Val: ");
  lcd.print(val);
  lcd.print("    ");
  lcd.setCursor(1, 1);
  lcd.print(state);
  lcd.print("    ");
}

void setup() {
  Serial.begin(115200);

  Serial.println("Initiating");
  
  // LCD Setup
  lcd.init(); 
  lcd.setPWM(lcd.REG_ONLY, 200);
  lcd.print("Connecting...");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); 
  
  // Show IP on LCD so you don't need the Serial Monitor!
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("WiFi Connected");
  lcd.print("       ");
  lcd.setCursor(0,1);
  lcd.print(WiFi.localIP());
  lcd.print("       ");
  delay(3000); 

  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  server.handleClient(); 
  
  // Update LCD even if web page isn't open
  int currentReading = analogRead(fsrPin);
  String currentState = "No pressure";
  if (currentReading >= 100 && currentReading < 1000) currentState = "Light touch";
  else if (currentReading >= 1000 && currentReading < 2500) currentState = "Medium squeeze";
  else if (currentReading >= 2500) currentState = "Hard squeeze";
  
  updateLCD(currentReading, currentState);
  delay(200); // Slight delay for LCD stability
}