#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// ===================
// WiFi & Telegram Bilgileri (KENDİN DOLDUR)
// ===================
const char* ssid = "WIFI_ADIN";
const char* password = "WIFI_SIFREN";

const char* botToken = "TELEGRAM_BOT_TOKEN";  // Bot token
const long  CHAT_ID  = 0; // kendi chat id'ni yaz

// ===================
// Pin Tanımlamaları (AI Thinker)
// ===================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Arduino <-> ESP32
#define TRIGGER_PIN   13   // Arduino Pin 4 -> ESP32 GPIO13 (ACTIVE LOW)
#define DECISION_PIN  14   // ESP32 GPIO14 -> Arduino Pin 3 (ACTIVE LOW pulse)

WiFiClientSecure client;

bool bildirimGonderildi = false;
long lastUpdateID = 0;

void startCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera hatasi: 0x%x\n", err);
  }
}

bool httpReadAll(String &out) {
  out = "";
  unsigned long t0 = millis();
  while (millis() - t0 < 8000) {
    while (client.available()) out += char(client.read());
    if (!client.connected()) break;
    delay(10);
  }
  return out.length() > 0;
}

void pulseDecisionToArduino() {
  digitalWrite(DECISION_PIN, LOW);
  delay(250);
  digitalWrite(DECISION_PIN, HIGH);
}

void syncLastUpdateID() {
  // Eski komutlar tetiklemesin diye en son update_id'yi çek
  if (!client.connect("api.telegram.org", 443)) return;

  String url = "/bot" + String(botToken) + "/getUpdates";
  client.println("GET " + url + " HTTP/1.1");
  client.println("Host: api.telegram.org");
  client.println("Connection: close");
  client.println();

  String response;
  httpReadAll(response);
  client.stop();

  int jsonStart = response.indexOf('{');
  if (jsonStart < 0) return;

  DynamicJsonDocument doc(8192);
  if (deserializeJson(doc, response.substring(jsonStart))) return;

  JsonArray results = doc["result"];
  for (JsonObject r : results) {
    long u = r["update_id"] | 0;
    if (u > lastUpdateID) lastUpdateID = u;
  }
  Serial.print("sync lastUpdateID = ");
  Serial.println(lastUpdateID);
}

void sendPhotoWithMessage() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Kamera frame alinmadi!");
    return;
  }

  if (!client.connect("api.telegram.org", 443)) {
    Serial.println("Telegram baglanamadi!");
    esp_camera_fb_return(fb);
    return;
  }

  const String boundary = "ESP32BOUNDARY";
  const String caption =
    "📢 *Sahip, rızık zamanı geldi!*\n"
    "Mama kabı boş görünüyor.\n\n"
    "➡️ Komut: *doldur*";

  String part1 =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + String(CHAT_ID) + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"caption\"\r\n\r\n" + caption + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"parse_mode\"\r\n\r\nMarkdown\r\n";

  String partPhotoHead =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"photo\"; filename=\"img.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";

  String tail = "\r\n--" + boundary + "--\r\n";

  int contentLength = part1.length() + partPhotoHead.length() + fb->len + tail.length();

  client.println("POST /bot" + String(botToken) + "/sendPhoto HTTP/1.1");
  client.println("Host: api.telegram.org");
  client.println("Connection: close");
  client.println("Content-Type: multipart/form-data; boundary=" + boundary);
  client.println("Content-Length: " + String(contentLength));
  client.println();

  client.print(part1);
  client.print(partPhotoHead);
  client.write(fb->buf, fb->len);
  client.print(tail);

  esp_camera_fb_return(fb);

  String resp;
  httpReadAll(resp);
  client.stop();

  Serial.println("Fotoğraf gönderildi.");
}

void checkTelegram() {
  if (!client.connect("api.telegram.org", 443)) return;

  String url = "/bot" + String(botToken) + "/getUpdates?offset=" + String(lastUpdateID + 1);
  client.println("GET " + url + " HTTP/1.1");
  client.println("Host: api.telegram.org");
  client.println("Connection: close");
  client.println();

  String response;
  httpReadAll(response);
  client.stop();

  int jsonStart = response.indexOf('{');
  if (jsonStart < 0) return;

  DynamicJsonDocument doc(8192);
  if (deserializeJson(doc, response.substring(jsonStart))) return;

  JsonArray results = doc["result"];
  for (JsonObject result : results) {
    lastUpdateID = result["update_id"] | lastUpdateID;

    // Bazı update'lerde message olmayabilir
    if (!result.containsKey("message")) continue;

    long chatId = result["message"]["chat"]["id"] | 0;
    if (chatId != CHAT_ID) continue; // sadece senin chat

    const char* txt = result["message"]["text"];
    if (!txt) continue;

    String text = String(txt);
    text.trim();
    text.toLowerCase();

    if (text == "doldur" || text == "/doldur") {
      Serial.println("Komut alindi: Doldur!");
      pulseDecisionToArduino();
      bildirimGonderildi = false; // süreç bitti, tekrar tetik bekle
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIGGER_PIN, INPUT_PULLUP);
  pinMode(DECISION_PIN, OUTPUT);
  digitalWrite(DECISION_PIN, HIGH);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi baglandi!");

  client.setInsecure();
  startCamera();

  syncLastUpdateID();
}

void loop() {
  // Arduino'dan "mama bitti" tetik geldi mi?
  if (digitalRead(TRIGGER_PIN) == LOW && !bildirimGonderildi) {
    Serial.println("Mama bitti sinyali alindi! Foto cekiliyor...");
    sendPhotoWithMessage();
    bildirimGonderildi = true;

    // Aynı tetik LOW'da kalırsa tekrar girmesin:
    while (digitalRead(TRIGGER_PIN) == LOW) delay(10);
  }

  // Bildirim gittiyse komut bekle
  if (bildirimGonderildi) {
    checkTelegram();
  }

  delay(1500);
}