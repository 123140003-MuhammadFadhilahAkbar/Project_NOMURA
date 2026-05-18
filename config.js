/**
 * ════════════════════════════════════════════════════════════
 *  NUMORA – Konfigurasi MQTT
 *  PKKM FTI ITERA 2026
 * ════════════════════════════════════════════════════════════
 *
 *  CARA PAKAI:
 *  1. Broker Public (Testing) — tidak perlu ubah apapun, langsung jalan
 *  2. HiveMQ Cloud (Produksi) — ubah host, username, password di bawah
 *
 *  CARA DAPAT BROKER GRATIS:
 *  → Daftar di: https://console.hivemq.com (Free Serverless Plan)
 *  → Buat cluster → Access Management → buat credentials
 *  → Salin Host URL, masukkan ke MQTT_CONFIG.host di bawah
 * ════════════════════════════════════════════════════════════
 */

const MQTT_CONFIG = {
  // ─── Broker ─────────────────────────────────────────────────
  host:     "broker.hivemq.com",   // Ganti ke host HiveMQ Cloud kamu
                                    // Contoh: "abc123.s2.eu.hivemq.cloud"

  port:     8884,                   // WebSocket TLS (wss://)
                                    // HiveMQ Cloud pakai port 8884
                                    // Broker publik pakai port 8884

  protocol: "wss",                  // wss = WebSocket Secure (TLS)
                                    // ws  = WebSocket biasa (tanpa TLS)

  // ─── Auth (kosongkan jika pakai broker publik) ───────────────
  username: "",                     // Isi dengan username HiveMQ Cloud
  password: "",                     // Isi dengan password HiveMQ Cloud

  // ─── Client ID (otomatis, jangan ubah) ──────────────────────
  clientId: "numora-web-" + Math.random().toString(16).substr(2, 8),

  // ─── Opsi Koneksi ────────────────────────────────────────────
  keepalive:       60,              // seconds
  connectTimeout:  10000,           // 10 detik
  reconnectPeriod: 5000,            // coba reconnect tiap 5 detik
  clean:           true,

  // ─── Will Message (otomatis kirim saat disconnect) ───────────
  will: {
    topic:   "numora/status",
    payload: JSON.stringify({ status: "offline", device: "web-dashboard" }),
    qos:     1,
    retain:  true
  }
};

/**
 * TOPIC MAP — daftar semua topic MQTT yang digunakan NUMORA
 * ─────────────────────────────────────────────────────────────
 * PUBLISH dari ESP32 (diterima website):
 *   numora/sensor     → data sensor TCS34725 (R, G, B, warna, rssi, dll)
 *   numora/stats      → statistik sesi (total, benar, salah)
 *   numora/riwayat    → log setiap percobaan
 *   numora/status     → status online/offline ESP32
 *
 * SUBSCRIBE oleh ESP32 (dikirim dari website):
 *   numora/config/mode  → pilih mode belajar (belajar/kuis/warna/angka)
 *   numora/cmd/audio    → kontrol audio DFPlayer (play/stop/volume)
 *   numora/cmd/led      → kontrol LED (flash warna tertentu)
 *   numora/cmd/restart  → restart ESP32
 *   numora/cmd/ping     → ping ke ESP32
 */
const MQTT_TOPICS = {
  // Publish (ESP32 → Website)
  SENSOR:     "numora/sensor",
  STATS:      "numora/stats",
  RIWAYAT:    "numora/riwayat",
  STATUS:     "numora/status",

  // Subscribe (Website → ESP32)
  MODE:       "numora/config/mode",
  CMD_AUDIO:  "numora/cmd/audio",
  CMD_LED:    "numora/cmd/led",
  CMD_RESTART:"numora/cmd/restart",
  CMD_PING:   "numora/cmd/ping",
};

// Export untuk digunakan di index.html jika diperlukan
if (typeof window !== 'undefined') {
  window.MQTT_CONFIG = MQTT_CONFIG;
  window.MQTT_TOPICS = MQTT_TOPICS;
}
