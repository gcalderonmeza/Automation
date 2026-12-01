#include "Arduino.h"

uint32_t  _mock_millis   = 0;
int       _mock_analog[256] = {};
MockSerial Serial;

#include <unity.h>
#include "../../HomeAutomation/lightSensor.h"

static PubSubClient client;
static const int LIGHT_PIN = 0;

// baseTopic = topicPrefix + "/light" = "home/test/light"
static const char* BASE_TOPIC = "home/test/light";

void setUp() {
    client.reset();
    _mock_millis = 0;
    memset(_mock_analog, 0, sizeof(_mock_analog));
}
void tearDown() {}

// ── loop / interval ───────────────────────────────────────────────────────

void test_no_publish_before_interval() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 100;  // less than 300 ms interval
    ls.loop(client);
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

void test_loop_publishes_to_light_value_topic_after_interval() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 165);
    _mock_millis = 301;
    ls.loop(client);
    bool found = false;
    for (const auto& c : client.published)
        if (c.topic == "home/test/light/value") found = true;
    TEST_ASSERT_TRUE(found);
}

void test_loop_publishes_again_when_value_changes() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    // First read
    set_analog(LIGHT_PIN, 165);
    _mock_millis = 301;
    ls.loop(client);
    client.reset();
    // Second read with a different analog value
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 602;
    ls.loop(client);
    bool found = false;
    for (const auto& c : client.published)
        if (c.topic == "home/test/light/value") found = true;
    TEST_ASSERT_TRUE(found);
}

void test_loop_does_not_publish_when_value_unchanged() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 165);
    _mock_millis = 301;
    ls.loop(client);  // first read sets lastLightValue
    client.reset();
    // Same analog value → no change → no publish
    _mock_millis = 602;
    ls.loop(client);
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

// ── processMessage — light control mode ──────────────────────────────────

void test_process_message_turn_on_publishes_mode() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.processMessage(client, BASE_TOPIC, "TurnLightOn");
    TEST_ASSERT_TRUE(client.wasPublished("/mode", "Light on"));
}

void test_process_message_turn_off_publishes_mode() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.processMessage(client, BASE_TOPIC, "TurnLightOff");
    TEST_ASSERT_TRUE(client.wasPublished("/mode", "Light off"));
}

void test_process_message_control_by_light_publishes_mode() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.processMessage(client, BASE_TOPIC, "ControlByLight");
    TEST_ASSERT_TRUE(client.wasPublished("/mode", "Control by light"));
}

void test_process_message_publishes_armed_status() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.processMessage(client, BASE_TOPIC, "TurnLightOn");
    TEST_ASSERT_TRUE(client.wasPublished("/status", "Armed"));
}

void test_process_message_ignores_wrong_topic() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.processMessage(client, "home/other/topic", "TurnLightOn");
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

// ── Entry point ───────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    RUN_TEST(test_no_publish_before_interval);
    RUN_TEST(test_loop_publishes_to_light_value_topic_after_interval);
    RUN_TEST(test_loop_publishes_again_when_value_changes);
    RUN_TEST(test_loop_does_not_publish_when_value_unchanged);

    RUN_TEST(test_process_message_turn_on_publishes_mode);
    RUN_TEST(test_process_message_turn_off_publishes_mode);
    RUN_TEST(test_process_message_control_by_light_publishes_mode);
    RUN_TEST(test_process_message_publishes_armed_status);
    RUN_TEST(test_process_message_ignores_wrong_topic);

    return UNITY_END();
}
