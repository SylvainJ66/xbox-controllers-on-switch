#include "usb.h"

#include <tusb.h>
#include <stdint.h>
#include <stdbool.h>

#include <pico/stdlib.h>
#include <pico/cyw43_arch.h>
#include <pico/multicore.h>
#include <pico/async_context.h>
#include <string.h>

#include "report.h"
#include "usb_log.h"
#include "SwitchDescriptors.h"

#ifdef USB_LOG
void
tud_hid_report_complete_cb(uint8_t instance, uint8_t const *report, uint16_t len)
{
	(void) report;
	(void) len;
	usb_log_report_delivered(instance);
}
#endif

void
usb_core_task()
{
	tusb_init();

	SwitchIdxOutReport r;
	r.idx = 0;
	r.report.buttons = 0;
	r.report.hat = SWITCH_HAT_NOTHING;
	r.report.lx = 0;
	r.report.ly = 0;
	r.report.rx = 0;
	r.report.ry = 0;

	// send empty reports while bluepad32 is still not set
	uint8_t runs =
	        50;  // run for at least 5 seconds sending empty reports, garanteeing host will see the device
	while (runs > 0) {
		if (tud_hid_n_ready(r.idx)) {
			tud_hid_n_report(r.idx, 0, &r.report, sizeof(r.report));
		}
		runs--;
		sleep_ms(100);
	}

	// Last report queued per player. A report is queued only when it
	// changes: a queued report waits for the next host poll, so queuing
	// unchanged reports would make every new input wait one extra poll.
	SwitchOutReport queued[PLAYER_COUNT];
	bool queued_valid[PLAYER_COUNT] = {false};

	while (1) {
		tud_task();
		usb_log_task();
		if (!tud_mounted()) {
			memset(queued_valid, 0, sizeof(queued_valid));
			continue;
		}
		if (tud_suspended()) {
			tud_remote_wakeup();
			continue;
		}

		for (uint8_t player = 0; player < PLAYER_COUNT; player++) {
			if (!tud_hid_n_ready(player)) {
				continue;
			}
			get_global_gamepad_report(player, &r);
			if (queued_valid[player] &&
			    memcmp(&queued[player], &r.report, sizeof(r.report)) == 0) {
				continue;
			}
			tud_hid_n_report(player, 0, &r.report, sizeof(r.report));
			queued[player] = r.report;
			queued_valid[player] = true;
#ifdef USB_LOG
			usb_log_report_sent(player, r.bt_time_us);
#endif
		}
	}
}
