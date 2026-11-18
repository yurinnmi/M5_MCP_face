// m5face 最小構成
// - 起動時：Wi-Fi に接続し、IP アドレスを5秒表示してから Avatar（Neutral）を表示
// - /happy を受けると10秒間 Happy（背景ピンク）、その後 Neutral（背景黒）に戻る

#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Avatar.h>
#include "secrets.h"

using namespace m5avatar;
ColorPalette colorPalette;

constexpr uint32_t IP_DISPLAY_MS = 5000;  // 起動時の IP 表示時間
constexpr uint32_t HAPPY_MS = 10000;       // にこにこ顔の表示時間

Avatar avatar;
WebServer server(80);

bool isHappy = false;
uint32_t happyStartMs = 0;

void handleHappy() {
  colorPalette.set(COLOR_BACKGROUND, TFT_LIGHTPINK);  // 背景色を変更
  colorPalette.set(COLOR_PRIMARY, TFT_BLACK);     // 目や口の色
  avatar.setColorPalette(colorPalette);

  avatar.setExpression(Expression::Happy);
  isHappy = true;
  happyStartMs = millis();  // 表示中に再度届いたら10秒を延長
  server.send(200, "application/json", "{\"ok\":true}");
  Serial.println("happy");
}

void handleNotFound() {
  server.send(404, "application/json", "{\"ok\":false,\"error\":\"not found\"}");
}

void connectWiFi() {
  M5.Display.setTextSize(2);
  M5.Display.setCursor(10, 10);
  M5.Display.print("Connecting");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    M5.Display.print(".");
  }
}

void showIpAddress() {
  String ip = WiFi.localIP().toString();
  Serial.printf("IP: %s\n", ip.c_str());

  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.drawString("m5face", M5.Display.width() / 2, 70);
  M5.Display.setTextSize(3);
  M5.Display.drawString(ip, M5.Display.width() / 2, 120);
  M5.Display.setTextDatum(top_left);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);

  connectWiFi();
  showIpAddress();
  delay(IP_DISPLAY_MS);

  M5.Display.fillScreen(TFT_BLACK);
  avatar.init();  // ここから Avatar が画面全体を描画する（初期表情は Neutral）

  server.on("/happy", handleHappy);  // ブラウザでも試せるよう GET も受け付ける
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.printf("ready. free heap: %u\n", ESP.getFreeHeap());
}

void loop() {
  M5.update();
  server.handleClient();

  if (isHappy && millis() - happyStartMs >= HAPPY_MS) {
    colorPalette.set(COLOR_BACKGROUND, TFT_BLACK);  // 背景色を変更
    colorPalette.set(COLOR_PRIMARY, TFT_WHITE);     // 目や口の色
    avatar.setColorPalette(colorPalette);
    avatar.setExpression(Expression::Neutral);
    isHappy = false;
    Serial.println("neutral");
  }

  delay(1);
}
