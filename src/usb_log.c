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

void
usb_log_task(void)
{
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
