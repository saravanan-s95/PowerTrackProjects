
#include <xc.h>
#include "clcd.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "external_eeprom.h"
#include "display.h"
#include "timers.h"
#include "i2c.h"

#pragma config WDTE = OFF

extern char date[7];
extern char time[7];

extern unsigned char event_time[2];
extern unsigned char duration[3];
extern unsigned char am_pm_pos;
extern unsigned char event_type_pos;
extern unsigned char event_pos;

extern volatile unsigned char return_time;
extern volatile unsigned char sec;

unsigned char event_exists = 0;

void init_config(void)
{
    init_clcd();
    init_timer2();
    init_digital_keypad();
    init_i2c(100000);
    init_ds1307();

    GIE = 1;
    PEIE = 1;
}

void main(void)
{
    unsigned char key;
    unsigned char screen_flag = DEFAULT_SCREEN;
    unsigned long int delay = 0;
    unsigned char menu_pos = 0;
    unsigned char prev_key = ALL_RELEASED;
    unsigned char pos = 0;
    unsigned char event_data[7];
    unsigned char reset_flag = RESET_NOTHING;
    unsigned char long_handled = 0;

    init_config();

    init_event_storage();

    if (event_count > 0)
    {
        if (load_event_data(0))
        {
            event_exists = 1;
        }
    }

    sec = 0;
    return_time = 0;

    if (event_exists)
    {
        TMR2ON = 1;
    }
    else
    {
        TMR2ON = 0;
    }

    while (1)
    {
        key = read_digital_keypad(LEVEL);

        if (key != ALL_RELEASED)
        {
            prev_key = key;

            if (screen_flag != DEFAULT_SCREEN)
            {
                return_time = 5;
            }

            if (delay < 10)
            {
                delay++;
            }

            if (delay >= 10 && long_handled == 0)
            {
                long_handled = 1;

                switch (screen_flag)
                {
                    case DEFAULT_SCREEN:

                        if (key == SW1 || key == SW2)
                        {
                            screen_flag = CONFIG_SCREEN;
                            menu_pos = 0;
                            return_time = 5;
                            TMR2ON = 1;
                            sec = 0;
                            clear_display();
                        }
                        break;

                    case CONFIG_SCREEN:

                        if (key == SW1)
                        {
                            if (menu_pos == 0)
                            {
                                screen_flag = EVENT_MENU;
                                menu_pos = 0;
                            }
                            else
                            {
                                screen_flag = SET_DATE_TIME_MENU;
                                menu_pos = 0;
                            }

                            return_time = 5;
                            clear_display();
                        }
                        else if (key == SW2)
                        {
                            screen_flag = DEFAULT_SCREEN;
                            return_time = 0;
                            sec = 0;
                            clear_display();

                            if (event_exists)
                            {
                                TMR2ON = 1;
                            }
                            else
                            {
                                TMR2ON = 0;
                            }
                        }
                        break;

                    case EVENT_MENU:

                        if (key == SW1)
                        {
                            if (menu_pos == 0)
                            {
                                event_time[0] = 0;
                                event_time[1] = 0;

                                duration[0] = 0;
                                duration[1] = 0;
                                duration[2] = 0;

                                am_pm_pos = 0;
                                event_type_pos = 0;
                                event_pos = 0;

                                screen_flag = SET_EVENT;
                            }
                            else
                            {
                                screen_flag = SET_VIEW_ALARM;
                                reset_flag = RESET_VIEW_EVENT;
                            }

                            return_time = 5;
                            clear_display();
                        }
                        else if (key == SW2)
                        {
                            screen_flag = CONFIG_SCREEN;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        break;

                    case SET_DATE_TIME_MENU:

                        if (key == SW1)
                        {
                            pos = 0;

                            if (menu_pos == 0)
                            {
                                screen_flag = SET_DATE;
                            }
                            else
                            {
                                screen_flag = SET_TIME;
                            }

                            return_time = 5;
                            clear_display();
                        }
                        else if (key == SW2)
                        {
                            screen_flag = CONFIG_SCREEN;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        break;

                    case SET_EVENT:

                        if (key == SW1)
                        {
                            get_event_data(event_data);

                            if (save_event_data(event_data))
                            {
                                event_exists = 1;
                                screen_flag = EVENT_MENU;
                                menu_pos = 0;
                                return_time = 5;
                                clear_display();
                            }
                            else
                            {
                                clear_display();
                                clcd_print("EVENT FULL", LINE1(0));
                                clcd_print("MAX 10 EVENTS", LINE2(0));
                            }
                        }
                        else if (key == SW2)
                        {
                            screen_flag = EVENT_MENU;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        break;

                    case SET_VIEW_ALARM:

                        if (key == SW2)
                        {
                            screen_flag = EVENT_MENU;
                            menu_pos = 0;
                            reset_flag = RESET_NOTHING;
                            return_time = 5;
                            clear_display();
                        }
                        break;

                    case SET_DATE:

                        if (key == SW1)
                        {
                            write_ds1307(DATE_ADDR,
                                (unsigned char)(((date[0] - '0') << 4) |
                                (date[1] - '0')));

                            write_ds1307(MONTH_ADDR,
                                (unsigned char)(((date[2] - '0') << 4) |
                                (date[3] - '0')));

                            write_ds1307(YEAR_ADDR,
                                (unsigned char)(((date[4] - '0') << 4) |
                                (date[5] - '0')));

                            screen_flag = SET_DATE_TIME_MENU;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        else if (key == SW2)
                        {
                            screen_flag = SET_DATE_TIME_MENU;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        break;

                    case SET_TIME:

                        if (key == SW1)
                        {
                            write_ds1307(HOUR_ADDR,
                                (unsigned char)(((time[0] - '0') << 4) |
                                (time[1] - '0')));

                            write_ds1307(MIN_ADDR,
                                (unsigned char)(((time[2] - '0') << 4) |
                                (time[3] - '0')));

                            write_ds1307(SEC_ADDR,
                                (unsigned char)(((time[4] - '0') << 4) |
                                (time[5] - '0')));

                            screen_flag = SET_DATE_TIME_MENU;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        else if (key == SW2)
                        {
                            screen_flag = SET_DATE_TIME_MENU;
                            menu_pos = 0;
                            return_time = 5;
                            clear_display();
                        }
                        break;
                }
            }
        }
        else
        {
            if (delay > 0 && delay < 10 && long_handled == 0)
            {
                switch (screen_flag)
                {
                    case CONFIG_SCREEN:

                        if (prev_key == SW1)
                        {
                            menu_pos = 0;
                        }
                        else if (prev_key == SW2)
                        {
                            menu_pos = 1;
                        }
                        break;

                    case EVENT_MENU:

                        if (prev_key == SW1)
                        {
                            menu_pos = 0;
                        }
                        else if (prev_key == SW2)
                        {
                            menu_pos = 1;
                        }
                        break;

                    case SET_DATE_TIME_MENU:

                        if (prev_key == SW1)
                        {
                            menu_pos = 0;
                        }
                        else if (prev_key == SW2)
                        {
                            menu_pos = 1;
                        }
                        break;

                    case SET_EVENT:

                        if (prev_key == SW1)
                        {
                            event_increment();
                        }
                        else if (prev_key == SW2)
                        {
                            event_next_field();
                        }
                        break;

                    case SET_DATE:

                        if (prev_key == SW1)
                        {
                            if (pos == 0)
                            {
                                date[0]++;

                                if (date[0] > '3')
                                    date[0] = '0';
                            }
                            else if (pos == 1)
                            {
                                date[1]++;

                                if (date[1] > '9')
                                    date[1] = '0';
                            }
                            else if (pos == 2)
                            {
                                date[2]++;

                                if (date[2] > '1')
                                    date[2] = '0';
                            }
                            else if (pos == 3)
                            {
                                date[3]++;

                                if (date[3] > '9')
                                    date[3] = '0';
                            }
                            else if (pos == 4)
                            {
                                date[4]++;

                                if (date[4] > '9')
                                    date[4] = '0';
                            }
                            else if (pos == 5)
                            {
                                date[5]++;

                                if (date[5] > '9')
                                    date[5] = '0';
                            }
                        }
                        else if (prev_key == SW2)
                        {
                            pos++;

                            if (pos > 5)
                            {
                                pos = 0;
                            }
                        }
                        break;

                    case SET_TIME:

                        if (prev_key == SW1)
                        {
                            if (pos == 0)
                            {
                                time[0]++;

                                if (time[0] > '2')
                                    time[0] = '0';
                            }
                            else if (pos == 1)
                            {
                                time[1]++;

                                if (time[1] > '9')
                                    time[1] = '0';
                            }
                            else if (pos == 2)
                            {
                                time[2]++;

                                if (time[2] > '5')
                                    time[2] = '0';
                            }
                            else if (pos == 3)
                            {
                                time[3]++;

                                if (time[3] > '9')
                                    time[3] = '0';
                            }
                            else if (pos == 4)
                            {
                                time[4]++;

                                if (time[4] > '5')
                                    time[4] = '0';
                            }
                            else if (pos == 5)
                            {
                                time[5]++;

                                if (time[5] > '9')
                                    time[5] = '0';
                            }
                        }
                        else if (prev_key == SW2)
                        {
                            pos++;

                            if (pos > 5)
                            {
                                pos = 0;
                            }
                        }
                        break;

                    case SET_VIEW_ALARM:

                        if (prev_key == SW3)
                        {
                            view_event(SW3, RESET_NOTHING);
                        }
                        else if (prev_key == SW4)
                        {
                            view_event(SW4, RESET_NOTHING);
                        }
                        break;
                }
            }

            delay = 0;
            prev_key = ALL_RELEASED;
            long_handled = 0;
        }

        if (screen_flag != DEFAULT_SCREEN && return_time == 0)
        {
            screen_flag = DEFAULT_SCREEN;
            menu_pos = 0;
            pos = 0;
            reset_flag = RESET_NOTHING;
            sec = 0;
            delay = 0;
            prev_key = ALL_RELEASED;
            long_handled = 0;
            clear_display();

            if (event_exists)
            {
                TMR2ON = 1;
            }
            else
            {
                TMR2ON = 0;
            }
        }

        if (screen_flag == DEFAULT_SCREEN && event_exists)
        {
            TMR2ON = 1;

            if (sec >= 7)
            {
                sec = 0;
            }
        }

        switch (screen_flag)
        {
            case DEFAULT_SCREEN:

                if (event_exists && sec >= 5 && sec < 7)
                {
                    display_default_event();
                }
                else
                {
                    display_date_time();
                }
                break;

            case CONFIG_SCREEN:

                display_config_menu(menu_pos);
                break;

            case EVENT_MENU:

                display_event_menu(menu_pos);
                break;

            case SET_DATE_TIME_MENU:

                display_date_time_menu(menu_pos);
                break;

            case SET_VIEW_ALARM:

                view_event(ALL_RELEASED, reset_flag);
                reset_flag = RESET_NOTHING;
                break;

            case SET_EVENT:

                display_set_event();
                break;

            case SET_DATE:

                display_set_date();
                break;

            case SET_TIME:

                display_set_time();
                break;
        }
    }
    return;
}
