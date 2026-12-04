#ifndef _USB_LOG_H_
#define _USB_LOG_H_

// Debug builds (cmake -DUSB_LOG=ON) add a USB serial port that carries the
// firmware logs. Release builds compile these to no-ops.
void usb_log_init(void);
void usb_log_task(void);

#ifdef USB_LOG
#include <stdint.h>

// Latency counters, reset every time they are printed.
struct usb_log_stats {
	volatile uint32_t bt_reports[4];      // per player, written by core 1
	volatile uint32_t max_lock_wait_us;   // written by core 1
	volatile uint32_t max_bt_gap_us[4];   // per player, written by core 1
	volatile uint32_t usb_sends;          // written by core 0
	volatile uint64_t sum_bt_to_usb_us;   // written by core 0
	volatile uint32_t max_bt_to_usb_us;   // written by core 0
};
extern struct usb_log_stats usb_log_stats;

void usb_log_hci_init(void);
int usb_log_is_scanning(void);
void usb_log_report_sent(uint8_t player, uint64_t bt_time_us);
void usb_log_report_delivered(uint8_t player);
#endif

#endif
