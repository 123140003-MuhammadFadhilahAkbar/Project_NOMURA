# 🎯 NUMORA - Number and Color Learning Arena
**Dashboard IoT berbasis MQTT | PKKM FTI ITERA 2026**


```
numora_mqtt/
├── index.html              ← Dashboard utama (buka ini di browser)
├── config.js               ← Konfigurasi MQTT (edit host/user/pass)
├── README.md               ← Panduan lengkap ini
└── esp32_code/
    └── esp32_numora.ino    ← Kode Arduino untuk ESP32
```

---
Link Drive : https://drive.google.com/drive/folders/1krOFeuknWgtA0MLWKgVR9p1Pro0pg1qn 

## 🚀 Cara Pakai (5 Langkah)

### Langkah 1 — Jalankan Dashboard
Buka `index.html` di browser modern (Chrome/Firefox/Edge).
Dashboard langsung terhubung ke **broker publik HiveMQ** (tanpa konfigurasi).

> ✅ Dashboard sudah berjalan dengan data simulasi saat MQTT belum aktif.

---

### Langkah 2 — Setup Arduino IDE

Install library berikut via **Library Manager** (`Tools → Manage Libraries`):

| Library | Author |
|---|---|
| PubSubClient | Nick O'Leary |
| Adafruit TCS34725 | Adafruit |
| DFRobotDFPlayerMini | DFRobot |
| ArduinoJson | Benoit Blanchon |

Tambahkan board **ESP32** jika belum ada:
1. `File → Preferences`
2. Tambahkan URL: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
3. `Tools → Board → Boards Manager` → cari "esp32" → Install

---

### Langkah 3 — Edit Kode ESP32

Buka `esp32_code/esp32_numora.ino`, ubah baris berikut:

```cpp
#define WIFI_SSID     "NAMA_WIFI_KAMU"
#define WIFI_PASSWORD "PASSWORD_WIFI_KAMU"
#define MQTT_HOST     "broker.hivemq.com"   // atau host HiveMQ Cloud
```

Upload ke ESP32: `Tools → Board → ESP32 Dev Module` → klik Upload.

---

### Langkah 4 — (Opsional) Broker MQTT Private

Untuk **produksi/PKKM**, disarankan pakai **HiveMQ Cloud** (gratis):

1. Daftar di [console.hivemq.com](https://console.hivemq.com)
2. Buat cluster **Serverless (Free)**
3. Di **Access Management** → buat username & password
4. Salin **Host URL** (contoh: `abc123.s2.eu.hivemq.cloud`)
5. Update di `config.js`:
   ```js
   host:     "abc123.s2.eu.hivemq.cloud",
   username: "username_kamu",
   password: "password_kamu",
   ```
6. Update juga di `esp32_numora.ino`:
   ```cpp
   #define MQTT_HOST     "abc123.s2.eu.hivemq.cloud"
   #define MQTT_USERNAME "username_kamu"
   #define MQTT_PASSWORD "password_kamu"
   ```

---

### Langkah 5 — Deploy Website (Gratis)

1. Upload folder `numora_mqtt/` ke **GitHub** (repo baru)
2. Buka [vercel.com](https://vercel.com) → Login → Import repo
3. Klik **Deploy** → Selesai!
4. Kamu dapat link seperti: `numora-pkm.vercel.app`

---

## 📡 Arsitektur Sistem MQTT

```
Sensor TCS34725
      ↓
    ESP32  ──[WiFi]──▶  MQTT Broker (HiveMQ)
      ↑                         ↓ (WebSocket TLS)
   DFPlayer                Website NUMORA
   LED RGB                  (browser/HP)
```

### Topic MQTT

| Direction | Topic | Isi |
|---|---|---|
| ESP32 → Web | `numora/sensor` | `{"warna":"Merah","r":245,"g":12,"b":8,"rssi":-52,...}` |
| ESP32 → Web | `numora/stats` | `{"total":20,"benar":15,"salah":5}` |
| ESP32 → Web | `numora/riwayat` | `{"mode":"belajar","detail":"Merah","hasil":"benar","time":"10:09"}` |
| ESP32 → Web | `numora/status` | `{"status":"online","device":"numora-esp32-01"}` |
| Web → ESP32 | `numora/config/mode` | `{"mode":"belajar","durasi":10}` |
| Web → ESP32 | `numora/cmd/audio` | `{"play":"warna","file":"merah"}` |
| Web → ESP32 | `numora/cmd/led` | `{"color":"Merah","action":"flash"}` |
| Web → ESP32 | `numora/cmd/restart` | `{"ts":1234567890}` |

---

## 🔌 Skema Wiring ESP32

```
ESP32          Komponen
─────────────────────────────────────────
3.3V    ──▶  TCS34725 VDD
GND     ──▶  TCS34725 GND
GPIO21  ──▶  TCS34725 SDA
GPIO22  ──▶  TCS34725 SCL

5V      ──▶  DFPlayer VCC
GND     ──▶  DFPlayer GND
GPIO17  ──▶  DFPlayer RX
GPIO16  ──▶  DFPlayer TX

GPIO25  ──▶  LED Merah (via resistor 220Ω)
GPIO26  ──▶  LED Hijau (via resistor 220Ω)
GPIO27  ──▶  LED Biru  (via resistor 220Ω)
GND     ──▶  LED Katoda bersama

GPIO34  ──▶  Tombol (INPUT_PULLUP)
GND     ──▶  Tombol sisi lain
```

---

## 🗂️ File Audio SD Card (DFPlayer)

Simpan file MP3 di folder `/mp3/` dalam SD Card:

| File | Audio |
|---|---|
| `001.mp3` | "Satu" |
| `002.mp3` | "Dua" |
| `003.mp3` | "Tiga" |
| ... | ... |
| `010.mp3` | "Sepuluh" |
| `011.mp3` | "Merah" |
| `012.mp3` | "Hijau" |
| `013.mp3` | "Biru" |
| `014.mp3` | "Kuning" |
| `015.mp3` | "Ungu" |
| `016.mp3` | "Oranye" |

---

## 🛠️ Troubleshooting

| Masalah | Solusi |
|---|---|
| MQTT tidak terhubung | Cek WiFi, pastikan port 8884 tidak diblokir |
| Sensor tidak terdeteksi | Cek kabel SDA/SCL, pastikan I2C address 0x29 |
| DFPlayer tidak bunyi | Cek SD Card format FAT32, nama file harus 3 digit |
| Dashboard tidak update | Refresh halaman, cek MQTT status bar di pojok atas |
| Data tidak real-time | Pastikan ESP32 dan website pakai broker yang sama |

---

## 👥 Tim NUMORA — PKKM FTI ITERA 2026

Produk inovasi edukasi interaktif berbasis IoT untuk anak tunagrahita,
mengintegrasikan sensor warna TCS34725, mikrokontroler ESP32, audio DFPlayer,
dan protokol MQTT untuk monitoring real-time.

**Fakultas Teknologi Industri — Institut Teknologi Sumatera**

---

*Versi: 2.0.0-MQTT | Protokol: MQTT v3.1.1 via WebSocket TLS*
