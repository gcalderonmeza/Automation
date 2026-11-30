#pragma once
#include <cmath>  // NAN

#define DHT11 11
#define DHT21 21
#define DHT22 22

// Controllable mock state — define once per test binary:
//   float _mock_dht_temperature = NAN;
//   float _mock_dht_humidity    = NAN;
extern float _mock_dht_temperature;
extern float _mock_dht_humidity;

class DHT {
public:
    DHT(uint8_t /*pin*/, uint8_t /*type*/) {}

    void  begin() {}

    float readHumidity()                  { return _mock_dht_humidity; }

    float readTemperature(bool fahrenheit = false) {
        if (fahrenheit && !std::isnan(_mock_dht_temperature))
            return _mock_dht_temperature * 9.0f / 5.0f + 32.0f;
        return _mock_dht_temperature;
    }

    // Simplified heat-index: just return temperature so test expectations
    // are easy to predict (the real formula is what the sensor class tests).
    float computeHeatIndex(float t, float /*h*/, bool /*isFahrenheit*/ = true) {
        return t;
    }
};
