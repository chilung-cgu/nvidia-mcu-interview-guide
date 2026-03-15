#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(lab3, LOG_LEVEL_INF);

K_MSGQ_DEFINE(msgq, sizeof(uint32_t), 8, 4);

static struct k_sem data_sem;

static atomic_t produced;
static atomic_t consumed;
static atomic_t dropped;

#define STACK_SIZE 1024
#define PRODUCER_PRIO 3
#define CONSUMER_PRIO 3
#define MONITOR_PRIO 5

K_THREAD_STACK_DEFINE(producer_stack, STACK_SIZE);
K_THREAD_STACK_DEFINE(consumer_stack, STACK_SIZE);
K_THREAD_STACK_DEFINE(monitor_stack, STACK_SIZE);

static struct k_thread producer_thread;
static struct k_thread consumer_thread;
static struct k_thread monitor_thread;

static void producer(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);

	uint32_t v = 0;
	while (1) {
		v++;
		if (k_msgq_put(&msgq, &v, K_NO_WAIT) == 0) {
			atomic_inc(&produced);
			k_sem_give(&data_sem);
		} else {
			atomic_inc(&dropped);
		}
		k_sleep(K_MSEC(200));
	}
}

static void consumer(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);

	uint32_t v;
	while (1) {
		k_sem_take(&data_sem, K_FOREVER);
		if (k_msgq_get(&msgq, &v, K_NO_WAIT) == 0) {
			atomic_inc(&consumed);
			LOG_INF("consumer got v=%u", v);
		}
	}
}

static void monitor(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);

	while (1) {
		k_sleep(K_SECONDS(2));
		LOG_INF("stats: produced=%d consumed=%d dropped=%d", atomic_get(&produced), atomic_get(&consumed), atomic_get(&dropped));
	}
}

int main(void)
{
	k_sem_init(&data_sem, 0, 8);

	k_thread_create(&producer_thread, producer_stack, STACK_SIZE,
			producer, NULL, NULL, NULL,
			PRODUCER_PRIO, 0, K_NO_WAIT);
	k_thread_name_set(&producer_thread, "producer");

	k_thread_create(&consumer_thread, consumer_stack, STACK_SIZE,
			consumer, NULL, NULL, NULL,
			CONSUMER_PRIO, 0, K_NO_WAIT);
	k_thread_name_set(&consumer_thread, "consumer");

	k_thread_create(&monitor_thread, monitor_stack, STACK_SIZE,
			monitor, NULL, NULL, NULL,
			MONITOR_PRIO, 0, K_NO_WAIT);
	k_thread_name_set(&monitor_thread, "monitor");

	LOG_INF("lab3: started");
	return 0;
}
