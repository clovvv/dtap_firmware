#include <SPI.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include "time.h" // Required for the internet clock

// --- Initialize Components ---
TFT_eSPI tft = TFT_eSPI(); 
const int ledPin = D6;
const int fsrPin = A0; 

// --- Wi-Fi Definitions ---
const char* ssid = "Kta"; 
const char* password = "kkkkkkkk"; 

// --- Time (NTP) Definitions ---
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 10800;      // CHANGE THIS to your timezone offset in seconds (e.g., -18000 for EST)
const int   daylightOffset_sec = 0; // 3600 if daylight savings is active

// --- Custom Colors for UI ---
#define BG_COLOR       0x0825  // Very Dark Blue/Grey
#define WIDGET_BG      0x10A6  // Slightly lighter widget background
#define ACCENT_COLOR   0x05D9  // Bright Cyan
#define WARNING_COLOR  0xFD00  // Orange/Yellow for traffic
#define EVENT_COLOR    0xB21F  // Vibrant Purple for special events

// --- Dummy Data Variables (Replace with real API data later) ---
int currentTemp = 12; 
String weatherCondition = "Partly Cloudy";
String trafficStatus = "Westbound Traffic Clear.\nNormal speeds expected.";

bool showEventWidget = true; // Change to false to hide the event widget
String eventStatus = "Meteor Shower:\nPeak visibility at 2 AM.\nLook near Orion.";
bool lastEventState = !showEventWidget; // Force a draw on the very first loop


void setup() {
  Serial.begin(115200);
  delay(2000);

  // --- Screen Bootup ---
  tft.init();
  tft.setRotation(1); // Landscape
  tft.fillScreen(BG_COLOR);

  tft.setTextColor(TFT_WHITE, BG_COLOR);
  tft.setTextFont(4); 
  tft.setCursor(10, 10);
  tft.println("Starting System...");
  tft.setCursor(10, 40);
  tft.print("Connecting to: ");
  tft.println(ssid);

  // --- Wi-Fi Connection ---
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(500);
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);
  
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 60) {
    delay(500);
    tft.print(".");
    wifiAttempts++;
  }

  if (WiFi.status() != WL_CONNECTED) {
    tft.fillScreen(BG_COLOR);
    tft.setCursor(10, 20);
    tft.setTextColor(TFT_RED, BG_COLOR);
    tft.println("Wi-Fi Failed.");
    tft.println("Auto-Rebooting...");
    delay(2000);
    ESP.restart();
  }

  // --- Initialize Internet Clock (NTP) ---
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // --- Draw Static UI Frame ---
  tft.fillScreen(BG_COLOR);
  
  // Top Header Line
  tft.drawLine(10, 45, 470, 45, ACCENT_COLOR);
  
  // Title
  tft.setTextColor(ACCENT_COLOR, BG_COLOR);
  tft.setTextFont(4);
  tft.drawString("SMART HUB", 10, 15);

  // Draw Weather Widget Background (Rounded Rectangle)
  tft.fillRoundRect(10, 60, 220, 240, 15, WIDGET_BG);
  
  // Draw Traffic Widget Background
  tft.fillRoundRect(240, 60, 230, 240, 15, WIDGET_BG);
  
  // Static Traffic Labels
  tft.setTextColor(WARNING_COLOR, WIDGET_BG);
  tft.setTextFont(4);
  tft.drawString("TRAFFIC", 255, 75);
  tft.setTextColor(TFT_WHITE, WIDGET_BG);
  tft.setTextFont(2);
  tft.setCursor(255, 110);
  printAlignedMultiLine(trafficStatus, 255, 110, 20);

  pinMode(ledPin, OUTPUT);
}

void loop() {
  static unsigned long lastTimeUpdate = 0;
  static unsigned long lastToggleTime = 0;
  
  // 1. SIMULATION: Toggle the event widget on and off every 10 seconds
  if (millis() - lastToggleTime > 10000) {
    showEventWidget = !showEventWidget; // Flip the boolean
    lastToggleTime = millis();
  }

  // 2. THE STATE CHECKER: Did the layout variable change?
  if (showEventWidget != lastEventState) {
    drawRightPanel(showEventWidget);
    lastEventState = showEventWidget; // Update the memory so it doesn't draw again
  }
  
  // Update the UI every 1 second
  if (millis() - lastTimeUpdate > 1000) {
    updateClock();
    updateWeatherUI(currentTemp, weatherCondition);
    lastTimeUpdate = millis();
  }


  int val = analogRead(fsrPin);
  if (val < 100) {
    digitalWrite(ledPin, LOW);
  } else {
    digitalWrite(ledPin, HIGH);
  }
}

String getStatus(int val) {
  if (val < 100) {
    digitalWrite(ledPin, LOW);
    return "No Pressure                ";
  };
  if (val < 1000) {
    digitalWrite(ledPin, HIGH);
    return "Light Touch             ";
  };
  if (val < 2500) {
    digitalWrite(ledPin, HIGH);
    return "Medium Squeeze            ";
  };
  digitalWrite(ledPin, HIGH);
  return "Hard Squeeze             ";
}


// --- Helper Functions for UI ---
void drawRightPanel(bool hasEvent) {
  // FIRST: Erase the entire right side of the screen back to the background color
  tft.fillRect(240, 60, 230, 240, BG_COLOR); 

  if (hasEvent) {
    // Draw SPLIT Traffic Widget (Top Half)
    tft.fillRoundRect(240, 60, 230, 115, 15, WIDGET_BG);
    tft.setTextColor(WARNING_COLOR, WIDGET_BG);
    tft.setTextFont(4);
    tft.drawString("TRAFFIC", 255, 70);
    tft.setTextColor(TFT_WHITE, WIDGET_BG);
    tft.setTextFont(2);
    printAlignedMultiLine(trafficStatus, 255, 100, 20);

    // Draw SPLIT Event Widget (Bottom Half)
    tft.fillRoundRect(240, 185, 230, 115, 15, WIDGET_BG);
    tft.setTextColor(EVENT_COLOR, WIDGET_BG); 
    tft.setTextFont(4);
    tft.drawString("EVENT", 255, 195);
    tft.setTextColor(TFT_WHITE, WIDGET_BG);
    tft.setTextFont(2);
    printAlignedMultiLine(eventStatus, 255, 225, 20);
    
  } else {
    // Draw FULL Traffic Widget
    tft.fillRoundRect(240, 60, 230, 240, 15, WIDGET_BG);
    tft.setTextColor(WARNING_COLOR, WIDGET_BG);
    tft.setTextFont(4);
    tft.drawString("TRAFFIC", 255, 75);
    tft.setTextColor(TFT_WHITE, WIDGET_BG);
    tft.setTextFont(2);
    printAlignedMultiLine(trafficStatus, 255, 110, 20);
  }
}


void updateClock() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    return; // Do nothing if time hasn't synced yet
  }

  // Format time as HH:MM
  char timeStringBuff[6]; 
  strftime(timeStringBuff, sizeof(timeStringBuff), "%H:%M", &timeinfo);

  // Draw Clock at Top Right
  tft.setTextColor(TFT_WHITE, BG_COLOR);
  tft.setTextFont(4);
  tft.setTextPadding(100); // Wipe background cleanly
  tft.drawString(timeStringBuff, 400, 15);
  tft.setTextPadding(0); // Reset padding
}

void updateWeatherUI(int temp, String condition) {
  // Center coordinates for our Temperature Gauge inside its widget
  int cx = 120;
  int cy = 160;
  int radius = 65;
  int thickness = 10;
  
  // 1. Draw the Smooth Background Track (Grey)
  tft.drawSmoothArc(cx, cy, radius, radius - thickness, 30, 330, TFT_DARKGREY, WIDGET_BG, true);
  
  // 2. Map the temperature to an angle (e.g., 0 to 40 degrees Celsius maps to arc length)
  // Clamp temp between 0 and 40 for the visual gauge
  int clampedTemp = temp;
  if(clampedTemp < 0) clampedTemp = 0;
  if(clampedTemp > 40) clampedTemp = 40;
  
  int tempAngle = map(clampedTemp, 0, 40, 210, 510); // 210 start, 510 end (330 + 180)
  if (tempAngle > 360) tempAngle -= 360; // Normalize angle
  tempAngle = 360 - tempAngle;

  // 3. Draw the Smooth Active Temp Arc (Cyan)
  tft.drawSmoothArc(cx, cy, radius, radius - thickness, 30, tempAngle, ACCENT_COLOR, WIDGET_BG, true);

  // 4. Draw the Temperature Number in the center
  tft.setTextColor(TFT_WHITE, WIDGET_BG);
  tft.setTextFont(6);
  // Center the text manually by adjusting coordinates
  tft.setTextPadding(50);
  tft.drawNumber(temp, cx - 25, cy - 20);
  
  // Add the degree symbol "C"
  tft.setTextFont(2);
  tft.setTextPadding(0); // Ensure long text wipes properly
  tft.drawString("C", cx + 30, cy - 20);

  // 5. Draw the weather condition text below the arc
  tft.setTextFont(2);
  tft.setTextColor(TFT_LIGHTGREY, WIDGET_BG);
  tft.setTextPadding(100); // Ensure long text wipes properly
  tft.drawCentreString(condition, cx, cy + 80, 2);
  tft.setTextPadding(0);
}

void printAlignedMultiLine(String text, int startX, int startY, int lineSpacing) {
  int currentY = startY;
  int startIndex = 0;
  int newlineIndex = text.indexOf('\n');
  
  // Loop through the string and find every line break
  while (newlineIndex != -1) {
    tft.setCursor(startX, currentY);
    tft.print(text.substring(startIndex, newlineIndex)); // Print up to the break
    
    currentY += lineSpacing; // Move down for the next line
    startIndex = newlineIndex + 1; // Skip the '\n' character
    newlineIndex = text.indexOf('\n', startIndex); // Look for the next break
  }
  
  // Print the final line (or the only line if there were no breaks)
  tft.setCursor(startX, currentY);
  tft.print(text.substring(startIndex));
}