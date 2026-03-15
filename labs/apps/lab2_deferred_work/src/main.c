#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(lab2, LOG_LEVEL_INF);

static struct k_work work_item;
static struct k_timer tick_timer;

static atomic_t timer_fired;
static atomic_t work_ran;
static atomic_t last_cb_in_isr;

static void work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	int fired = atomic_get(&timer_fired);
	int ran = atomic_inc(&work_ran) + 1;
	int in_isr = atomic_get(&last_cb_in_isr);

	LOG_INF("work_handler: work_ran=%d (timer_fired=%d, last_cb_in_isr=%d)", ran, fired, in_isr);
}

static void timer_expiry(struct k_timer *timer)
{
	ARG_UNUSED(timer);

	atomic_inc(&timer_fired);
	atomic_set(&last_cb_in_isr, k_is_in_isr() ? 1 : 0);

	/*
	 * Keep callbacks short: do minimal work here, defer the heavy work.
	 * This is the pattern you want when the callback runs in a time-critical
	 * context (potentially ISR).
	 */
	k_work_submit(&work_item);
}

int main(void)
{
	k_work_init(&work_item, work_handler);
	k_timer_init(&tick_timer, timer_expiry, NULL);
	k_timer_start(&tick_timer, K_MSEC(200), K_MSEC(500));

	LOG_INF("lab2: started; watch counts and last_cb_in_isr");

	while (1) {
		k_sleep(K_SECONDS(5));
		LOG_INF("summary: timer_fired=%d work_ran=%d", atomic_get(&timer_fired), atomic_get(&work_ran));
	}
	return 0;
}
