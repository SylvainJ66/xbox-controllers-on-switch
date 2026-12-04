#ifndef _REPORT_H_
#define _REPORT_H_

#include "usb.h"
#include "SwitchDescriptors.h"

#define PLAYER_COUNT 4

void report_init(void);
void set_global_gamepad_report(SwitchIdxOutReport *rpt);
void get_global_gamepad_report(uint8_t player, SwitchIdxOutReport *rpt);

#endif