#include "report.h"

#include <pico/critical_section.h>
#include <pico/time.h>

#include "usb_log.h"

// One report per player. Core 1 writes them as controller data arrives and
// core 0 reads them to send each player's report on its own HID interface.
static SwitchIdxOutReport player_reports[PLAYER_COUNT];
static critical_section_t player_reports_lock;

void report_init(void) {
    critical_section_init(&player_reports_lock);
    for (uint8_t player = 0; player < PLAYER_COUNT; player++) {
        player_reports[player].idx = player;
        player_reports[player].report.hat = SWITCH_HAT_NOTHING;
        player_reports[player].report.lx = SWITCH_JOYSTICK_MID;
        player_reports[player].report.ly = SWITCH_JOYSTICK_MID;
        player_reports[player].report.rx = SWITCH_JOYSTICK_MID;
        player_reports[player].report.ry = SWITCH_JOYSTICK_MID;
    }
}

void set_global_gamepad_report(SwitchIdxOutReport *src) {
    if (!src || src->idx >= PLAYER_COUNT) {
        return;
    }

#ifdef USB_LOG
    uint64_t wait_start = time_us_64();
#endif
    critical_section_enter_blocking(&player_reports_lock);
#ifdef USB_LOG
    uint32_t wait = time_us_64() - wait_start;
    if (wait > usb_log_stats.max_lock_wait_us)
        usb_log_stats.max_lock_wait_us = wait;
#endif
    player_reports[src->idx] = *src;
    critical_section_exit(&player_reports_lock);
}

void get_global_gamepad_report(uint8_t player, SwitchIdxOutReport *dest) {
    critical_section_enter_blocking(&player_reports_lock);
    *dest = player_reports[player];
    critical_section_exit(&player_reports_lock);
}
