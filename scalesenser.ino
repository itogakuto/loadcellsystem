#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "HX711.h"

// ====== WiFi設定 ======
const char* WIFI_SSID     = "KMC_Main";
const char* WIFI_PASSWORD = "dD9BenjQ";

// ====== サーバー設定 ======
// 例: 自分のサーバーのエンドポイント
const char* SERVER_URL = "https://kmc2303.kamiyama.cc/weight";
// ↑ あなたのサーバーIPに変更
// Deep Sleep で HTTPS は使えないので HTTPにしてください

// ============================
// HX711設定
// ============================
const int LOADCELL_DOUT_PIN = 19;
const int LOADCELL_SCK_PIN  = 18;
HX711 scale;

// キャリブレーション
float calibration_factor = -7050.0;  // これは後で調整してください

// ============================
// Deep Sleep
// ============================
// 起床周期（秒）
const int SLEEP_INTERVAL_SEC = 10;

// ============================
// Wi-Fi 接続
// ============================
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi failed. Going to deep sleep...");
    esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_INTERVAL_SEC * 1000000ULL);
    esp_deep_sleep_start();
  }
}

// ============================
// サーバーへ送信
// ============================
void sendToServer(float weight) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected, skip sending.");
    return;
  }

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");

  String json = "{ \"weight\": ";
  json += String(weight, 2);
  json += " }";

  Serial.print("POST: ");
  Serial.println(json);

  int code = http.POST(json);

  if (code > 0) {
    Serial.print("Server response (");
    Serial.print(code);
    Serial.print("): ");
    Serial.println(http.getString());
  } else {
    Serial.print("HTTP Error: ");
    Serial.println(code);
  }

  http.end();
}

// ============================
// セットアップ（起床時に毎回動く）
// ============================
void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println("\n=== ESP32 WAKE UP ===");

  // HX711 初期化
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  if (!scale.is_ready()) {
    Serial.println("HX711 not found. Sleeping...");
    esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_INTERVAL_SEC * 1000000ULL);
    esp_deep_sleep_start();
  }

  // tare しないほうが安定する（毎回0点補正するとズレやすい）
  // 必要なら1回だけ手動で tare する運用にしてください

  scale.set_scale(calibration_factor);
  float weight = scale.get_units(10);  // 平均10回

  Serial.print("Measured weight: ");
  Serial.println(weight, 2);

  // WiFi送信
  connectWiFi();
  sendToServer(weight);

  Serial.println("Going to deep sleep...");

  // Deep Sleep設定
  esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_INTERVAL_SEC * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {
  // Deep Sleepなので loop() は使いません
}
