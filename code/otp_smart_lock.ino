#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>

// WiFi credentials
#define WIFI_SSID     "Device name"
#define WIFI_PASSWORD "wifi_password"

// Gmail SMTP settings
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465

// Gmail + App Password
String senderEmail    = "sender@gmail.com";  // ✅ FIXED
String senderPassword = "sender_app_password"; // ✅ FIXED
String recipientEmail = "recipient@gmail.com";

WiFiClientSecure client;

// OTP system variables
unsigned long otpStartTime = 0;
bool otpActive = false;
String currentOTP = "";

void setup() {
  Serial.begin(9600);
  delay(2000);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Connecting to WiFi...");
  int retry = 0;

  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ ESP Connected to WiFi");
  } else {
    Serial.println("\n⚠️ WiFi Not Connected (Offline Mode Enabled)");
  }

  client.setInsecure(); // Skip SSL verification
}

void loop() {

  // Handle Serial Input
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    // 🔹 Request NEW OTP
    if (cmd == "NEW_OTP") {
      int otp = random(1000, 9999);
      currentOTP = String(otp);

      Serial.println("Generating OTP...");

      // Try sending email if WiFi is available
      if (WiFi.status() == WL_CONNECTED && sendEmail(currentOTP)) {
        Serial.println("OTP_SENT");
      } else {
        Serial.println("NO_NETWORK - Use default after timeout");
      }

      otpStartTime = millis();
      otpActive = true;
    }

    // 🔹 User entered password/OTP
    else {
      if (otpActive) {

        // ✅ Correct OTP
        if (cmd == currentOTP) {
          Serial.println("ACCESS_GRANTED (OTP)");
          otpActive = false;
        }

        // ✅ Default password after 60 sec
        else if (cmd == "1357" && millis() - otpStartTime > 60000) {
          Serial.println("ACCESS_GRANTED (DEFAULT)");
          otpActive = false;
        }

        // ❌ Wrong input
        else {
          Serial.println("WRONG_PASSWORD");
        }
      } else {
        Serial.println("NO_ACTIVE_OTP");
      }
    }
  }

  // ⏱ Timeout handling
  if (otpActive && millis() - otpStartTime > 60000) {
    Serial.println("⏰ TIMEOUT: You can now use default password (1357)");
    otpActive = false;
  }
}

// 📧 Email Sending Function
bool sendEmail(String otp) {

  if (!client.connect(SMTP_HOST, SMTP_PORT)) {
    Serial.println("❌ SMTP connection failed");
    return false;
  }

  client.println("EHLO esp8266");
  delay(100);

  client.println("AUTH LOGIN");
  delay(100);

  client.println(encodeBase64(senderEmail));
  delay(100);

  client.println(encodeBase64(senderPassword));
  delay(100);

  client.println("MAIL FROM: <" + senderEmail + ">");
  delay(100);

  client.println("RCPT TO: <" + recipientEmail + ">");
  delay(100);

  client.println("DATA");
  delay(100);

  client.println("Subject: Your OTP Code");
  client.println("From: ESP LOCK <" + senderEmail + ">");
  client.println("To: <" + recipientEmail + ">");
  client.println("");

  client.println("Your One-Time Password (OTP) is: " + otp);
  client.println("Valid for 60 seconds.");
  client.println(".");
  delay(100);

  client.println("QUIT");

  Serial.println("✅ Email Sent");
  return true;
}

// 🔐 Base64 Encoding
String encodeBase64(String input) {
  String encoded = "";
  static const char PROGMEM base64Chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

  int val = 0, valb = -6;

  for (uint8_t c : input) {
    val = (val << 8) + c;
    valb += 8;

    while (valb >= 0) {
      encoded += (char)pgm_read_byte(&base64Chars[(val >> valb) & 0x3F]);
      valb -= 6;
    }
  }

  if (valb > -6) {
    encoded += (char)pgm_read_byte(&base64Chars[((val << 8) >> (valb + 8)) & 0x3F]);
  }

  while (encoded.length() % 4) {
    encoded += '=';
  }

  return encoded;
}