#include <xc.h>
#include <string.h>

#include "clcd.h"
#include "digital_keypad.h"
#include "adc.h"
#include "ds1307.h"
#include "i2c.h"
#include "external_eeprom.h"
#include "uart.h"
#include "cbb.h"

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

static const char gear[6][3] =
{
    "GN", "GR", "G1", "G2", "G3", "G4"
};

/* Decimal to BCD */

static unsigned char decimal_to_bcd(unsigned char value)
{
    return ((value / 10) << 4) | (value % 10);
}

/* BCD to decimal */

static unsigned char bcd_to_decimal(unsigned char value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}

/* Initialize peripherals */

static void init_config(void)
{
    ADCON1 = 0x0E;

    init_clcd();
    init_digital_keypad();
    init_adc();
    init_i2c(100000);
    init_ds1307();
    init_uart(9600);

    cbb_init();
}

/* Read RTC time */

static void read_current_time(unsigned char *hour,
                              unsigned char *minute,
                              unsigned char *second)
{
    *second = bcd_to_decimal(read_ds1307(SEC_ADDR) & 0x7F);
    *minute = bcd_to_decimal(read_ds1307(MIN_ADDR) & 0x7F);
    *hour = bcd_to_decimal(read_ds1307(HOUR_ADDR) & 0x3F);

    if (*hour > 23)
        *hour = 0;

    if (*minute > 59)
        *minute = 0;

    if (*second > 59)
        *second = 0;
}

/* Save time to RTC */

static void save_current_time(unsigned char hour,
                              unsigned char minute,
                              unsigned char second)
{
    write_ds1307(SEC_ADDR, decimal_to_bcd(second));
    write_ds1307(MIN_ADDR, decimal_to_bcd(minute));
    write_ds1307(HOUR_ADDR, decimal_to_bcd(hour));
}

void main(void)
{
    unsigned char key;

    unsigned char gr = 2;
    unsigned char screen_flag = DASHBOARD_SCREEN;

    unsigned char event[3] = "G1";

    unsigned char entered[4];
    unsigned char new_password[4];

    unsigned char pass_index = 0;
    unsigned char attempts = 0;

    unsigned char menu_index = 0;
    unsigned char log_index = 0;

    unsigned char change_stage = 0;

    unsigned char hour = 0;
    unsigned char minute = 0;
    unsigned char second = 0;
    unsigned char time_stage = 0;

    unsigned char i;
    unsigned char correct;

    unsigned int speed;
    unsigned int adc_value;

    init_config();

    strcpy((char *)event, gear[gr]);

    while (1)
    {
        adc_value = read_adc(CHANNEL0);

        speed = (unsigned int)
                (((unsigned long)adc_value * 99) / 1023);

        key = read_digital_keypad(STATE);

        /* DASHBOARD */

        if (screen_flag == DASHBOARD_SCREEN)
        {
            if (key == SW1)
            {
                strcpy((char *)event, "C ");
                cbb_save_log(event, speed);
            }
            else if (key == SW2)
            {
                if (gr < 5)
                {
                    gr++;

                    strcpy((char *)event, gear[gr]);

                    cbb_save_log(event, speed);
                }
            }
            else if (key == SW3)
            {
                if (gr > 0)
                {
                    gr--;

                    strcpy((char *)event, gear[gr]);

                    cbb_save_log(event, speed);
                }
            }
            else if (key == SW4)
            {
                screen_flag = PASSWORD_SCREEN;
                pass_index = 0;
                attempts = 0;
            }
        }

        /* PASSWORD SCREEN */

        else if (screen_flag == PASSWORD_SCREEN)
        {
            if (key == SW4 && pass_index < 4)
            {
                entered[pass_index++] = '0';
            }
            else if (key == SW5 && pass_index < 4)
            {
                entered[pass_index++] = '1';
            }

            if (pass_index == 4)
            {
                correct = cbb_check_password(entered);

                if (correct)
                {
                    screen_flag = MAIN_MENU_SCREEN;
                    menu_index = 0;
                    attempts = 0;
                }
                else
                {
                    attempts++;
                    pass_index = 0;

                    clcd_print("WRONG PASSWORD  ", LINE1(0));
                    clcd_print("TRY AGAIN       ", LINE2(0));

                    __delay_ms(1500);

                    if (attempts >= 3)
                    {
                        screen_flag = DASHBOARD_SCREEN;
                        attempts = 0;
                    }
                }
            }
        }

        /* MAIN MENU */

        else if (screen_flag == MAIN_MENU_SCREEN)
        {
            if (key == SW4)
            {
                if (menu_index > 0)
                    menu_index--;
                else
                    menu_index = 4;
            }
            else if (key == SW5)
            {
                menu_index++;

                if (menu_index >= 5)
                    menu_index = 0;
            }
            else if (key == SW6)
            {
                switch (menu_index)
                {
                    case 0:
                        screen_flag = VIEW_LOG_SCREEN;
                        log_index = 0;
                        break;

                    case 1:
                        cbb_clear_logs();
                        screen_flag = CLEAR_LOG_SCREEN;
                        break;

                    case 2:
                        screen_flag = DOWNLOAD_LOG_SCREEN;
                        cbb_download_logs();
                        break;

                    case 3:
                        read_current_time(&hour, &minute, &second);
                        time_stage = 0;
                        screen_flag = SET_TIME_SCREEN;
                        break;

                    case 4:
                        screen_flag = CHANGE_PASSWORD_SCREEN;
                        change_stage = 0;
                        pass_index = 0;
                        break;
                }
            }
        }

        /* VIEW LOG */

        else if (screen_flag == VIEW_LOG_SCREEN)
        {
            if (key == SW6)
            {
                unsigned char count;

                count = read_external_eeprom(0x00);

                if (count > 0 && count <= MAX_LOGS)
                {
                    log_index++;

                    if (log_index >= count)
                        log_index = 0;
                }
                else
                {
                    log_index = 0;
                }
            }
            else if (key == SW4)
            {
                screen_flag = MAIN_MENU_SCREEN;
            }
        }

        /* CLEAR LOG */

        else if (screen_flag == CLEAR_LOG_SCREEN)
        {
            if (key == SW4 || key == SW6)
            {
                screen_flag = MAIN_MENU_SCREEN;
            }
        }

        /* DOWNLOAD LOG */

        else if (screen_flag == DOWNLOAD_LOG_SCREEN)
        {
            if (key == SW4 || key == SW6)
            {
                screen_flag = MAIN_MENU_SCREEN;
            }
        }

        /* SET TIME */

        else if (screen_flag == SET_TIME_SCREEN)
        {
            /* Cancel */

            if (key == SW3)
            {
                screen_flag = MAIN_MENU_SCREEN;
            }

            /* Decrease selected value */

            else if (key == SW4)
            {
                if (time_stage == 0)
                {
                    if (hour == 0)
                        hour = 23;
                    else
                        hour--;
                }
                else if (time_stage == 1)
                {
                    if (minute == 0)
                        minute = 59;
                    else
                        minute--;
                }
                else if (time_stage == 2)
                {
                    if (second == 0)
                        second = 59;
                    else
                        second--;
                }
            }

            /* Increase selected value */

            else if (key == SW5)
            {
                if (time_stage == 0)
                {
                    hour++;

                    if (hour > 23)
                        hour = 0;
                }
                else if (time_stage == 1)
                {
                    minute++;

                    if (minute > 59)
                        minute = 0;
                }
                else if (time_stage == 2)
                {
                    second++;

                    if (second > 59)
                        second = 0;
                }
            }

            /* Confirm selected value */

            else if (key == SW6)
            {
                time_stage++;

                if (time_stage >= 3)
                {
                    save_current_time(hour, minute, second);

                    clcd_print("TIME UPDATED    ", LINE1(0));
                    clcd_print("SUCCESSFULLY    ", LINE2(0));

                    __delay_ms(1500);

                    screen_flag = MAIN_MENU_SCREEN;
                    time_stage = 0;
                }
            }
        }

        /* CHANGE PASSWORD */

        else if (screen_flag == CHANGE_PASSWORD_SCREEN)
        {
            if (key == SW3 && pass_index == 0)
            {
                screen_flag = MAIN_MENU_SCREEN;
                change_stage = 0;
            }
            else if (key == SW4 && pass_index < 4)
            {
                entered[pass_index++] = '0';
            }
            else if (key == SW5 && pass_index < 4)
            {
                entered[pass_index++] = '1';
            }
            else if (key == SW6 && pass_index == 4)
            {
                if (change_stage == 0)
                {
                    if (cbb_check_password(entered))
                    {
                        change_stage = 1;
                        pass_index = 0;
                    }
                    else
                    {
                        clcd_print("WRONG PASSWORD  ", LINE1(0));
                        clcd_print("TRY AGAIN       ", LINE2(0));

                        __delay_ms(1500);

                        pass_index = 0;
                    }
                }
                else if (change_stage == 1)
                {
                    for (i = 0; i < 4; i++)
                    {
                        new_password[i] = entered[i];
                    }

                    change_stage = 2;
                    pass_index = 0;
                }
                else if (change_stage == 2)
                {
                    correct = 1;

                    for (i = 0; i < 4; i++)
                    {
                        if (entered[i] != new_password[i])
                        {
                            correct = 0;
                            break;
                        }
                    }

                    if (correct)
                    {
                        cbb_save_password(new_password);

                        clcd_print("PASSWORD        ", LINE1(0));
                        clcd_print("CHANGED         ", LINE2(0));
                    }
                    else
                    {
                        clcd_print("PASSWORD        ", LINE1(0));
                        clcd_print("MISMATCH        ", LINE2(0));
                    }

                    __delay_ms(1500);

                    screen_flag = MAIN_MENU_SCREEN;
                    change_stage = 0;
                    pass_index = 0;
                }

                for (i = 0; i < 4; i++)
                {
                    entered[i] = 0;
                }
            }
        }

        /* IDLE TIMEOUT */

        cbb_idle_timeout(key, &screen_flag);

        /* DISPLAY */

        switch (screen_flag)
        {
            case DASHBOARD_SCREEN:
                display_dashboard(event, speed);
                break;

            case PASSWORD_SCREEN:
                display_password(pass_index);
                break;

            case MAIN_MENU_SCREEN:
                display_menu(menu_index);
                break;

            case VIEW_LOG_SCREEN:
                cbb_display_log(log_index);
                break;

            case CLEAR_LOG_SCREEN:
                display_selected_screen(CLEAR_LOG_SCREEN);
                break;

            case DOWNLOAD_LOG_SCREEN:
                display_selected_screen(DOWNLOAD_LOG_SCREEN);
                break;

            case SET_TIME_SCREEN:
                display_set_time(hour, minute, second, time_stage);
                break;

            case CHANGE_PASSWORD_SCREEN:
                display_change_password(change_stage, pass_index);
                break;

            default:
                screen_flag = DASHBOARD_SCREEN;
                break;
        }
    }
}