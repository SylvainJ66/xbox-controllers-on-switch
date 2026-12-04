#include "usb_log.h"

#ifdef USB_LOG

#include <pico/stdio/driver.h>
#include <pico/stdlib.h>
#include <pico/util/queue.h>
#include <tusb.h>

// Bluepad32 logs from core 1 while TinyUSB runs on core 0, and TinyUSB is
// not thread safe. Core 1 only fills this queue, core 0 drains it to CDC.
static queue_t log_queue;

static void
queue_out_chars(const char *buf, int len)
{
	for (int i = 0; i < len; i++) {
		queue_try_add(&log_queue, &buf[i]);
	}
}

static stdio_driver_t queue_driver = {
	.out_chars = queue_out_chars,
#if PICO_STDIO_ENABLE_CRLF_SUPPORT
	.crlf_enabled = true,
#endif
};

void
usb_log_init(void)
{
	queue_init(&log_queue, sizeof(char), 8192);
	stdio_set_driver_enabled(&queue_driver, true);
}

struct usb_log_stats usb_log_stats;

// Bluetooth reception time of the report queued for each player, until the
// host reads it.
static uint64_t queued_bt_time_us[4];

void
usb_log_report_sent(uint8_t player, uint64_t bt_time_us)
{
	queued_bt_time_us[player] = bt_time_us;
}

void
usb_log_report_delivered(uint8_t player)
{
	uint64_t bt_time_us = queued_bt_time_us[player];
	queued_bt_time_us[player] = 0;
	if (bt_time_us == 0) {
		return;
	}
	uint32_t delay = time_us_64() - bt_time_us;
	usb_log_stats.usb_sends++;
	usb_log_stats.sum_bt_to_usb_us += delay;
	if (delay > usb_log_stats.max_bt_to_usb_us)
		usb_log_stats.max_bt_to_usb_us = delay;
}

static void
print_stats(void)
{
	static uint64_t next_print_us;
	uint64_t now = time_us_64();
	if (now < next_print_us) {
		return;
	}
	next_print_us = now + 5000000;
	uint32_t sends = usb_log_stats.usb_sends;
	printf("[%u ms] stats 5s: bt reports p1 %u p2 %u, max bt gap p1 %u ms p2 %u ms, "
	       "usb reads %u, bt->usb read avg %u us max %u us, max lock wait %u us, scanning %d\n",
	       (uint32_t) (now / 1000), usb_log_stats.bt_reports[0], usb_log_stats.bt_reports[1],
	       usb_log_stats.max_bt_gap_us[0] / 1000, usb_log_stats.max_bt_gap_us[1] / 1000, sends,
	       sends ? (uint32_t) (usb_log_stats.sum_bt_to_usb_us / sends) : 0,
	       usb_log_stats.max_bt_to_usb_us, usb_log_stats.max_lock_wait_us, usb_log_is_scanning());
	usb_log_stats = (struct usb_log_stats){0};
}

void
usb_log_task(void)
{
	print_stats();
	if (!tud_cdc_connected()) {
		return;
	}
	char c;
	while (tud_cdc_write_available() > 0 && queue_try_remove(&log_queue, &c)) {
		tud_cdc_write_char(c);
	}
	tud_cdc_write_flush();
}

void
tud_mount_cb(void)
{
	printf("[%u ms] usb: mounted\n", to_ms_since_boot(get_absolute_time()));
}

void
tud_umount_cb(void)
{
	printf("[%u ms] usb: unmounted\n", to_ms_since_boot(get_absolute_time()));
}

void
tud_suspend_cb(bool remote_wakeup_en)
{
	printf("[%u ms] usb: suspended, remote wakeup %d\n",
	       to_ms_since_boot(get_absolute_time()), remote_wakeup_en);
}

void
tud_resume_cb(void)
{
	printf("[%u ms] usb: resumed\n", to_ms_since_boot(get_absolute_time()));
}

#else

void
usb_log_init(void)
{
}

void
usb_log_task(void)
{
}

#endif
