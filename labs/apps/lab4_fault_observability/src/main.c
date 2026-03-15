#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/__assert.h>

LOG_MODULE_REGISTER(lab4, LOG_LEVEL_INF);

int main(void)
{
	LOG_INF("lab4: started; will trigger an assert in 2 seconds");
	k_sleep(K_SECONDS(2));

	LOG_ERR("lab4: triggering __ASSERT(false, ...)");
	__ASSERT(false, "forced assert for observability practice");

	/* Should not reach here */
	while (1) {
		k_sleep(K_SECONDS(1));
	}
	return 0;
}
