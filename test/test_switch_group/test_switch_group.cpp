#include "Arduino.h"

uint32_t  _mock_millis   = 0;
int       _mock_analog[256] = {};
MockSerial Serial;

#include <unity.h>
#include "../../HomeAutomation/switchGroup.h"

static PubSubClient client;

// Shared RF codes — must outlive SwitchGroup (setup stores raw pointers).
static char* on_msgs[]  = { const_cast<char*>("010001"), const_cast<char*>("010010") };
static char* off_msgs[] = { const_cast<char*>("010100"), const_cast<char*>("011000") };

static SwitchGroup* sw = nullptr;

void setUp() {
    client.reset();
    _mock_millis = 0;
    sw = new SwitchGroup(D2, 350, 1, "home/room");
    sw->setup(on_msgs, off_msgs, 2);
}

void tearDown() {
    delete sw;
    sw = nullptr;
}

// ── Topics ────────────────────────────────────────────────────────────────

void test_subscribe_uses_switch_topic() {
    sw->subscribe(client);
    TEST_ASSERT_EQUAL_STRING("home/room/switch", client.subscribed[0].c_str());
}

// ── Default state ─────────────────────────────────────────────────────────

void test_switch_status_defaults_false() {
    TEST_ASSERT_FALSE(sw->getSwitchStatus(1));
    TEST_ASSERT_FALSE(sw->getSwitchStatus(2));
}

void test_get_status_zero_index_returns_false() {
    // Switch numbers are 1-based; 0 is out of bounds
    TEST_ASSERT_FALSE(sw->getSwitchStatus(0));
}

void test_get_status_beyond_range_returns_false() {
    TEST_ASSERT_FALSE(sw->getSwitchStatus(3));
}

// ── turnOnSwitch ──────────────────────────────────────────────────────────

void test_turn_on_switch_sets_status_true() {
    sw->turnOnSwitch(1);
    TEST_ASSERT_TRUE(sw->getSwitchStatus(1));
}

void test_turn_on_already_on_is_idempotent() {
    sw->turnOnSwitch(1);
    sw->turnOnSwitch(1);  // second call must not toggle it back off
    TEST_ASSERT_TRUE(sw->getSwitchStatus(1));
}

// ── turnOffSwitch ─────────────────────────────────────────────────────────

void test_turn_off_switch_sets_status_false() {
    sw->turnOnSwitch(1);
    sw->turnOffSwitch(1);
    TEST_ASSERT_FALSE(sw->getSwitchStatus(1));
}

void test_turn_off_already_off_is_idempotent() {
    sw->turnOffSwitch(1);  // already off — must not toggle it on
    TEST_ASSERT_FALSE(sw->getSwitchStatus(1));
}

// ── processMessage ────────────────────────────────────────────────────────

void test_process_message_ignores_wrong_topic() {
    bool flags[] = { true, true };
    bool before1 = sw->getSwitchStatus(1);
    bool before2 = sw->getSwitchStatus(2);
    sw->processMessage(client, "home/other/topic", "1", flags);
    TEST_ASSERT_EQUAL(before1, sw->getSwitchStatus(1));
    TEST_ASSERT_EQUAL(before2, sw->getSwitchStatus(2));
}

// ── Entry point ───────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    RUN_TEST(test_subscribe_uses_switch_topic);

    RUN_TEST(test_switch_status_defaults_false);
    RUN_TEST(test_get_status_zero_index_returns_false);
    RUN_TEST(test_get_status_beyond_range_returns_false);

    RUN_TEST(test_turn_on_switch_sets_status_true);
    RUN_TEST(test_turn_on_already_on_is_idempotent);

    RUN_TEST(test_turn_off_switch_sets_status_false);
    RUN_TEST(test_turn_off_already_off_is_idempotent);

    RUN_TEST(test_process_message_ignores_wrong_topic);

    return UNITY_END();
}
