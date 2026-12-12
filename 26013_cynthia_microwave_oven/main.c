/*
 * File:   main.c
 * Author: Cynthia G
 *
 * Created on December 1, 2026, 8:11 PM
 */


#include <xc.h>
#include "clcd.h"
#include "main.h"
#include "microoven.h"
#include "matrix_keypad.h"
#include "timers.h"

#pragma config WDTE = OFF

unsigned char operational_flag = POWER_ON_SCREEN;
unsigned char reset_flag = RESET_NOTHING;
extern unsigned char sec,min;

static void init_config(void) 
{
    init_clcd();
    init_matrix_keypad();
    
    FAN_DDR = 0;
    FAN = 0;
    
    BUZZER_DDR = 0;
    BUZZER = 0;
            
    init_timer2();
    
    PEIE = 1;
    GIE = 1;
}

void main(void) {
    init_config();
    unsigned char key,start_mode = 0;
    while (1) 
    {
        key = read_matrix_keypad(STATE);
        if(operational_flag == MENU_SCREEN)
        {
           
            if(key == 1)
            {
                clear_screen();
                operational_flag = MICRO_MODE;
                start_mode = 0;
                clcd_print("Power = 900W",LINE2(0));
                __delay_ms(2000);
                clear_screen();
                reset_flag = RESET_MODE;
            }
            else if(key == 2)
            {
                clear_screen();
                start_mode = 0;
                operational_flag = GRILL_MODE;
                reset_flag = RESET_MODE; 
            }
            else if(key == 3)
            {
                clear_screen();
                start_mode = 0;
                operational_flag = CONVECTION_MODE;
                reset_flag = RESET_MODE; 
            }
            else if(key == 4)
            {
                clear_screen();
                operational_flag = START_MODE;
                start_mode = 1;
                reset_flag = RESET_MODE;
            }
        }
        
        if(operational_flag == DISPLAY_TIME)
        {
            if(key == 4)
            {
               
                if(start_mode)
                {
                    sec = sec + 30;
                    
                    if(sec > 59)
                    {
                        min++;
                        sec = sec - 60;
                    }
                }
            }
            else if(key == 5)
            {
                operational_flag = PAUSE;
            }
            else if(key == 6)
            {
                operational_flag = STOP;
            }
        }
        else if(operational_flag == PAUSE)
        {
            if(key == 4)
            {
                FAN = 1;
                TMR2ON = 1;
                operational_flag = DISPLAY_TIME;
            }
        }

        switch(operational_flag)
        {
            case POWER_ON_SCREEN :
            {
                power_on_screen();
                operational_flag = MENU_SCREEN;
                clear_screen();
                break;
            }
            case MENU_SCREEN:
            {
                display_menu_screen();
                break;
            }
            case MICRO_MODE:
            {
                set_time(key,reset_flag);
                break;
            }
            case DISPLAY_TIME :
            {
                display_time();
                break;
            }
            case PAUSE:
            {
                FAN = 0;
                TMR2ON = 0;
                break;
            }
            case STOP:
            {
                FAN = 0;
                TMR2ON = 0;
                clear_screen();
                operational_flag = MENU_SCREEN;
                break;
            }
            case GRILL_MODE:
            {
                set_time(key,reset_flag);
                break;
            }
            case CONVECTION_MODE:
            {
                set_temp(key,reset_flag);
                break;
            }
            case START_MODE:
            {
                heat_food();
                break;
            }
                
            
        }
        reset_flag = RESET_NOTHING;

    }
    return;
}
