# NodeMCU Sensor

Arduino firmware that exposes DHT22 temperature and humidity readings from a NodeMCU ESP8266 to Prometheus.

This branch (`prom`) serves `GET /metrics` over HTTP on port 80. The `main` branch publishes readings over MQTT.

## Wiring

Connect the DHT22 to the NodeMCU: `VCC` to `3V3`, `DATA` to `D5` (GPIO14), and `GND` to `GND`. If the sensor board does not already have a pull-up, add a 4.7–10 kΩ resistor between `DATA` and `3V3`.

## Install and upload

1. In Arduino IDE, add `https://arduino.esp8266.com/stable/package_esp8266com_index.json` to **Additional Boards Manager URLs**. Install the `esp8266` board package and **DHT sensor library for ESPx** (`DHTesp.h`) from Library Manager.
2. Copy `env.cpp.example` to `env.cpp`, then fill in `wifi_ssid` and `wifi_password` for your 2.4 GHz network. Git ignores `env.cpp`.
3. Open `TH-Sensor.ino`, select **NodeMCU 1.0 (ESP-12E Module)** for a NodeMCU 1.0 board, choose its serial port, and upload the sketch.
4. Open Serial Monitor at 115200 baud. The board logs the metrics URL when it gets an IP address.

With Arduino CLI and the dependencies installed, you can build from the `TH-Sensor` directory:

```bash
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 .
```

## Scrape with Prometheus

Replace `192.168.1.50` with the IP shown in Serial Monitor:

```bash
curl -i http://192.168.1.50/metrics
```

The endpoint returns Prometheus text format with `Content-Type: text/plain; version=0.0.4; charset=utf-8`. The old `/data` JSON endpoint has been removed. The board samples the sensor every five seconds by default (`kSampleIntervalMs` in `TH-Sensor.ino`); each scrape reports the latest result.

```text
# HELP dht_sensor_read_success Whether the latest sensor read succeeded.
# TYPE dht_sensor_read_success gauge
dht_sensor_read_success 1
# HELP dht_sensor_read_errors_total Sensor reads that failed.
# TYPE dht_sensor_read_errors_total counter
dht_sensor_read_errors_total 0
# HELP dht_temperature_celsius Temperature measured by the DHT22.
# TYPE dht_temperature_celsius gauge
dht_temperature_celsius 23.6
# HELP dht_relative_humidity_ratio Relative humidity measured by the DHT22 (0 to 1).
# TYPE dht_relative_humidity_ratio gauge
dht_relative_humidity_ratio 0.514
```

Humidity is a ratio: `0.514` means 51.4%. Before the first sample or after a failed read, the endpoint still returns HTTP 200 with `dht_sensor_read_success 0` and omits the temperature and humidity series. The error counter counts failed samples since boot. Use Prometheus's `up` metric to detect when the board cannot be scraped.

Add this job to your Prometheus configuration:

```yaml
scrape_configs:
  - job_name: nodemcu-dht22
    scrape_interval: 15s
    static_configs:
      - targets: ['192.168.1.50:80']
```

A DHCP reservation keeps the scrape target's IP stable. The endpoint uses unauthenticated HTTP; keep it on a network that you trust.

## License

[MIT](LICENSE)
