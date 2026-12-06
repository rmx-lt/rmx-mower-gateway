/* Host tests of the flow thresholds (wiki Mower-Protocol §14.4, F-REQ-002, DEC-002). */
#include "unity.h"
#include "../../components/features/modem_bridge/impl/flow_control/src/flow_threshold.c"

#define CAP 8192u

void setUp(void) {}
void tearDown(void) {}

static flow_action_t step(flow_threshold_t *t, size_t free_bytes)
{
    flow_action_t a = flow_threshold_decide(t, free_bytes);
    flow_threshold_applied(t, a);
    return a;
}

static void test_init_rejects_small_capacity(void)
{
    flow_threshold_t t;
    TEST_ASSERT_FALSE(flow_threshold_init(&t, 0));
    TEST_ASSERT_FALSE(flow_threshold_init(&t, 4096)); /* the thresholds would overlap */
    TEST_ASSERT_TRUE(flow_threshold_init(&t, 4097));
    TEST_ASSERT_FALSE(flow_threshold_init(NULL, CAP));
}

static void test_pause_at_2048_or_less(void)
{
    flow_threshold_t t;
    flow_threshold_init(&t, CAP);
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, CAP));
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, 2049));
    TEST_ASSERT_EQUAL(FLOW_PAUSE, step(&t, 2048));
    flow_threshold_init(&t, CAP);
    TEST_ASSERT_EQUAL(FLOW_PAUSE, step(&t, 0));
}

static void test_no_repeat_and_nothing_in_between(void)
{
    flow_threshold_t t;
    flow_threshold_init(&t, CAP);
    TEST_ASSERT_EQUAL(FLOW_PAUSE, step(&t, 2000));
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, 1000)); /* already paused */
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, 2049));
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, 4095)); /* between: no RESUME */
}

static void test_resume_at_half_empty(void)
{
    flow_threshold_t t;
    flow_threshold_init(&t, CAP);
    step(&t, 100);
    TEST_ASSERT_EQUAL(FLOW_RESUME, step(&t, CAP / 2));
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, CAP)); /* already running */
    TEST_ASSERT_EQUAL(FLOW_PAUSE, step(&t, 2048)); /* and it can pause again */
    TEST_ASSERT_EQUAL(FLOW_RESUME, step(&t, CAP));
}

static void test_resume_boundary(void)
{
    flow_threshold_t t;
    flow_threshold_init(&t, CAP);
    step(&t, 0);
    TEST_ASSERT_EQUAL(FLOW_NONE, step(&t, CAP / 2 - 1));
    TEST_ASSERT_EQUAL(FLOW_RESUME, step(&t, CAP / 2));
}

static void test_failed_send_is_retried(void)
{
    flow_threshold_t t;
    flow_threshold_init(&t, CAP);
    TEST_ASSERT_EQUAL(FLOW_PAUSE, flow_threshold_decide(&t, 10)); /* send failed: not applied */
    TEST_ASSERT_EQUAL(FLOW_PAUSE, flow_threshold_decide(&t, 10)); /* decided again */
    flow_threshold_applied(&t, FLOW_PAUSE);
    TEST_ASSERT_EQUAL(FLOW_NONE, flow_threshold_decide(&t, 10));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_rejects_small_capacity);
    RUN_TEST(test_pause_at_2048_or_less);
    RUN_TEST(test_no_repeat_and_nothing_in_between);
    RUN_TEST(test_resume_at_half_empty);
    RUN_TEST(test_resume_boundary);
    RUN_TEST(test_failed_send_is_retried);
    return UNITY_END();
}
