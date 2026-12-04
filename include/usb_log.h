#ifndef _USB_LOG_H_
#define _USB_LOG_H_

// Debug builds (cmake -DUSB_LOG=ON) add a USB serial port that carries the
// firmware logs. Release builds compile these to no-ops.
void usb_log_init(void);
void usb_log_task(void);

#endif
