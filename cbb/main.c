/*
 * File:   main.c
 * Author: Cynthia G
 *
 * Created on 6 November, 2026, 12:07 PM
 */


#include <xc.h>
#include "clcd.h"
#include "digital_keypad.h"
#include "adc.h"
#include "i2c.h"
#include "ds1307.h"
#include "external_eeprom.h"
#include "timers.h"
#include "uart.h"
#include "cbb.h"
#include <string.h>

#pragma config WDTE = OFF
extern unsigned char long_press_key;

static void init_config(void) 
{
    init_clcd();
    init_digital_keypad();
    init_i2c(100000);
    init_uart(9600);
    init_adc();
    init_ds1307();
    init_timer2();
    
    GIE = 1;
    PEIE = 1;
}

void main(void) 
{
    init_config();
    
    unsigned char key,gr = 0;
    unsigned char *gear[] = {"G1","G2","G3","G4","GN","GR"};
    unsigned screen_flag = DASHBOARD_SCREEN;
    unsigned char reset_flag = RESET_NOTHING;
    unsigned int speed;
    unsigned char event[3] = "ON";
    unsigned char menu_pos = 0;
    
    while (1) 
    {
        //store the event
        
        //reading potentiometer values
        speed = (read_adc(CHANNEL0) / 10);
        
        if(speed > 100)
        {
            speed = 99;
        }
        //read key
        key = read_digital_keypad(STATE);
        
        static unsigned int sw5_delay = 0;
        static unsigned char sw5_long_press = 0;
        unsigned char level_key;

        level_key = read_digital_keypad(LEVEL_DETECTION);

        if(screen_flag != MAIN_MENU_SCREEN && screen_flag != DASHBOARD_SCREEN && screen_flag != PASSWORD_SCREEN)
        {
            if(level_key == SW5)
            {
                if(sw5_delay < 30)
                    sw5_delay++;

                if(sw5_delay >= 30 && sw5_long_press == 0)
                {
                    sw5_long_press = 1;
                    long_press_key = L_SW5;
                }
            }
            else
            {
                sw5_delay = 0;
                sw5_long_press = 0;
            }
        }
        else
        {
            sw5_delay = 0;
            sw5_long_press = 0;
        }
        if(key == SW1)
        {
            //increment gear
            if(gr < 5)
                gr++;
            
            strcpy(event,gear[gr]);
            
            //store time event speed
            log_car_event(event,speed);
            
        }
        else if(key == SW2)
        {
            //decrement gear
            if(gr > 0)
                gr--;
            
            strcpy(event,gear[gr]);
        }
        else if(key == SW3)
        {
            //collision
            strcpy(event,"C ");
            //store time event speed
            log_car_event(event,speed);
        }
        
        if((key == SW4 || key == SW5) && screen_flag == DASHBOARD_SCREEN)
        {
            screen_flag = PASSWORD_SCREEN;
            //clear display
            clear_display();
            clcd_print("ENTER PASSWORD",LINE1(0));
            
            //cursor blink
            clcd_write(0xC6, INST_MODE);
            __delay_us(100);
            
            clcd_write(DISP_ON_AND_CURSOR_ON , INST_MODE);
            __delay_us(100);
            //start timer
            TMR2ON = 1;
            reset_flag = RESET_PASSWORD;
            
        }
        else if(screen_flag != MAIN_MENU_SCREEN && screen_flag != DASHBOARD_SCREEN && screen_flag != PASSWORD_SCREEN &&  long_press_key == L_SW5)
        {
            long_press_key = 0;
            screen_flag = MAIN_MENU_SCREEN;
            reset_flag = RESET_MENU;
            clear_display();
        }
        else if(screen_flag == MAIN_MENU_SCREEN && long_press_key == L_SW4)
        {
            long_press_key = 0;
            switch(menu_pos)
            {
                case 0:
                    screen_flag = VIEW_LOG_SCREEN;
                    reset_flag = RESET_VIEW_LOG;
                    break;

                case 1:
                    screen_flag = CLEAR_LOG_SCREEN;
                    break;

                case 2:
                    screen_flag = DOWNLOAD_LOG_SCREEN;
                    break;

                case 3:
                    screen_flag = SET_TIME_SCREEN;
                    reset_flag = RESET_MENU;
                    break;

                case 4:
                    screen_flag = CHANGE_PASSWORD_SCREEN;
                    reset_flag = RESET_MENU;
                    break;
            }

            clear_display();
        }
        
        else if(screen_flag == MAIN_MENU_SCREEN && long_press_key == L_SW5)
        {
            long_press_key = 0;
            screen_flag = DASHBOARD_SCREEN;
            clear_display();
        }
        
        
        switch(screen_flag)
        {
            case DASHBOARD_SCREEN :
            {
                display_dashboard(event,speed);
                break;
            }
            case PASSWORD_SCREEN :
            {
                switch(check_password(key,reset_flag))
                {
                    case RETURN_BACK:
                    {
                        screen_flag = DASHBOARD_SCREEN;
                        TMR2ON = 0;
                        
                        clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                        __delay_us(100);
                        break;
                    }
                    case LOGIN_SUCCESS :
                    {
                        screen_flag = MAIN_MENU_SCREEN;
                        reset_flag = RESET_MENU;
                        
                        clear_display();
                        
                        clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                        __delay_us(100);
                        TMR2ON = 0;
                        continue;
                        break;
                    }
                }
            break;
            }
            case MAIN_MENU_SCREEN :
            {
                menu_pos = menu_screen(key,reset_flag);
                break;
            }
            case VIEW_LOG_SCREEN:
            {
                view_log(key, reset_flag);
                break;
            }
            case CLEAR_LOG_SCREEN:
            {
                clear_log();
                screen_flag = MAIN_MENU_SCREEN;
                reset_flag = RESET_MENU;
                clear_display();
                break;
            }
            case DOWNLOAD_LOG_SCREEN :
            {
                download_log();
                screen_flag = MAIN_MENU_SCREEN;
                reset_flag = RESET_MENU;
                clear_display();
                break;
                
            }
            case SET_TIME_SCREEN:
            {
                if(set_time(key, reset_flag))
                {
                    screen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    clear_display();
                }
                break;
            }
            case CHANGE_PASSWORD_SCREEN :
            {
                if(change_password(key, reset_flag))
                {
                    screen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    clear_display();
                }
                break;
            }
        }
        reset_flag = RESET_NOTHING;
        
    }
    return;
}
