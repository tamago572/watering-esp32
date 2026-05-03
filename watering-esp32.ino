#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <HTTPClient.h>

#define POMP_MOSFET_PIN 0
#define HUMIDITY_SENSOR_PIN 1

const char* SSID = "";
const char* PASSWORD = "";
const char* NTP_SERVER = "ntp.nict.jp";

const time_t WATERING_TIMES[2] = {
  // AM 7:00 (JST)
  7 * 3600,
  // PM 18:00 (JST)
  18 * 3600
};

void setup() {
  // Wifi接続
  WiFi.begin(SSID, PASSWORD);
  // 接続完了まで待機
  while ( WiFi.status() != WL_CONNECTED ) {
    delay ( 500 );
    Serial.print ( "." );
  }

  // MOSFETピンを設定
  pinMode(POMP_MOSFET_PIN, OUTPUT);
  digitalWrite(POMP_MOSFET_PIN, LOW);

  // 土壌湿度センサーのピンを設定
  pinMode(HUMIDITY_SENSOR_PIN, INPUT);
  Serial.begin(115200);

  // 水やり
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  if (wakeup_reason == ESP_SLEEP_WAKEUP_TIMER) {
    if (is_soil_dry()) {
      Serial.println("Soil is dry, watering...");
      digitalWrite(POMP_MOSFET_PIN, HIGH);
      delay(10000); // 10秒間水やり
    } else {
      Serial.println("Soil is not dry, skipping watering.");
      return; // 水やり不要ならここで終了
    }
  } else {
    Serial.println("Not waking up from timer, skipping watering.");
  }

  // 次の水やり時刻 (秒)
  uint32_t next_watering_time = calc_next_watering_time();
  // 次の水やり時刻までディープスリープ (マイクロ秒)
  esp_sleep_enable_timer_wakeup(next_watering_time * 1000000); // マイクロ秒単位で指定

}

void loop() {
  // ディープスリープでは実行されない
}

uint32_t calc_next_watering_time() {
  // NTPサーバーから時刻を取得
  configTime(9 * 3600, 0, NTP_SERVER);
  // 時刻同期を待つ
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to get time");
    return 0; // 時刻の取得に失敗した場合は0を返す
  }

  // 1. 現在の「今日の0時からの経過秒数」を取得
  uint32_t now_sec = (timeinfo.tm_hour * 3600) + (timeinfo.tm_min * 60) + timeinfo.tm_sec;

  // 水やり時刻までの残り時間を計算
  const uint32_t SECONDS_PER_DAY = 86400;

  // もっと短い差分を格納する。
  // forごとに、この変数に格納されている値より小さいかどうか判定して更新し、最終的にもっとも差分が小さい水やり時刻が格納される。
  uint32_t min_diff = SECONDS_PER_DAY; // 初期値は最大1日分

  for (int i = 0; i < 2; i++) {
    uint32_t diff = WATERING_TIMES[i] - now_sec;
    if (diff <= 0) {
      // 過去の水やり時刻の場合（値が負になる）とき、+1日して次の日の水やり時刻として扱う
      diff += SECONDS_PER_DAY;
    }

    // 現時点での最小差分と、今回計算した差分を比較して、より小さい方をmin_diffに格納する
    if (diff < min_diff) {
      min_diff = diff;
    }
  }

  return min_diff;
}

bool is_soil_dry() {
  // 土壌湿度センサーの値を読み取る
  int humidity_value = analogRead(HUMIDITY_SENSOR_PIN);
  Serial.print("Humidity Value: ");
  Serial.println(humidity_value);

  // 湿度の閾値を設定（例: 500以下は乾燥とみなす）
  const int HUMIDITY_THRESHOLD = 500;

  return humidity_value <= HUMIDITY_THRESHOLD;
}
