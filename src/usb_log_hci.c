#include "usb_log.h"

#ifdef USB_LOG

// Separate from usb_log.c: BTstack and TinyUSB headers both define
// hid_report_type_t.
#include <btstack.h>
#include <pico/stdlib.h>
#include <stdio.h>
#include <uni.h>

static btstack_packet_callback_registration_t hci_event_registration;

static void
hci_event_handler(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size)
{
	(void) channel;
	(void) size;
	if (packet_type != HCI_EVENT_PACKET) {
		return;
	}
	switch (hci_event_packet_get_type(packet)) {
	case HCI_EVENT_MODE_CHANGE:
		printf("[%u ms] bt: mode change handle 0x%04x mode %u (0 active, 2 sniff) interval %u slots\n",
		       to_ms_since_boot(get_absolute_time()), hci_event_mode_change_get_handle(packet),
		       hci_event_mode_change_get_mode(packet), hci_event_mode_change_get_interval(packet));
		break;
	case HCI_EVENT_ROLE_CHANGE:
		printf("[%u ms] bt: role change role %u\n", to_ms_since_boot(get_absolute_time()),
		       hci_event_role_change_get_role(packet));
		break;
	default:
		break;
	}
}

void
usb_log_hci_init(void)
{
	hci_event_registration.callback = &hci_event_handler;
	hci_add_event_handler(&hci_event_registration);
}

int
usb_log_is_scanning(void)
{
	return uni_bt_is_scanning();
}

#endif
