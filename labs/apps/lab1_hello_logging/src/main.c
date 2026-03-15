#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

LOG_MODULE_REGISTER(lab1, LOG_LEVEL_INF);

int main(void)
{
	printk("lab1: printk says hello\n");
	LOG_INF("lab1: LOG_INF says hello");

	int i = 0;
	while (1) {
		LOG_INF("lab1: tick %d", i++);
		k_sleep(K_SECONDS(1));
	}
	return 0;
}
