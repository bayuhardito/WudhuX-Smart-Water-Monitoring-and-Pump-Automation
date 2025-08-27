#define BLYNK_PRINT Serial
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

// Token dan WiFi
char auth[] = "d5tjYocXhkPIMZ8waj0GfCzSJdsEyWJP";
char ssid[] = "POCO X3 NFC";
char pass[] = "adirahmad";

// Pin setup
const int irSensorPin = 4;   // D2
const int relayPin = 2;      // D4

// Variabel logika
int counter = 0;
bool autoMode = true;
bool isTimerRunning = false;
unsigned long timerStart = 0;
const unsigned long timerDuration = 10000;  // 10 detik
int lastSensorState = HIGH;

BlynkTimer timer;

// Kirim status sensor ke Blynk
void kirimJarakKeBlynk() {
  int sensorState = digitalRead(irSensorPin);
  bool objectDetected = (sensorState == LOW);
  Blynk.virtualWrite(V0, objectDetected ? 1 : 0);
}

// Kirim data ke database lokal
void kirimDataKeServer(int sensorStatus, String mode, int hitung) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;  // Tambahkan ini
    HTTPClient http;
    String url = "http://192.168.159.206:8080/wudhu_x/simpan.php?status_sensor=" + String(sensorStatus) +
             "&mode=" + mode + "&counter=" + String(hitung);

    http.begin(client, url); // Gunakan versi baru dengan WiFiClient
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      Serial.println("Server Response: " + payload);
    } else {
      Serial.println("Gagal menghubungi server. Kode: " + String(httpCode));
    }
    http.end();
  }
}


// V3: Reset counter dari Blynk
BLYNK_WRITE(V3) {
  int val = param.asInt();
  if (val == 1) {
    counter = 0;
    Blynk.virtualWrite(V2, counter);
    Serial.println("Counter di-reset.");
  }
}

// V7: Mode Otomatis/Manual
BLYNK_WRITE(V7) {
  autoMode = param.asInt();
  Serial.println(autoMode ? "Mode: Otomatis" : "Mode: Manual");
}

void setup() {
  Serial.begin(9600);
  pinMode(irSensorPin, INPUT);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, HIGH); // Matikan relay

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung!");

  Blynk.config(auth, "blynk.my.id", 8182);
  Blynk.connect();

  timer.setInterval(1000L, kirimJarakKeBlynk);
}

void loop() {
  Blynk.run();
  timer.run();

  int sensorState = digitalRead(irSensorPin);
  bool objectDetected = (sensorState == LOW);

  if (autoMode) {
    if (objectDetected && lastSensorState == HIGH && !isTimerRunning) {
      isTimerRunning = true;
      timerStart = millis();
      digitalWrite(relayPin, LOW); // Relay ON
      counter++;
      Blynk.virtualWrite(V2, counter);
      Serial.println("Objek terdeteksi - Timer mulai - Relay ON");

      // Kirim ke database
      kirimDataKeServer(1, "otomatis", counter);
    }

    if (isTimerRunning) {
      unsigned long elapsed = millis() - timerStart;
      if (elapsed < timerDuration) {
        int remainingTime = (timerDuration - elapsed) / 1000;
        Blynk.virtualWrite(V4, remainingTime);
      } else {
        digitalWrite(relayPin, HIGH); // Relay OFF
        Blynk.virtualWrite(V4, 0);
        isTimerRunning = false;
        Serial.println("Timer selesai - Relay OFF");
      }
    }
  } else {
    digitalWrite(relayPin, HIGH); // Matikan relay jika mode manual
    isTimerRunning = false;
    Blynk.virtualWrite(V4, 0);
  }

  lastSensorState = sensorState;
  delay(50); // debouncing
}
