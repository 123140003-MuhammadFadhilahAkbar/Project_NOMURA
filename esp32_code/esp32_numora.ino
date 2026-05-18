/**
 * ════════════════════════════════════════════════════════════════
 *  NUMORA – ESP32 MQTT Client
 *  Program Kreativitas Kewirausahaan Mahasiswa (PKKM)
 *  Fakultas Teknologi Industri – Institut Teknologi Sumatera
 *  2026
 * ════════════════════════════════════════════════════════════════
 *
 *  Hardware:
 *    - ESP32 DevKit V1
 *    - Sensor Warna    : TCS34725 (I2C: SDA=21, SCL=22)
 *    - Modul Audio     : DFPlayer Mini (TX2=17, RX2=16)
 *    - LED RGB         : Pin 25 (R), 26 (G), 27 (B)
 *    - Tombol Input    : Pin 34
 *
 *  Library (install via Arduino IDE Library Manager):
 *    - PubSubClient       by Nick O'Leary
 *    - Adafruit TCS34725  by Adafruit
 *    - DFRobotDFPlayerMini by DFRobot
 *    - ArduinoJson        by Benoit Blanchon
 *    - WiFiClientSecure   (bawaan ESP32)
 * ════════════════════════════════════════════════════════════════
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_TCS34725.h>
#include <DFRobotDFPlayerMini.h>
#include <ArduinoJson.h>
#include <HardwareSerial.h>

// ════════════════════════════════════════════════════════════════
//  ⚠️  KONFIGURASI — GANTI SESUAI MILIKMU
// ════════════════════════════════════════════════════════════════
#define WIFI_SSID       "NAMA_WIFI_KAMU"
#define WIFI_PASSWORD   "PASSWORD_WIFI_KAMU"

// Broker MQTT
// Gunakan "broker.hivemq.com" untuk testing publik (tanpa auth)
// Atau host HiveMQ Cloud kamu: "xxxx.s2.eu.hivemq.cloud"
#define MQTT_HOST       "broker.hivemq.com"
#define MQTT_PORT       8883          // TLS (gunakan WiFiClientSecure)
#define MQTT_USERNAME   ""            // Kosongkan jika broker publik
#define MQTT_PASSWORD   ""            // Kosongkan jika broker publik
#define MQTT_CLIENT_ID  "numora-esp32-01"

// ════════════════════════════════════════════════════════════════
//  TOPIC MQTT
// ════════════════════════════════════════════════════════════════
#define T_SENSOR        "numora/sensor"
#define T_STATS         "numora/stats"
#define T_RIWAYAT       "numora/riwayat"
#define T_STATUS        "numora/status"
#define T_MODE          "numora/config/mode"
#define T_CMD_AUDIO     "numora/cmd/audio"
#define T_CMD_LED       "numora/cmd/led"
#define T_CMD_RESTART   "numora/cmd/restart"
#define T_CMD_PING      "numora/cmd/ping"

// ════════════════════════════════════════════════════════════════
//  PIN DEFINITIONS
// ════════════════════════════════════════════════════════════════
#define PIN_LED_R       25
#define PIN_LED_G       26
#define PIN_LED_B       27
#define PIN_BUTTON      34
#define PIN_DF_RX       16
#define PIN_DF_TX       17

// ════════════════════════════════════════════════════════════════
//  OBJECTS
// ════════════════════════════════════════════════════════════════
WiFiClientSecure  secureClient;
PubSubClient      mqttClient(secureClient);
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_50MS, TCS34725_GAIN_4X);
HardwareSerial    dfSerial(2);
DFRobotDFPlayerMini dfPlayer;

// ════════════════════════════════════════════════════════════════
//  STATE
// ════════════════════════════════════════════════════════════════
String  currentMode   = "belajar";
int     totalPercobaan = 0;
int     totalBenar    = 0;
int     totalSalah    = 0;
int     volume        = 20;         // 0-30 (DFPlayer)
bool    audioEnabled  = true;
bool    ledEnabled    = true;

unsigned long lastPublish    = 0;
unsigned long lastReconnect  = 0;
const long    PUBLISH_INTERVAL = 1000;  // kirim sensor tiap 1 detik

// Warna yang terdeteksi sebelumnya (hindari spam)
String  lastColor = "";

// ════════════════════════════════════════════════════════════════
//  FUNGSI: WARNA → NAMA
// ════════════════════════════════════════════════════════════════
String deteksiWarna(uint16_t r, uint16_t g, uint16_t b) {
  // Normalisasi
  float total = r + g + b;
  if (total == 0) return "Tidak Diketahui";
  float rn = r / total;
  float gn = g / total;
  float bn = b / total;

  if (rn > 0.45 && rn > gn && rn > bn) return "Merah";
  if (gn > 0.40 && gn > rn && gn > bn) return "Hijau";
  if (bn > 0.40 && bn > rn && bn > gn) return "Biru";
  if (rn > 0.38 && gn > 0.38 && bn < 0.25) return "Kuning";
  if (rn > 0.35 && bn > 0.30 && gn < 0.25) return "Ungu";
  if (rn > 0.45 && gn > 0.28 && bn < 0.20) return "Oranye";
  if (rn > 0.30 && gn > 0.30 && bn > 0.25) return "Putih";
  return "Tidak Diketahui";
}

// ════════════════════════════════════════════════════════════════
//  FUNGSI: LED RGB
// ════════════════════════════════════════════════════════════════
void setLED(int r, int g, int b) {
  if (!ledEnabled) { analogWrite(PIN_LED_R, 0); analogWrite(PIN_LED_G, 0); analogWrite(PIN_LED_B, 0); return; }
  analogWrite(PIN_LED_R, r);
  analogWrite(PIN_LED_G, g);
  analogWrite(PIN_LED_B, b);
}

void ledByColor(String warna) {
  if (warna == "Merah")   setLED(255, 0, 0);
  else if (warna == "Hijau")   setLED(0, 255, 0);
  else if (warna == "Biru")    setLED(0, 0, 255);
  else if (warna == "Kuning")  setLED(255, 200, 0);
  else if (warna == "Ungu")    setLED(120, 0, 180);
  else if (warna == "Oranye")  setLED(255, 80, 0);
  else if (warna == "Putih")   setLED(200, 200, 200);
  else                          setLED(30, 30, 30);
}

void flashLED(String warna, int times = 2) {
  for (int i = 0; i < times; i++) {
    ledByColor(warna);
    delay(200);
    setLED(0, 0, 0);
    delay(150);
  }
  ledByColor(warna);
}

// ════════════════════════════════════════════════════════════════
//  FUNGSI: AUDIO DFPlayer
//  File MP3 di SD Card: /001.mp3 = "Satu", /002.mp3 = "Dua", dst
//  /011.mp3 = "Merah", /012.mp3 = "Hijau", /013.mp3 = "Biru", dst
// ════════════════════════════════════════════════════════════════
void playAudioAngka(int angka) {
  if (!audioEnabled) return;
  if (angka >= 1 && angka <= 10) dfPlayer.play(angka);
}

void playAudioWarna(String warna) {
  if (!audioEnabled) return;
  int fileNum = 0;
  if (warna == "Merah")   fileNum = 11;
  else if (warna == "Hijau")   fileNum = 12;
  else if (warna == "Biru")    fileNum = 13;
  else if (warna == "Kuning")  fileNum = 14;
  else if (warna == "Ungu")    fileNum = 15;
  else if (warna == "Oranye")  fileNum = 16;
  if (fileNum > 0) dfPlayer.play(fileNum);
}

// ════════════════════════════════════════════════════════════════
//  FUNGSI: PUBLISH MQTT
// ════════════════════════════════════════════════════════════════
void publishSensor(String warna, uint16_t r, uint16_t g, uint16_t b) {
  StaticJsonDocument<256> doc;
  doc["warna"]   = warna;
  doc["r"]       = r;
  doc["g"]       = g;
  doc["b"]       = b;
  doc["rssi"]    = WiFi.RSSI();
  doc["status"]  = "online";
  doc["uptime"]  = millis() / 1000;
  doc["cpu"]     = random(15, 40);  // simulasi (ganti dengan nilai real jika ada)
  doc["ram"]     = ESP.getFreeHeap() / 1024;
  doc["temp"]    = (int)temperatureRead();
  doc["device"]  = MQTT_CLIENT_ID;

  char buf[256];
  serializeJson(doc, buf);
  mqttClient.publish(T_SENSOR, buf, true);
}

void publishStats() {
  StaticJsonDocument<128> doc;
  doc["total"] = totalPercobaan;
  doc["benar"] = totalBenar;
  doc["salah"] = totalSalah;
  doc["mode"]  = currentMode;

  char buf[128];
  serializeJson(doc, buf);
  mqttClient.publish(T_STATS, buf, true);
}

void publishRiwayat(String mode, String detail, String hasil, int durasi) {
  // Format waktu sederhana (gunakan millis jika tidak ada RTC)
  unsigned long ts = millis() / 1000;
  int jam  = (ts / 3600) % 24;
  int mnt  = (ts / 60) % 60;
  int dtk  = ts % 60;
  char timeStr[12];
  sprintf(timeStr, "%02d:%02d:%02d", jam, mnt, dtk);

  StaticJsonDocument<200> doc;
  doc["mode"]   = mode;
  doc["detail"] = detail;
  doc["hasil"]  = hasil;
  doc["durasi"] = String(durasi) + "s";
  doc["time"]   = timeStr;
  doc["ts"]     = millis();

  char buf[200];
  serializeJson(doc, buf);
  mqttClient.publish(T_RIWAYAT, buf);
}

void publishStatus(String status) {
  StaticJsonDocument<128> doc;
  doc["status"] = status;
  doc["device"] = MQTT_CLIENT_ID;
  doc["mode"]   = currentMode;
  doc["ip"]     = WiFi.localIP().toString();
  doc["ts"]     = millis();

  char buf[128];
  serializeJson(doc, buf);
  mqttClient.publish(T_STATUS, buf, true);  // retain=true
}

// ════════════════════════════════════════════════════════════════
//  CALLBACK: TERIMA PESAN DARI WEBSITE
// ════════════════════════════════════════════════════════════════
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String topicStr = String(topic);
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.println("📥 [MQTT] " + topicStr + " → " + msg);

  // ── Terima perintah mode ──────────────────────────────────────
  if (topicStr == T_MODE) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, msg);

    String mode = "";
    if (!err && doc.containsKey("mode")) mode = doc["mode"].as<String>();
    else mode = msg;  // plain string

    mode.toLowerCase();
    currentMode = mode;
    Serial.println("✅ Mode diubah ke: " + mode);

    // Umpan balik LED
    if (mode == "belajar")  { setLED(0, 100, 255); }
    else if (mode == "kuis")  { setLED(255, 200, 0); }
    else if (mode == "warna") { setLED(180, 0, 200); }
    else if (mode == "angka") { setLED(0, 200, 80);  }
    delay(500);
    setLED(0, 0, 0);
  }

  // ── Kontrol Audio ─────────────────────────────────────────────
  else if (topicStr == T_CMD_AUDIO) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, msg);
    if (!err) {
      String play = doc["play"] | "";
      if (play == "stop") {
        dfPlayer.stop();
      } else if (play == "angka") {
        int file = doc["file"] | 1;
        dfPlayer.play(file);
      } else if (play == "warna") {
        String warna = doc["file"] | "merah";
        warna[0] = toupper(warna[0]);
        playAudioWarna(warna);
      }
      if (doc.containsKey("volume")) {
        volume = constrain(doc["volume"].as<int>() * 30 / 100, 0, 30);
        dfPlayer.volume(volume);
      }
    }
  }

  // ── Kontrol LED ───────────────────────────────────────────────
  else if (topicStr == T_CMD_LED) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, msg);
    if (!err) {
      String color = doc["color"] | "";
      String action = doc["action"] | "on";
      if (action == "flash") flashLED(color, 3);
      else if (action == "on") ledByColor(color);
      else if (action == "off") setLED(0, 0, 0);
    }
  }

  // ── Restart ───────────────────────────────────────────────────
  else if (topicStr == T_CMD_RESTART) {
    Serial.println("⚠️  Restart diterima dari website!");
    publishStatus("restarting");
    delay(500);
    ESP.restart();
  }

  // ── Ping ──────────────────────────────────────────────────────
  else if (topicStr == T_CMD_PING) {
    StaticJsonDocument<128> doc;
    doc["pong"]   = true;
    doc["device"] = MQTT_CLIENT_ID;
    doc["ts"]     = millis();
    char buf[128];
    serializeJson(doc, buf);
    mqttClient.publish(T_STATUS, buf);
    Serial.println("🏓 Pong!");
  }
}

// ════════════════════════════════════════════════════════════════
//  KONEKSI WIFI
// ════════════════════════════════════════════════════════════════
void connectWiFi() {
  Serial.print("📶 Menghubungkan ke WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 30) {
    delay(500);
    Serial.print(".");
    retries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi terhubung! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n❌ Gagal connect WiFi, restart...");
    ESP.restart();
  }
}

// ════════════════════════════════════════════════════════════════
//  KONEKSI MQTT
// ════════════════════════════════════════════════════════════════
void connectMQTT() {
  Serial.print("📡 Menghubungkan ke MQTT broker: ");
  Serial.println(MQTT_HOST);

  while (!mqttClient.connected()) {
    bool connected = false;

    if (strlen(MQTT_USERNAME) > 0) {
      connected = mqttClient.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD,
                                     T_STATUS, 1, true,
                                     "{\"status\":\"offline\",\"device\":\"" MQTT_CLIENT_ID "\"}");
    } else {
      connected = mqttClient.connect(MQTT_CLIENT_ID, NULL, NULL,
                                     T_STATUS, 1, true,
                                     "{\"status\":\"offline\",\"device\":\"" MQTT_CLIENT_ID "\"}");
    }

    if (connected) {
      Serial.println("✅ MQTT terhubung!");

      // Subscribe semua topic perintah
      mqttClient.subscribe(T_MODE, 1);
      mqttClient.subscribe(T_CMD_AUDIO, 1);
      mqttClient.subscribe(T_CMD_LED, 1);
      mqttClient.subscribe(T_CMD_RESTART, 1);
      mqttClient.subscribe(T_CMD_PING, 1);

      // Publish status online
      publishStatus("online");

      // Umpan balik LED: kedip hijau 3x
      for (int i = 0; i < 3; i++) {
        setLED(0, 255, 0); delay(200);
        setLED(0, 0, 0);   delay(150);
      }
    } else {
      Serial.print("❌ Gagal, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" → coba lagi 5 detik...");
      delay(5000);
    }
  }
}

// ════════════════════════════════════════════════════════════════
//  SETUP
// ════════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  Serial.println("\n\n════ NUMORA v2.0.0-MQTT ════");

  // Pin
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  // Indikator startup: LED merah
  setLED(255, 0, 0);

  // WiFi
  connectWiFi();
  setLED(255, 200, 0);  // Kuning = sedang connect MQTT

  // TCS34725 Sensor Warna
  Wire.begin();
  if (!tcs.begin()) {
    Serial.println("❌ Sensor TCS34725 tidak ditemukan!");
    // Lanjutkan meskipun sensor tidak ada (agar tidak hang)
  } else {
    Serial.println("✅ Sensor TCS34725 siap");
  }

  // DFPlayer Mini
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  if (!dfPlayer.begin(dfSerial)) {
    Serial.println("⚠️  DFPlayer tidak ditemukan, audio dinonaktifkan");
    audioEnabled = false;
  } else {
    dfPlayer.volume(volume);
    Serial.println("✅ DFPlayer siap, volume: " + String(volume));
  }

  // MQTT
  secureClient.setInsecure();  // Untuk testing; ganti dengan CA cert di produksi
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(512);
  connectMQTT();

  Serial.println("🚀 NUMORA siap! Mode: " + currentMode);
  setLED(0, 0, 0);
}

// ════════════════════════════════════════════════════════════════
//  LOOP
// ════════════════════════════════════════════════════════════════
void loop() {
  // Pastikan MQTT tetap terhubung
  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnect > 5000) {
      lastReconnect = now;
      Serial.println("🔄 Reconnect MQTT...");
      connectMQTT();
    }
    return;
  }
  mqttClient.loop();

  // Baca & Publish sensor setiap PUBLISH_INTERVAL
  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;

    uint16_t r, g, b, c;
    tcs.getRawData(&r, &g, &b, &c);

    // Normalisasi ke 0-255
    uint16_t scale = (c > 0) ? (65535 / c) : 1;
    uint8_t rn = min((int)(r * scale / 256), 255);
    uint8_t gn = min((int)(g * scale / 256), 255);
    uint8_t bn = min((int)(b * scale / 256), 255);

    String warna = deteksiWarna(r, g, b);

    // Publish ke MQTT
    publishSensor(warna, rn, gn, bn);

    // Hanya proses jika warna berubah (ada bola baru)
    if (warna != lastColor && warna != "Tidak Diketahui") {
      lastColor = warna;
      Serial.println("🎨 Warna terdeteksi: " + warna +
                     " | R:" + rn + " G:" + gn + " B:" + bn);

      // Umpan balik LED
      ledByColor(warna);

      // Mode-specific logic
      if (currentMode == "warna" || currentMode == "belajar") {
        playAudioWarna(warna);
        totalPercobaan++;
        totalBenar++;  // Dalam mode belajar, semua dianggap benar
        publishRiwayat("Mode " + currentMode, warna, "benar", 2);
        publishStats();
      }
      else if (currentMode == "angka") {
        // Mapping warna ke angka: Merah=1, Hijau=2, Biru=3, dst
        static String warnaAngka[] = {"","Merah","Hijau","Biru","Kuning","Ungu","Oranye"};
        int angka = 0;
        for (int i = 1; i <= 6; i++) {
          if (warna == warnaAngka[i]) { angka = i; break; }
        }
        if (angka > 0) {
          playAudioAngka(angka);
          totalPercobaan++;
          totalBenar++;
          publishRiwayat("Mode Angka", String(angka), "benar", 2);
          publishStats();
        }
      }
    }
  }

  // Cek tombol fisik (opsional: ganti mode manual)
  if (digitalRead(PIN_BUTTON) == LOW) {
    delay(50);  // debounce
    if (digitalRead(PIN_BUTTON) == LOW) {
      // Siklus mode: belajar → warna → angka → kuis → belajar
      if (currentMode == "belajar")     currentMode = "warna";
      else if (currentMode == "warna")  currentMode = "angka";
      else if (currentMode == "angka")  currentMode = "kuis";
      else                              currentMode = "belajar";

      Serial.println("🔘 Tombol: mode berganti ke " + currentMode);
      publishStatus("mode_change");
      flashLED("Putih", 2);

      while (digitalRead(PIN_BUTTON) == LOW) delay(10);  // tunggu lepas
    }
  }
}
