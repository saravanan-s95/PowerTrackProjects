#include <xc.h>
#include "main.h"

unsigned int count;
extern unsigned char sec,min,pre_heat_time;
void __interrupt() isr(void)
{
    
    if (TMR2IF == 1)
    {    
        if (++count == 1250) // 1sec
        {
            count = 0;
            
            if(sec != 0)
            {
                sec--;
            }
            else if(sec == 0 && min != 0)
            {
                min = 0;
                sec = 60;
            }
            else if(pre_heat_time != 0)
            {
                pre_heat_time--;
            }
            
        }
        
        TMR2IF = 0;
    }
}