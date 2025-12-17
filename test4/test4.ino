#include <Arduino.h>
#include <WiFi.h>
#include <esp_camera.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

const int led = 4;

const char* ssid = "ESP32-Access-Point";
const char* password = "12345678";

IPAddress local_IP(192, 168, 4, 23);
IPAddress gateway(192, 168, 4, 23);
IPAddress subnet(255, 255, 255, 0);

WiFiServer server(80);

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

#define CAMERA_MODEL_AI_THINKER
#if defined(CAMERA_MODEL_AI_THINKER)
  #define PWDN_GPIO_NUM    32
  #define RESET_GPIO_NUM   -1
  #define XCLK_GPIO_NUM     0
  #define SIOD_GPIO_NUM    26
  #define SIOC_GPIO_NUM    27
  #define Y9_GPIO_NUM      35
  #define Y8_GPIO_NUM      34
  #define Y7_GPIO_NUM      39
  #define Y6_GPIO_NUM      36
  #define Y5_GPIO_NUM      21
  #define Y4_GPIO_NUM      19
  #define Y3_GPIO_NUM      18
  #define Y2_GPIO_NUM       5
  #define VSYNC_GPIO_NUM   25
  #define HREF_GPIO_NUM    23
  #define PCLK_GPIO_NUM    22
  // 4 for flash led or 33 for normal led
  #define LED_GPIO_NUM   4
#endif

const char* htmlHomePage PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
  <title>Camera Monitor</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body { font-family: Arial; text-align: center; margin-top: 30px; background: #f0f0f0; }
    h1 { color: #333; }
    img { width: 90%; max-width: 640px; border: 5px solid #fff; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.2); }
    .btn { font-size: 20px; padding: 15px 30px; margin: 15px; border: none; border-radius: 10px; cursor: pointer; }
    .on { background: #4CAF50; color: white; }
    .off { background: #f44336; color: white; }
  </style>
</head>
<body>
  <h1>camera Monitor</h1>
  <img src="/stream"><br>
  <button class="btn on" onclick="fetch('/led?state=on')">LED ON</button>
  <button class="btn off" onclick="fetch('/led?state=off')">LED OFF</button>
</body>
</html>
)=====";

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  Serial.println("\nESP32-CAM Insect Monitor Starting...");

  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;  // Standard 20MHz - more stable
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;    // Better quality with PSRAM
    config.jpeg_quality = 12;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return;
  }
  Serial.println("Camera initialized");

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_IP, gateway, subnet);
  WiFi.softAP(ssid, password);

  Serial.print("AP Started - Connect to WiFi: ");
  Serial.println(ssid);
  Serial.print("Password: ");
  Serial.println(password);
  Serial.print("IP Address: http://");
  Serial.println(WiFi.softAPIP());

  server.begin();
  Serial.println("Web server started");
}

void loop() {
  WiFiClient client = server.accept();
  if (client) {
    Serial.println("New client");
    String request = "";
    unsigned long timeout = millis() + 2000;

    while (client.connected() && millis() < timeout) {
      if (client.available()) {
        char c = client.read();
        request += c;
        if (request.endsWith("\r\n\r\n")) break;
      }
    }

    // Serve root page
    if (request.indexOf("GET / ") >= 0 || request.indexOf("GET /index.html") >= 0) {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: text/html");
      client.println("Connection: close");
      client.println();
      client.print(htmlHomePage);
    }
    // LED control
    else if (request.indexOf("GET /led?state=on") >= 0) {
      digitalWrite(led, HIGH);
      client.println("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nLED ON");
    }
    else if (request.indexOf("GET /led?state=off") >= 0) {
      digitalWrite(led, LOW);
      client.println("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nLED OFF");
    }
    // MJPEG stream
    else if (request.indexOf("GET /stream") >= 0) {
      client.println("HTTP/1.1 200 OK");
      client.print("Content-Type: ");
      client.println(_STREAM_CONTENT_TYPE);
      client.println("Cache-Control: no-cache");
      client.println("Pragma: no-cache");
      client.println("Connection: keep-alive");
      client.println();

      while (client.connected()) {
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
          Serial.println("Camera capture failed");
          break;
        }

        client.printf(_STREAM_PART, fb->len);
        client.write(fb->buf, fb->len);
        client.print(_STREAM_BOUNDARY);

        esp_camera_fb_return(fb);

        // ~10-15 FPS on QVGA/VGA
        delay(50);
      }
    }
    else {
      client.println("HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nNot Found");
    }

    client.flush();
    delay(10);
    client.stop();
    Serial.println("Client disconnected\n");
  }
}