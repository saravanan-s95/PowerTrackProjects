#include <xc.h>

volatile unsigned long system_ticks = 0;

void __interrupt() isr(void)
{
    static unsigned char count = 0;

    if (TMR0IF)
    {
        TMR0 = 6;
        TMR0IF = 0;

        count++;

        /* Timer0 overflow is about 100 us.
           100 overflows make one 10 ms tick. */
        if (count >= 100)
        {
            count = 0;
            system_ticks++;
        }
    }
}
