#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "DHTesp.h"
#include "env.h"

namespace
{
constexpr uint8_t kDhtPin = 14; // D5 on NodeMCU
constexpr uint16_t kHttpPort = 80;
constexpr uint32_t kSampleIntervalMs = 5000;
constexpr uint32_t kWifiRetryIntervalMs = 30000;
constexpr size_t kMetricsCapacity = 640;
constexpr char kMetricsContentType[] = "text/plain; version=0.0.4; charset=utf-8";
static_assert(kSampleIntervalMs >= 2000, "Wait at least two seconds between DHT22 reads");

DHTesp dht;
ESP8266WebServer server(kHttpPort);
WiFiEventHandler wifiGotIpHandler;
volatile bool restartServer = false;
bool serverRunning = false;

TempAndHumidity latestReading{};
bool readingValid = false;
unsigned long readErrors = 0;
uint32_t lastSampleMs = 0;
uint32_t lastWifiActivityMs = 0;

void sampleSensor()
{
    latestReading = dht.getTempAndHumidity();
    readingValid = dht.getStatus() == DHTesp::ERROR_NONE &&
                   latestReading.temperature >= -40.0f && latestReading.temperature <= 80.0f &&
                   latestReading.humidity >= 0.0f && latestReading.humidity <= 100.0f;

    if (!readingValid)
    {
        ++readErrors;
    }
}

void handleMetrics()
{
    String metrics;
    if (!metrics.reserve(kMetricsCapacity))
    {
        server.send(503, "text/plain", "Metrics temporarily unavailable\n");
        return;
    }

    metrics += F("# HELP dht_sensor_read_success Whether the latest sensor read succeeded.\n"
                 "# TYPE dht_sensor_read_success gauge\n"
                 "dht_sensor_read_success ");
    metrics += readingValid ? '1' : '0';
    metrics += F("\n# HELP dht_sensor_read_errors_total Sensor reads that failed.\n"
                 "# TYPE dht_sensor_read_errors_total counter\n"
                 "dht_sensor_read_errors_total ");
    metrics += readErrors;
    metrics += '\n';

    if (readingValid)
    {
        metrics += F("# HELP dht_temperature_celsius Temperature measured by the DHT22.\n"
                     "# TYPE dht_temperature_celsius gauge\n"
                     "dht_temperature_celsius ");
        metrics += String(latestReading.temperature, 1);
        metrics += F("\n# HELP dht_relative_humidity_ratio Relative humidity measured by the DHT22 (0 to 1).\n"
                     "# TYPE dht_relative_humidity_ratio gauge\n"
                     "dht_relative_humidity_ratio ");
        metrics += String(latestReading.humidity / 100.0f, 3);
        metrics += '\n';
    }

    server.send(200, kMetricsContentType, metrics);
}
} // namespace

void setup()
{
    Serial.begin(115200);
    dht.setup(kDhtPin, DHTesp::DHT22);
    lastSampleMs = millis();

    server.on("/metrics", HTTP_GET, handleMetrics);
    // Restart from loop(), where a Wi-Fi callback can't interrupt an HTTP request.
    wifiGotIpHandler = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP &) {
        restartServer = true;
    });

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    lastWifiActivityMs = millis();
    Serial.println(F("Connecting to Wi-Fi"));
    WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
}

void loop()
{
    const uint32_t now = millis();
    if (now - lastSampleMs >= kSampleIntervalMs)
    {
        lastSampleMs = now;
        sampleSensor();
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        lastWifiActivityMs = now;
        if (!serverRunning || restartServer)
        {
            restartServer = false;
            server.begin();
            serverRunning = true;
            Serial.print(F("Metrics: http://"));
            Serial.print(WiFi.localIP());
            Serial.print(':');
            Serial.print(kHttpPort);
            Serial.println(F("/metrics"));
        }
        server.handleClient();
        return;
    }

    if (serverRunning)
    {
        server.stop();
        serverRunning = false;
        Serial.println(F("Wi-Fi disconnected"));
    }

    if (now - lastWifiActivityMs >= kWifiRetryIntervalMs)
    {
        // Retry if the SDK couldn't connect on its own, including at boot.
        lastWifiActivityMs = now;
        Serial.println(F("Retrying Wi-Fi connection"));
        WiFi.reconnect();
    }
}
