# TH-Sensor

## Branches

- `TH-Sensor.ino` is the sketch on both branches. On `prom`, `GET /data` on port 80 reads the DHT22 on demand and returns `temperature` and `humidity` as JSON strings. Despite the branch name, the sketch has no Prometheus `/metrics` endpoint. The README's MQTT instructions apply to `main`.

## Build and verify

- Install the `esp8266:esp8266` core using the board index in `README.md`, plus `DHT sensor library for ESPx` (`DHTesp.h`). `main` also needs `PubSubClient`.
- Copy the current branch's `env.cpp.example` to `env.cpp` if it doesn't exist. The sketch links against this ignored file; blank values suffice for compilation. `main` also needs the `mqtt_server` definition in its template.
- From the repo root, run `arduino-cli compile --fqbn esp8266:esp8266:generic .` (Generic ESP8266 Module). For a renamed checkout or worktree, build from a folder named `TH-Sensor` so it matches `TH-Sensor.ino`.
- There is no automated test suite. To smoke-test `prom`, flash an ESP8266 with valid Wi-Fi settings and a DHT22 on GPIO14. Read the device IP from the 115200-baud serial log, then request `http://DEVICE_IP/data` with `curl`.
