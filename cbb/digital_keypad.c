#include <xc.h>
#include "digital_keypad.h"

void init_digital_keypad(void)
{
    /* Set Keypad Port as input */
    KEYPAD_PORT_DDR = KEYPAD_PORT_DDR | INPUT_LINES;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once = 1;
    unsigned int delay = 0;

    if (mode == LEVEL_DETECTION)
    {
        return KEYPAD_PORT & INPUT_LINES;
    }
    else
    {
        if (((KEYPAD_PORT & INPUT_LINES) != ALL_RELEASED) && once)
        {
            once = 0;
            delay = 0;
            return KEYPAD_PORT & INPUT_LINES;
        }
        else if ((KEYPAD_PORT & INPUT_LINES) == ALL_RELEASED)
        {
            once = 1;
            delay = 0;
        }
        if ((KEYPAD_PORT & INPUT_LINES) == SW4 || (KEYPAD_PORT & INPUT_LINES) == SW5)
        {
            delay++;

            if (delay > 200)
            {
                delay = 0;

                if ((KEYPAD_PORT & INPUT_LINES) == SW4)
                    return L_SW4;
                else
                    return L_SW5;
            }
        }
    }

    return ALL_RELEASED;
}