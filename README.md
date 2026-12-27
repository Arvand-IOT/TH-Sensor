# NodeMCU Sensor

It's Arduino code for NodeMCU ESP8266 client. We have two branches:

1. **main :** MQTT
2. **prom :** Prometheus metrics

## How-to

1. Add custom board manager URL : `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
2. Install `esp8266` board package
3. Select Board
   1. Board: `Generic ESP8266 Module`
   2. Port: `/dev/ttyUSB0`
4. Install DHT package `DHT sensor library for ESPx`
5. Create your `env.cpp` file:

   ```cpp
   #include <Arduino.h>
   #include "env.h"

   String wifi_ssid = "your wifi ssid";
   String wifi_password = "your wifi password";
   const char* mqtt_server = "your mqtt server address ( without port number )";
   ```

6. Set your sensor's id in `NodeMCU-Sensor.ino` :

   ```cpp
   String sensor_id = "4";
   ```

7. Upload project to your device

## Result

The _temperature_ and _humidity_ values will read every 30 seconds ( You can change the interval ) and publish to MQTT server if there are significant changes in them.

![result](.github/result.jpg)

![result2](.github/result-2.jpg)
