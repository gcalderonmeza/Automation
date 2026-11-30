#include "Arduino.h"

uint32_t  _mock_millis   = 0;
int       _mock_analog[256] = {};
MockSerial Serial;

#include <unity.h>
#include "../../HomeAutomation/lightSensor.h"

static PubSubClient client;
// LightSensor(pin, threshold, topicPrefix)
static const int LIGHT_PIN = 0;

void setUp() {
    client.reset();
    _mock_millis = 0;
    memset(_mock_analog, 0, sizeof(_mock_analog));
}
void tearDown() {}

// ── Arm / disarm ──────────────────────────────────────────────────────────

void test_starts_armed_by_default() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    TEST_ASSERT_TRUE(ls.IsArmed());
}

void test_disarm_clears_armed() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.Disarm();
    TEST_ASSERT_FALSE(ls.IsArmed());
}

void test_arm_after_disarm_restores_armed() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.Disarm();
    ls.Arm();
    TEST_ASSERT_TRUE(ls.IsArmed());
}

// ── Threshold ─────────────────────────────────────────────────────────────

void test_set_threshold_accepts_valid_value() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    int result = ls.SetThreshold(70);
    TEST_ASSERT_EQUAL(70, result);
}

void test_set_threshold_rejects_negative() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    int result = ls.SetThreshold(-1);
    TEST_ASSERT_EQUAL(50, result);  // unchanged
}

void test_set_threshold_rejects_over_100() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    int result = ls.SetThreshold(101);
    TEST_ASSERT_EQUAL(50, result);  // unchanged
}

// ── IsOverThreshold ───────────────────────────────────────────────────────

void test_is_over_threshold_false_before_first_read() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    // lastLightValue starts at -10000; 50 < -10000 is false
    TEST_ASSERT_FALSE(ls.IsOverThreshold());
}

void test_is_over_threshold_true_after_high_reading() {
    // analog=330 → map(330, 0, 330, 0, 100) = 100; threshold=50 → 50 < 100
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 301;  // past the 300 ms check interval
    ls.loop(client);
    TEST_ASSERT_TRUE(ls.IsOverThreshold());
}

void test_is_over_threshold_false_when_disarmed() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 301;
    ls.loop(client);
    ls.Disarm();
    TEST_ASSERT_FALSE(ls.IsOverThreshold());
}

void test_is_over_threshold_with_gap() {
    // threshold=50, gap=1.5 → need lastLightValue > 75
    // analog=330 → mapped value=100 → 50*1.5=75 < 100 → true
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 301;
    ls.loop(client);
    TEST_ASSERT_TRUE(ls.IsOverThreshold(1.5f));
}

// ── loop / interval ───────────────────────────────────────────────────────

void test_no_publish_before_interval() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 100;  // less than 300 ms interval
    ls.loop(client);
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

void test_loop_publishes_to_light_value_topic() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    set_analog(LIGHT_PIN, 165);  // map(165, 0, 330, 0, 100) = 50
    _mock_millis = 301;
    ls.loop(client);
    bool found = false;
    for (const auto& c : client.published)
        if (c.topic == "home/test/light/value") found = true;
    TEST_ASSERT_TRUE(found);
}

void test_report_threshold_publishes_to_correct_topic() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.ReportThreshold(client);
    bool found = false;
    for (const auto& c : client.published)
        if (c.topic == "home/test/light/currentThreshold") found = true;
    TEST_ASSERT_TRUE(found);
}

void test_disarmed_loop_does_not_publish() {
    LightSensor ls(LIGHT_PIN, 50, "home/test");
    ls.Disarm();
    set_analog(LIGHT_PIN, 330);
    _mock_millis = 301;
    ls.loop(client);
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

// ── Entry point ───────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    RUN_TEST(test_starts_armed_by_default);
    RUN_TEST(test_disarm_clears_armed);
    RUN_TEST(test_arm_after_disarm_restores_armed);

    RUN_TEST(test_set_threshold_accepts_valid_value);
    RUN_TEST(test_set_threshold_rejects_negative);
    RUN_TEST(test_set_threshold_rejects_over_100);

    RUN_TEST(test_is_over_threshold_false_before_first_read);
    RUN_TEST(test_is_over_threshold_true_after_high_reading);
    RUN_TEST(test_is_over_threshold_false_when_disarmed);
    RUN_TEST(test_is_over_threshold_with_gap);

    RUN_TEST(test_no_publish_before_interval);
    RUN_TEST(test_loop_publishes_to_light_value_topic);
    RUN_TEST(test_report_threshold_publishes_to_correct_topic);
    RUN_TEST(test_disarmed_loop_does_not_publish);

    return UNITY_END();
}
