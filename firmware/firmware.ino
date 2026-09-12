#include <Wire.h>
#include <VL53L0X.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>

// ================== KONFIGURASI AP ==================
const char* ap_ssid     = "SmartBottle";
const char* ap_password = "botolpintar"; // min 8 karakter

#define PIN_LED_RING  4
#define PIN_BUZZER    2
#define NUM_LEDS      12

// Penghemat baterai: brightness global LED. 12 LED @255 bisa ~700mA (putih)
// yang bikin baterai kecil drop dan WiFi mati. 100 ≈ 1/3 arus, masih terang.
// Naikkan ke 255 hanya jika power dari charger 5V 2A.
#define LED_BRIGHTNESS 100

#define JARAK_KOSONG  272
#define JARAK_PENUH   70
#define KAPASITAS_ML  700

VL53L0X sensor;
bool sensorOK = false; // true hanya kalau VL53L0X berhasil init; webserver tetap jalan walau false
WebServer server(80);
DNSServer dnsServer; // captive portal: semua hostname -> 192.168.4.1 agar iPhone betah konek
Adafruit_NeoPixel ring(NUM_LEDS, PIN_LED_RING, NEO_GRB + NEO_KHZ800);

#define FILTER_SIZE 7
int bacaan[FILTER_SIZE];
int idxFilter = 0;
bool filterPenuh = false;

bool buzzerAktif = false;
int buzzerSisaBeep = 0;
unsigned long buzzerTimer = 0;
bool buzzerSedangBunyi = false;

bool cariBotolAktif = false;
unsigned long cariBotolMulai = 0;
unsigned long cariBotolFrameTimer = 0;
uint16_t cariBotolHue = 0;

const unsigned long CARI_BOTOL_DURASI = 3000;
const unsigned long CARI_BOTOL_FRAME  = 15;
const uint16_t CARI_BOTOL_HUE_STEP    = 300;

// ================== STATUS KONEKSI (LED) ==================
// Dipantau tiap loop() lewat WiFi.softAPgetStationNum() (jumlah HP yang connect
// ke AP) -> jadi bisa gonta-ganti kapan aja, gak cuma sekali pas boot.
// - Belum ada HP connect / baru disconnect -> ungu berjalan
// - Baru aja connect                       -> hijau full sebentar (flash konfirmasi)
// - Sudah connect & flash-nya kelar         -> dibiarin, updateLED() dari /data yg pegang ring
bool sudahTerhubung = false;
unsigned long tungguFrameTimer = 0;
int tungguPosisi = 0;
const unsigned long TUNGGU_FRAME = 60; // makin kecil = geser makin cepat
const int TUNGGU_EKOR = 4;             // panjang "ekor" ungu yang berjalan

bool flashHijauAktif = false;
unsigned long flashHijauMulai = 0;
const unsigned long FLASH_HIJAU_DURASI = 1500; // lama hijau full nyala pas baru connect

void updateAnimasiTungguKoneksi() {
  if (millis() - tungguFrameTimer < TUNGGU_FRAME) return;
  tungguFrameTimer = millis();

  ring.clear();
  for (int i = 0; i < TUNGGU_EKOR; i++) {
    int pos = (tungguPosisi - i + NUM_LEDS) % NUM_LEDS;
    uint8_t fade = 255 - (i * (255 / TUNGGU_EKOR)); // makin jauh dari kepala, makin redup
    uint8_t r = (uint8_t)((uint16_t)150 * fade / 255);
    uint8_t g = (uint8_t)((uint16_t)0   * fade / 255);
    uint8_t b = (uint8_t)((uint16_t)220 * fade / 255); // ungu
    ring.setPixelColor(pos, ring.Color(r, g, b));
  }
  ring.show();

  tungguPosisi = (tungguPosisi + 1) % NUM_LEDS;
}

void mulaiFlashHijau() {
  flashHijauAktif = true;
  flashHijauMulai = millis();
  ring.clear();
  for (int i = 0; i < NUM_LEDS; i++) ring.setPixelColor(i, ring.Color(0, 200, 0));
  ring.show();
}

void updateFlashHijauNonBlocking() {
  if (!flashHijauAktif) return;
  if (millis() - flashHijauMulai >= FLASH_HIJAU_DURASI) {
    flashHijauAktif = false; // abis ini updateLED() dari /data berikutnya yang ambil alih
  }
}

void updateStatusKoneksi() {
  if (cariBotolAktif) return; // animasi cari botol prioritas, jangan diganggu

  bool klienSekarang = (WiFi.softAPgetStationNum() > 0);

  if (klienSekarang && !sudahTerhubung) {
    sudahTerhubung = true;
    mulaiFlashHijau();
  } else if (!klienSekarang && sudahTerhubung) {
    sudahTerhubung = false;
    flashHijauAktif = false;
  }

  if (!sudahTerhubung) {
    updateAnimasiTungguKoneksi();
  } else if (flashHijauAktif) {
    updateFlashHijauNonBlocking();
  }
}

int compare(const void* a, const void* b) {
  return (*(int*)a - *(int*)b);
}

int bacaJarakFiltered() {
  if (!sensorOK) return -1; // sensor mati -> web tetap jalan, data kirim volume 0
  // Single-shot per panggilan (bukan continuous): hemat ~19mA kontinyu.
  // /data hanya dipanggil saat browser refresh (detik), jadi latensi ~30ms oke.
  int raw = sensor.readRangeSingleMillimeters();
  if (sensor.timeoutOccurred() || raw > 1200) return -1;
  bacaan[idxFilter] = raw;
  idxFilter = (idxFilter + 1) % FILTER_SIZE;
  if (idxFilter == 0) filterPenuh = true;
  int n = filterPenuh ? FILTER_SIZE : max(idxFilter, 1);
  int temp[FILTER_SIZE];
  for (int i = 0; i < n; i++) temp[i] = bacaan[i];
  qsort(temp, n, sizeof(int), compare);
  return temp[n / 2];
}

int hitungVolume(int jarak) {
  jarak = constrain(jarak, JARAK_PENUH, JARAK_KOSONG);
  float persen = (float)(JARAK_KOSONG - jarak) / (JARAK_KOSONG - JARAK_PENUH) * 100.0;
  return round(persen / 100.0 * KAPASITAS_ML);
}

void updateLED(int persen) {
  // Full-ring status: semua LED nyala 1 warna sesuai band persen.
  // 0% ikut masuk band <50 -> merah (bukan mati lagi).
  ring.clear();
  int p = constrain(persen, 0, 100);

  uint32_t warna;
  if (p < 50)        warna = ring.Color(200, 0, 0);    // 0-49%: merah, ayo minum
  else if (p < 100)  warna = ring.Color(255, 165, 0);  // 50-99%: kuning
  else               warna = ring.Color(0, 200, 0);    // 100%: hijau, penuh

  for (int i = 0; i < NUM_LEDS; i++) ring.setPixelColor(i, warna);
  ring.show();
}

void mulaiBuzzer() {
  buzzerAktif = true;
  buzzerSisaBeep = 6;
  buzzerTimer = millis();
  buzzerSedangBunyi = false;
  digitalWrite(PIN_BUZZER, LOW);
}

void updateBuzzerNonBlocking() {
  if (!buzzerAktif) return;
  if (millis() - buzzerTimer >= 250) {
    buzzerTimer = millis();
    buzzerSedangBunyi = !buzzerSedangBunyi;
    digitalWrite(PIN_BUZZER, buzzerSedangBunyi ? HIGH : LOW);
    if (!buzzerSedangBunyi) {
      buzzerSisaBeep--;
      if (buzzerSisaBeep <= 0) {
        buzzerAktif = false;
        digitalWrite(PIN_BUZZER, LOW);
      }
    }
  }
}

void mulaiCariBotol() {
  cariBotolAktif = true;
  cariBotolMulai = millis();
  cariBotolFrameTimer = millis();
  cariBotolHue = 0;
}

void updateCariBotolNonBlocking() {
  if (!cariBotolAktif) return;
  unsigned long elapsed = millis() - cariBotolMulai;

  if (elapsed >= CARI_BOTOL_DURASI) {
    cariBotolAktif = false;
    ring.clear();
    ring.show();
    return;
  }

  if (millis() - cariBotolFrameTimer >= CARI_BOTOL_FRAME) {
    cariBotolFrameTimer = millis();
    float breathe = (sin((float)elapsed / 250.0) + 1.0) / 2.0;
    uint8_t brightness = 90 + (uint8_t)(breathe * 165);

    for (int i = 0; i < NUM_LEDS; i++) {
      uint16_t hue = cariBotolHue + (uint16_t)((uint32_t)i * 65536UL / NUM_LEDS);
      uint32_t warnaFull = ring.gamma32(ring.ColorHSV(hue, 255, 255));
      uint8_t r = (uint8_t)(((warnaFull >> 16) & 0xFF) * brightness / 255);
      uint8_t g = (uint8_t)(((warnaFull >> 8)  & 0xFF) * brightness / 255);
      uint8_t b = (uint8_t)(( warnaFull        & 0xFF) * brightness / 255);
      ring.setPixelColor(i, ring.Color(r, g, b));
    }
    ring.show();
    cariBotolHue += CARI_BOTOL_HUE_STEP;
  }
}

void mulaiCariBotolGabungan() {
  mulaiCariBotol();
  mulaiBuzzer();
}

// ================== DATA API (dipakai app React lewat fetch) ==================
void handleData() {
  int jarak  = bacaJarakFiltered();
  int volume = jarak < 0 ? 0 : hitungVolume(jarak);
  int persen = constrain(round((float)volume / KAPASITAS_ML * 100), 0, 100);

  String status;
  if (persen > 60)      status = "Optimal";
  else if (persen > 20) status = "Perlu Minum";
  else                  status = "Dehidrasi";

  // Ring cuma dipegang updateLED() kalau lagi gak ada animasi lain yang jalan
  // (cari botol / ungu nunggu koneksi / flash hijau konfirmasi connect).
  if (!cariBotolAktif && sudahTerhubung && !flashHijauAktif) updateLED(persen);

  String json = "{";
  json += "\"volume\":"  + String(volume) + ",";
  json += "\"persen\":"  + String(persen) + ",";
  json += "\"jarak\":"   + String(jarak)  + ",";
  json += "\"status\":\"" + status + "\"";
  json += "}";

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void handleBuzzer() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", "{\"status\":\"ok\"}");
  mulaiCariBotolGabungan();
}

void handleKalibrasi() {
  int jarak = bacaJarakFiltered();
  String json = "{";
  json += "\"jarak_mm\":" + String(jarak) + ",";
  json += "\"info\":\"Ukur BOTOL KOSONG -> isi ke JARAK_KOSONG. Ukur BOTOL PENUH -> isi ke JARAK_PENUH.\"";
  json += "}";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

// ================== SERVE FILE APP DARI LittleFS (versi .gz) ==================
String getContentType(String path) {
  if (path.endsWith(".html")) return "text/html";
  if (path.endsWith(".css"))  return "text/css";
  if (path.endsWith(".js"))   return "application/javascript";
  if (path.endsWith(".json")) return "application/json";
  if (path.endsWith(".png"))  return "image/png";
  if (path.endsWith(".ico"))  return "image/x-icon";
  if (path.endsWith(".svg"))  return "image/svg+xml";
  return "text/plain";
}

bool serveGzipFile(String path) {
  Serial.print("REQ: ");
  Serial.println(path);
  if (path.endsWith("/")) path += "index.html";
  String gzPath = path + ".gz";

  if (!LittleFS.exists(gzPath)) {
    Serial.print("MISS: ");
    Serial.println(gzPath);
    return false;
  }

  File f = LittleFS.open(gzPath, "r");
  if (!f) {
    Serial.print("FAIL OPEN: ");
    Serial.println(gzPath);
    return false;
  }
  size_t fileSize = f.size();
  Serial.print("SERVE chunked: ");
  Serial.print(gzPath);
  Serial.print(" (");
  Serial.print(fileSize);
  Serial.println(" bytes)");

  // Chunked manual: kirim 1KB per iterasi + delay 2ms antar chunk.
  // Burst TX jadi pendek-pendek, cap/LDO sempat recover antar chunk.
  // Kirim header HTTP manual via WiFiClient agar Content-Encoding tidak dobel
  // (kalau pakai streamFile() core 3.x auto-tambah gzip header, tidak bisa dikontrol).
  WiFiClient client = server.client();
  String headers = "HTTP/1.1 200 OK\r\n";
  headers += "Content-Type: " + getContentType(path) + "\r\n";
  headers += "Content-Encoding: gzip\r\n";
  headers += "Content-Length: " + String(fileSize) + "\r\n";
  headers += "Cache-Control: public, max-age=3600\r\n";
  headers += "Access-Control-Allow-Origin: *\r\n";
  headers += "Connection: close\r\n\r\n";
  client.print(headers);

  // Kirim body dalam chunk 1KB
  const size_t CHUNK = 1024;
  uint8_t buf[CHUNK];
  size_t sent = 0;
  while (f.available()) {
    size_t toRead = min((size_t)f.available(), CHUNK);
    size_t r = f.read(buf, toRead);
    if (r == 0) break;
    client.write(buf, r);
    sent += r;
    delay(2); // jeda antar chunk: beri cap waktu recover
  }
  f.close();
  Serial.print("  sent: ");
  Serial.print(sent);
  Serial.println(" bytes OK");
  return true;
}

void handleList() {
  String out = "[";
  File root = LittleFS.open("/");
  File f = root.openNextFile();
  bool first = true;
  while (f) {
    if (!first) out += ",";
    out += "{\"name\":\"" + String(f.name()) + "\",\"size\":" + String(f.size()) + "}";
    first = false;
    f = root.openNextFile();
  }
  out += "]";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", out);
}

void handleFileRequest() {
  String path = server.uri();
  if (serveGzipFile(path)) return;

  // fallback: SPA routing -> semua path yang gak ketemu file-nya, balikin index.html
  if (serveGzipFile("/index.html")) return;

  server.send(404, "text/plain", "File tidak ditemukan di LittleFS");
}

void setup() {
  // Hemat baterai: CPU 80MHz cukup untuk WiFi AP + webserver + sensor,
  // hemat ~20-30mA dibanding 160MHz. NeoPixel (RMT) & I2C tetap normal.
  setCpuFrequencyMhz(80);

  pinMode(PIN_BUZZER, INPUT_PULLDOWN);
  delayMicroseconds(10);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Serial.begin(115200);
  delay(2000);
  Serial.print("CPU: ");
  Serial.print(getCpuFrequencyMhz());
  Serial.println(" MHz");

  ring.begin();
  ring.setBrightness(LED_BRIGHTNESS);
  ring.clear();
  ring.show();

  if (!LittleFS.begin(true)) { // true = format otomatis kalau belum ada filesystem
    Serial.println("LittleFS GAGAL mount!");
  } else {
    Serial.println("LittleFS siap. Isi root:");
    File root = LittleFS.open("/");
    File f = root.openNextFile();
    while (f) {
      Serial.print(" - ");
      Serial.print(f.name());
      Serial.print(" (");
      Serial.print(f.size());
      Serial.println(")");
      f = root.openNextFile();
    }
  }

  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false); // cegah modem-sleep bikin AP hilang-muncul
  // SuperMini: antena PCB kecil. TX 21dBm max malah overdrive PA -> sinyal cacat
  // (EVM buruk) sehingga beacon sulit di-decode HP/laptop. 13dBm lebih bersih.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // turun dari 13dBm: burst arus TX -30-40mA, jarak ~3-5m cukup
  // DHCP eksplisit + DNS = gateway. iPhone wajib dapat DNS dari DHCP,
  // kalau tidak captive-detection-nya gagal dan iOS putus sendiri.
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0),
                    IPAddress(192,168,4,2), IPAddress(192,168,4,1));
  bool apOK = WiFi.softAP(ap_ssid, ap_password, 1, 0, 4); // channel 1 (propagasi paling baik), max 4 klien
  delay(500);
  Serial.print("TX Power: ");
  Serial.print((int)WiFi.getTxPower() / 4.0);
  Serial.println(" dBm");
  Serial.print("softAP status: ");
  Serial.println(apOK ? "OK" : "GAGAL");

  IPAddress ip = WiFi.softAPIP();
  Serial.println("Access Point aktif!");
  Serial.print("SSID: "); Serial.println(ap_ssid);
  Serial.print("IP  : "); Serial.println(ip);

  // Catatan: dulu di sini ada 2 kali flash hijau statis sebagai indikator boot.
  // Sekarang LED-nya dipegang updateStatusKoneksi() yang dipanggil tiap loop()
  // -> otomatis ungu berjalan selama belum ada HP yang connect ke AP, jadi
  // sengaja tidak ada delay/flash LED lagi di sini.

  Wire.begin(8, 9);
  if (!sensor.init()) {
    Serial.println("VL53L0X GAGAL! Web tetap jalan, data sensor kirim -1.");
    sensorOK = false;
  } else {
    sensor.setTimeout(500);
    // Tanpa startContinuous: bacaJarakFiltered() pakai single-shot per request
    // (hemat daya baterai, latensi tambahan ~30ms per /data tidak masalah).
    sensorOK = true;
    Serial.println("Sensor OK! (single-shot mode)");
  }

  // Endpoint data JSON (dipanggil dari dalam app React yang di-serve di bawah)
  // Didaftarkan SETELAH sensor init tapi server.begin() di bawah tidak lagi
  // tergantung sensor: web selalu jalan walau sensor mati.
  server.on("/data",      HTTP_GET, handleData);
  server.on("/buzzer",    HTTP_GET, handleBuzzer);
  server.on("/kalibrasi", HTTP_GET, handleKalibrasi);
  server.on("/list",      HTTP_GET, handleList);
  server.on("/",           HTTP_GET, handleFileRequest);

  // Semua request lain (HTML/JS/CSS app) diserve dari LittleFS
  server.onNotFound(handleFileRequest);

  server.begin();
  Serial.println("Server started di http://192.168.4.1");
  // Captive portal DNS: jawab semua query hostname dengan 192.168.4.1.
  // iPhone/Android yang cek captive.apple.com / connectivitycheck.gstatic.com
  // jadi dapat jawaban dan tidak langsung kabur dari AP tanpa internet ini.
  dnsServer.start(53, "*", IPAddress(192,168,4,1));
  Serial.println("DNS captive portal aktif (* -> 192.168.4.1)");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  updateBuzzerNonBlocking();
  updateCariBotolNonBlocking();
  updateStatusKoneksi();
}