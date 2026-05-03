# 🐱 IoT Tabanlı Akıllı Evcil Hayvan Mama Kabı

ESP32-CAM ve Telegram Bot ile uzaktan kontrollü otomatik mama kabı.

## Proje Hakkında

Evcil hayvan sahibinin uzaktan kontrol edebildiği, görüntülü bildirim
gönderen akıllı mama kabı sistemi. Ultrasonik sensör mama seviyesini
ölçer, ESP32-CAM ile fotoğraf çekip Telegram üzerinden sahibine bildirim
gönderir. Sahibin onayıyla servo motor mama haznesini doldurur.

## Kullanılan Donanım

- ESP32-CAM
- Ultrasonik Mesafe Sensörü (HC-SR04)
- Arduino
- Servo Motor
- Buzzer
- LED ve Direnç
- Breadboard + Jumper Kablo

## Kullanılan Teknolojiler

- Arduino IDE / C++
- Telegram Bot API
- ESP32 WiFi modülü
- ArduinoJson kütüphanesi

## Kurulum

1. Arduino IDE'yi aç
2. Esp32_Cam.ino dosyasini ac
3. Asagidaki bilgileri kendin doldur:
   - ssid: WiFi adiniz
   - password: WiFi sifreniz
   - botToken: Telegram bot tokeniniz
   - CHAT_ID: Telegram chat ID niz
4. ESP32-CAM kartina yukle

## Nasil Calisir

1. Sistem acildiginda ESP32-CAM WiFi a baglanir
2. Ultrasonik sensor mama seviyesini olcer
3. Mama azaldiysa ESP32-CAM fotograf ceker
4. Fotograf Telegram uzerinden sahibine gonderilir
5. Sahip onayi verirse servo motor calisirir ve mama dolar
6. Yeterli seviyedeyse sistem bekler

## Gelistirici

Kasim Ozel - Bilgisayar Muhendisligi Ogrencisi
GitHub: github.com/kasimozel
