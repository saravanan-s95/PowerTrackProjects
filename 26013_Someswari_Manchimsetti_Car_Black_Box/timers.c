#include <xc.h>
#include "timers.h"

void init_timer0(void)
{
    T0CS = 0;
    PSA = 0;

    PS2 = 0;
    PS1 = 0;
    PS0 = 0;

    TMR0 = 6;

    TMR0IF = 0;
    TMR0IE = 1;
    GIE = 1;
}