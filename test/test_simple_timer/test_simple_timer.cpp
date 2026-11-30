#include "Arduino.h"

uint32_t  _mock_millis   = 0;
int       _mock_analog[256] = {};
MockSerial Serial;

#include <unity.h>
#include "../../HomeAutomation/simpleTimer.h"

void setUp()    {}
void tearDown() {}

// ── Duration ──────────────────────────────────────────────────────────────

void test_zero_duration_defaults_to_1000ms() {
    SimpleTimer t(0);
    t.Reset(0);
    TEST_ASSERT_FALSE(t.IsTriggered(999));
    TEST_ASSERT_TRUE(t.IsTriggered(1001));
}

void test_negative_duration_defaults_to_1000ms() {
    SimpleTimer t(-500);
    t.Reset(0);
    TEST_ASSERT_FALSE(t.IsTriggered(999));
    TEST_ASSERT_TRUE(t.IsTriggered(1001));
}

void test_positive_duration_is_respected() {
    SimpleTimer t(500);
    t.Reset(0);
    TEST_ASSERT_FALSE(t.IsTriggered(499));
    TEST_ASSERT_TRUE(t.IsTriggered(501));
}

// ── Trigger boundary ──────────────────────────────────────────────────────

void test_not_triggered_exactly_at_trigger_time() {
    // IsTriggered uses strict '<' so the edge is NOT triggered
    SimpleTimer t(1000);
    t.Reset(0);
    TEST_ASSERT_FALSE(t.IsTriggered(1000));
}

void test_triggered_one_ms_past_trigger_time() {
    SimpleTimer t(1000);
    t.Reset(0);
    TEST_ASSERT_TRUE(t.IsTriggered(1001));
}

// ── Reset advances trigger time ───────────────────────────────────────────

void test_reset_at_nonzero_now_shifts_trigger() {
    SimpleTimer t(1000);
    t.Reset(5000);  // triggerTime = 5000 + 1000 = 6000
    TEST_ASSERT_FALSE(t.IsTriggered(5999));
    TEST_ASSERT_TRUE(t.IsTriggered(6001));
}

void test_second_reset_overrides_first() {
    SimpleTimer t(1000);
    t.Reset(0);     // triggerTime = 1000
    t.Reset(5000);  // triggerTime = 6000
    // The first reset's deadline (1000) is in the past relative to now=6001
    // but the timer was reset, so the new deadline (6000) is what matters
    TEST_ASSERT_FALSE(t.IsTriggered(5999));
    TEST_ASSERT_TRUE(t.IsTriggered(6001));
}

// ── Entry point ───────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    RUN_TEST(test_zero_duration_defaults_to_1000ms);
    RUN_TEST(test_negative_duration_defaults_to_1000ms);
    RUN_TEST(test_positive_duration_is_respected);

    RUN_TEST(test_not_triggered_exactly_at_trigger_time);
    RUN_TEST(test_triggered_one_ms_past_trigger_time);

    RUN_TEST(test_reset_at_nonzero_now_shifts_trigger);
    RUN_TEST(test_second_reset_overrides_first);

    return UNITY_END();
}
