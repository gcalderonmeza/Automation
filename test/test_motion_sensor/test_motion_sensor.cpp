#include "Arduino.h"

uint32_t  _mock_millis   = 0;
int       _mock_analog[256] = {};
MockSerial Serial;

#include <unity.h>
#include "../../HomeAutomation/MotionSensor.h"

static PubSubClient client;
static const uint8_t MOTION_PIN = 2;
static const uint8_t LED_PIN    = 4;

void setUp() {
    client.reset();
    _mock_millis = 0;
}
void tearDown() {}

// ── Topic construction ────────────────────────────────────────────────────

void test_subscribe_uses_base_topic() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.subscribe(client);
    TEST_ASSERT_EQUAL_STRING("home/room/motion", client.subscribed[0].c_str());
}

void test_process_message_ignores_wrong_topic() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.processMessage(client, "home/other/topic", "1");
    TEST_ASSERT_EQUAL(0, (int)client.published.size());
}

// ── Arm / disarm ──────────────────────────────────────────────────────────

void test_change_status_arm_sets_armed() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.processMessage(client, "home/room/motion", "1");
    TEST_ASSERT_TRUE(m.armed());
}

void test_change_status_disarm_clears_armed() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.processMessage(client, "home/room/motion", "1");  // arm first
    client.reset();
    m.processMessage(client, "home/room/motion", "0");
    TEST_ASSERT_FALSE(m.armed());
}

// ── reportStatus ──────────────────────────────────────────────────────────

void test_report_status_armed_publishes_armed_label() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.processMessage(client, "home/room/motion", "1");
    client.reset();
    m.reportStatus(client);
    TEST_ASSERT_TRUE(client.wasPublished("home/room/motion/status", "Armed"));
}

void test_report_status_not_armed_publishes_not_armed_label() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.reportStatus(client);
    TEST_ASSERT_TRUE(client.wasPublished("home/room/motion/status", "Not Armed"));
}

void test_report_status_no_motion_publishes_no_motion() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.reportStatus(client);
    TEST_ASSERT_TRUE(client.wasPublished("home/room/motion/notification", "NO MOTION"));
}

// ── detectsMovement ───────────────────────────────────────────────────────

void test_detects_movement_when_armed_sets_triggered() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.processMessage(client, "home/room/motion", "1");
    m.detectsMovement();
    TEST_ASSERT_TRUE(m.triggered());
}

void test_detects_movement_when_not_armed_does_nothing() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    // armed = false by default
    m.detectsMovement();
    TEST_ASSERT_FALSE(m.triggered());
}

// ── loop ─────────────────────────────────────────────────────────────────

void test_loop_publishes_motion_detected_on_first_trigger() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.setup();
    m.processMessage(client, "home/room/motion", "1");
    m.detectsMovement();
    client.reset();
    m.loop(client);
    TEST_ASSERT_TRUE(client.wasPublished("home/room/motion/notification", "MOTION DETECTED"));
}

void test_loop_clears_motion_after_500ms() {
    Motion m(MOTION_PIN, LED_PIN, "home/room");
    m.setup();
    m.processMessage(client, "home/room/motion", "1");
    m.detectsMovement();
    // First loop fires MOTION DETECTED and records lastMotionTriggered = 0
    m.loop(client);
    client.reset();
    // Advance past the 500 ms hold window
    _mock_millis = 501;
    m.loop(client);
    TEST_ASSERT_TRUE(client.wasPublished("home/room/motion/notification", "NO MOTION"));
}

// ── Entry point ───────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    RUN_TEST(test_subscribe_uses_base_topic);
    RUN_TEST(test_process_message_ignores_wrong_topic);

    RUN_TEST(test_change_status_arm_sets_armed);
    RUN_TEST(test_change_status_disarm_clears_armed);

    RUN_TEST(test_report_status_armed_publishes_armed_label);
    RUN_TEST(test_report_status_not_armed_publishes_not_armed_label);
    RUN_TEST(test_report_status_no_motion_publishes_no_motion);

    RUN_TEST(test_detects_movement_when_armed_sets_triggered);
    RUN_TEST(test_detects_movement_when_not_armed_does_nothing);

    RUN_TEST(test_loop_publishes_motion_detected_on_first_trigger);
    RUN_TEST(test_loop_clears_motion_after_500ms);

    return UNITY_END();
}
