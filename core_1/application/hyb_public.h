#ifndef HYB_PUBLIC_H
#define HYB_PUBLIC_H

#include "typedef.h"



#define EVENT_SW_ZERO   0x0001
#define EVENT_SW_SPAN   0x0002
#define EVENT_SW_MEMORY 0x0004
#define EVENT_SW_TARE   0x0008
#define EVENT_DISP_SW5  0x0010
#define EVENT_DISP_DATA 0x0020

void save_test(void);
void load_test(void);
void set_core1_req(_UH flg);
_UH get_core1_req(void);
void disp_sw_zero(void);
void disp_sw_span(void);
void disp_sw_memory(void);

B setInitZeroSpandata(void);
void memorySettingExec(void);

#endif /* HYB_PUBLIC_H */

