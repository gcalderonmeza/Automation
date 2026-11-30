#include "Arduino.h"

uint32_t  _mock_millis   = 0;
int       _mock_analog[256] = {};
MockSerial Serial;

// DHT mock state — defined once per test binary
float _mock_dht_temperature = NAN;
float _mock_dht_humidity    = NAN;

#include <unity.h>
#include "../../HomeAutomation/TemperatureSensor.h"

static PubSubClient client;
// Use a short interval so tests don't need large millis values
static const uint16_t TEST_DHT_TIME = 500;

void setUp() {
    client.reset();
    _mock_millis           = 0;
    _mock_dht_temperature  = NAN;
    _mock_dht_humidity     = NAN;
}
void tearDown() {}

// ── Interval guard ────────────────────────────────────────────────────────

void test_no_publish_before_interval() {
    Temperature temp(D3, DHT11, TEST_DHT_TIME, "home/room");
    _mock_dht_temperature = 25.0f;
    _mock_dht_humidity    = 60.0f;
    _mock_millis = 499;  // less than TEST_DHT_TIME
    temp.loop(client);
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

// ── NaN guard ─────────────────────────────────────────────────────────────

void test_no_publish_when_dht_returns_nan() {
    Temperature temp(D3, DHT11, TEST_DHT_TIME, "home/room");
    // _mock_dht_temperature and _mock_dht_humidity remain NAN
    _mock_millis = 501;
    temp.loop(client);
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

// ── First read publishes ──────────────────────────────────────────────────

void test_publishes_to_temperature_topic_on_first_read() {
    Temperature temp(D3, DHT11, TEST_DHT_TIME, "home/room");
    _mock_dht_temperature = 25.0f;
    _mock_dht_humidity    = 60.0f;
    _mock_millis = 501;
    temp.loop(client);
    bool found = false;
    for (const auto& c : client.published)
        if (c.topic == "home/room/temperature") found = true;
    TEST_ASSERT_TRUE(found);
}

void test_publishes_to_humidity_topic_on_first_read() {
    Temperature temp(D3, DHT11, TEST_DHT_TIME, "home/room");
    _mock_dht_temperature = 25.0f;
    _mock_dht_humidity    = 60.0f;
    _mock_millis = 501;
    temp.loop(client);
    bool found = false;
    for (const auto& c : client.published)
        if (c.topic == "home/room/humedity") found = true;  // note: typo is in source code
    TEST_ASSERT_TRUE(found);
}

void test_topics_derived_from_prefix() {
    Temperature temp(D3, DHT11, TEST_DHT_TIME, "kitchen/esp2");
    _mock_dht_temperature = 22.0f;
    _mock_dht_humidity    = 55.0f;
    _mock_millis = 501;
    temp.loop(client);
    bool tempFound = false, humFound = false;
    for (const auto& c : client.published) {
        if (c.topic == "kitchen/esp2/temperature") tempFound = true;
        if (c.topic == "kitchen/esp2/humedity")    humFound  = true;
    }
    TEST_ASSERT_TRUE(tempFound);
    TEST_ASSERT_TRUE(humFound);
}

// ── Entry point ───────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    RUN_TEST(test_no_publish_before_interval);
    RUN_TEST(test_no_publish_when_dht_returns_nan);
    RUN_TEST(test_publishes_to_temperature_topic_on_first_read);
    RUN_TEST(test_publishes_to_humidity_topic_on_first_read);
    RUN_TEST(test_topics_derived_from_prefix);

    return UNITY_END();
}
