# TH-Sensor

## Branches

- `TH-Sensor.ino` is the sketch on both branches. `prom` serves Prometheus metrics; `main` publishes to MQTT.

## Build and verify

- Install the `esp8266:esp8266` core using the board index in `README.md`, plus `DHT sensor library for ESPx` (`DHTesp.h`). `main` also needs `PubSubClient`.
- Copy the current branch's `env.cpp.example` to `env.cpp` if it doesn't exist. The sketch links against this ignored file; blank values suffice for compilation. `main` also needs the `mqtt_server` definition in its template.
- From the repo root, run `arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 .` (NodeMCU 1.0). For a renamed checkout or worktree, build from a folder named `TH-Sensor` so it matches `TH-Sensor.ino`.
- To smoke-test `prom`, follow the README's wiring and scrape steps. Power on with the access point down, then bring it back; the metrics endpoint should become reachable without rebooting the board. Disconnect the sensor data line and verify that the scrape still succeeds with `dht_sensor_read_success 0`, a rising error counter, and no measurement samples.
