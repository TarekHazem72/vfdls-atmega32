/* timer.h for the HMI ECU -- drop-in replacement for the empty file in the repo.
 * Derived from what hmi-ecu/timer.c and HMI.c actually use. */

#ifndef TIMER_H_
#define TIMER_H_

#include "std_types.h"

/* Clock select values match the CS bits in TCCR0/TCCR1/TCCR2 */
typedef enum
{
	NO_CLOCK, F_CPU_CLOCK, F_CPU_8, F_CPU_64, F_CPU_256, F_CPU_1024
} Timer_ClockType;

typedef enum
{
	TIMER0_ID, TIMER1_ID, TIMER2_ID
} Timer_ID_Type;

typedef enum
{
	TIMER_MODE_NORMAL, TIMER_MODE_CTC
} Timer_ModeType;

typedef struct
{
	Timer_ID_Type     timer_ID;
	Timer_ModeType    timer_Mode;
	Timer_ClockType   timer_Clock;
	uint16            timer_InitialValue;
	uint16            timer_CompareMatchValue;
} Timer_ConfigType;

void Timer_init(const Timer_ConfigType *Config_Ptr);
void Timer_deInit(Timer_ID_Type timer_ID);
void Timer_setCallBack(void (*a_ptr)(void), Timer_ID_Type timer_ID);

#endif /* TIMER_H_ */
