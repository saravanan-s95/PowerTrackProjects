
#include <xc.h>
#include <string.h>

#include "clcd.h"
#include "cbb.h"
#include "ds1307.h"
#include "external_eeprom.h"
#include "uart.h"
#include "digital_keypad.h"

#define LOG_COUNT_ADDR     0x00
#define PASSWORD_ADDR      0x01
#define PASSWORD_MARKER    0x05
#define PASSWORD_VALID     0xA5

static unsigned char time_data[9];

static unsigned char previous_screen = 0xFF;
static unsigned char previous_menu = 0xFF;
static unsigned char previous_log = 0xFF;
static unsigned char previous_pass_index = 0xFF;

static unsigned char menu[5][17] =
{
    "VIEW LOG        ",
    "CLEAR LOG       ",
    "DOWNLOAD LOG    ",
    "SET TIME        ",
    "CHANGE PASSWD   "
};

/* Convert BCD to decimal */

static unsigned char bcd_to_ascii(unsigned char value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}

/* Read current time from DS1307 */

static void get_time(void)
{
    unsigned char hour;
    unsigned char minute;
    unsigned char second;

    second = read_ds1307(SEC_ADDR);
    minute = read_ds1307(MIN_ADDR);
    hour = read_ds1307(HOUR_ADDR);

    second = bcd_to_ascii(second & 0x7F);
    minute = bcd_to_ascii(minute & 0x7F);
    hour = bcd_to_ascii(hour & 0x3F);

    time_data[0] = (hour / 10) + '0';
    time_data[1] = (hour % 10) + '0';
    time_data[2] = ':';

    time_data[3] = (minute / 10) + '0';
    time_data[4] = (minute % 10) + '0';
    time_data[5] = ':';

    time_data[6] = (second / 10) + '0';
    time_data[7] = (second % 10) + '0';

    time_data[8] = '\0';
}

/* Check whether screen has changed */

static unsigned char screen_changed(unsigned char screen)
{
    if (previous_screen != screen)
    {
        previous_screen = screen;
        return 1;
    }

    return 0;
}

/* Initialize EEPROM settings */

void cbb_init(void)
{
    unsigned char i;

    if (read_external_eeprom(PASSWORD_MARKER) != PASSWORD_VALID)
    {
        write_external_eeprom(PASSWORD_ADDR, '0');
        write_external_eeprom(PASSWORD_ADDR + 1, '1');
        write_external_eeprom(PASSWORD_ADDR + 2, '0');
        write_external_eeprom(PASSWORD_ADDR + 3, '1');

        write_external_eeprom(PASSWORD_MARKER, PASSWORD_VALID);
    }

    if (read_external_eeprom(LOG_COUNT_ADDR) > MAX_LOGS)
    {
        write_external_eeprom(LOG_COUNT_ADDR, 0);

        for (i = 0; i < MAX_LOGS * LOG_SIZE; i++)
        {
            write_external_eeprom(LOG_START_ADDRESS + i, 0xFF);
        }
    }

    previous_screen = 0xFF;
    previous_menu = 0xFF;
    previous_log = 0xFF;
    previous_pass_index = 0xFF;
}

/* Save password in EEPROM */

void cbb_save_password(unsigned char password[])
{
    unsigned char i;

    for (i = 0; i < 4; i++)
    {
        write_external_eeprom(PASSWORD_ADDR + i, password[i]);
    }

    write_external_eeprom(PASSWORD_MARKER, PASSWORD_VALID);
}

/* Load password from EEPROM */

void cbb_load_password(unsigned char password[])
{
    unsigned char i;

    for (i = 0; i < 4; i++)
    {
        password[i] = read_external_eeprom(PASSWORD_ADDR + i);
    }
}

/* Check entered password */

unsigned char cbb_check_password(unsigned char entered[])
{
    unsigned char password[4];
    unsigned char i;

    cbb_load_password(password);

    for (i = 0; i < 4; i++)
    {
        if (entered[i] != password[i])
        {
            return 0;
        }
    }

    return 1;
}

/* Save event log in EEPROM */

void cbb_save_log(unsigned char event[], unsigned int speed)
{
    unsigned char count;
    unsigned char address;
    unsigned char i;

    count = read_external_eeprom(LOG_COUNT_ADDR);

    if (count > MAX_LOGS)
    {
        count = 0;
        write_external_eeprom(LOG_COUNT_ADDR, 0);
    }

    /* Remove oldest log when EEPROM is full */

    if (count == MAX_LOGS)
    {
        for (i = 0; i < (MAX_LOGS - 1) * LOG_SIZE; i++)
        {
            write_external_eeprom(
                LOG_START_ADDRESS + i,
                read_external_eeprom(LOG_START_ADDRESS + LOG_SIZE + i)
            );
        }

        count = MAX_LOGS - 1;
    }

    address = LOG_START_ADDRESS + (count * LOG_SIZE);

    get_time();

    /* Store time HH:MM:SS */

    for (i = 0; i < 8; i++)
    {
        write_external_eeprom(address + i, time_data[i]);
    }

    /* Store event */

    write_external_eeprom(address + 8, event[0]);
    write_external_eeprom(address + 9, event[1]);

    /* Store speed */

    if (speed > 99)
    {
        speed = 99;
    }

    write_external_eeprom(address + 10, (speed / 10) + '0');
    write_external_eeprom(address + 11, (speed % 10) + '0');

    count++;

    write_external_eeprom(LOG_COUNT_ADDR, count);

    previous_log = 0xFF;
}

/* Display stored log */

void cbb_display_log(unsigned char index)
{
    unsigned char count;
    unsigned char address;
    unsigned char i;

    unsigned char line1[17];
    unsigned char line2[17];

    count = read_external_eeprom(LOG_COUNT_ADDR);

    if (count == 0 || count > MAX_LOGS)
    {
        clcd_print("NO LOGS         ", LINE1(0));
        clcd_print("SW4: BACK       ", LINE2(0));

        previous_log = 0xFF;
        return;
    }

    if (index >= count)
    {
        index = 0;
    }

    if (screen_changed(VIEW_LOG_SCREEN) || previous_log != index)
    {
        previous_log = index;

        address = LOG_START_ADDRESS + (index * LOG_SIZE);

        for (i = 0; i < 16; i++)
        {
            line1[i] = ' ';
            line2[i] = ' ';
        }

        line1[16] = '\0';
        line2[16] = '\0';

        /* First line: LOG number and time */

        line1[0] = 'L';
        line1[1] = 'O';
        line1[2] = 'G';
        line1[3] = ':';
        line1[4] = index + '1';
        line1[5] = ' ';

        for (i = 0; i < 8; i++)
        {
            line1[6 + i] =
                read_external_eeprom(address + i);
        }

        /* Second line: Event and speed */

        line2[0] = 'E';
        line2[1] = 'V';
        line2[2] = ':';

        line2[3] = read_external_eeprom(address + 8);
        line2[4] = read_external_eeprom(address + 9);

        line2[6] = 'S';
        line2[7] = 'P';
        line2[8] = ':';

        line2[9] = read_external_eeprom(address + 10);
        line2[10] = read_external_eeprom(address + 11);

        clcd_print(line1, LINE1(0));
        clcd_print(line2, LINE2(0));
    }
}

/* Clear all stored logs */

void cbb_clear_logs(void)
{
    unsigned char i;

    write_external_eeprom(LOG_COUNT_ADDR, 0);

    for (i = 0; i < MAX_LOGS * LOG_SIZE; i++)
    {
        write_external_eeprom(LOG_START_ADDRESS + i, 0xFF);
    }

    previous_log = 0xFF;
    previous_screen = 0xFF;
}

/* Download logs through UART */

void cbb_download_logs(void)
{
    unsigned char count;
    unsigned char address;
    unsigned char i;
    unsigned char j;
    unsigned char data;

    count = read_external_eeprom(LOG_COUNT_ADDR);

    puts("\r\n----- CAR BLACK BOX LOGS -----\r\n");

    if (count == 0 || count > MAX_LOGS)
    {
        puts("NO LOGS AVAILABLE\r\n");
    }
    else
    {
        for (i = 0; i < count; i++)
        {
            address = LOG_START_ADDRESS + (i * LOG_SIZE);

            puts("LOG ");
            putchar(i + '1');
            puts(" : ");

            /* Print time */

            for (j = 0; j < 8; j++)
            {
                data = read_external_eeprom(address + j);
                putchar(data);
            }

            puts("  EVENT: ");

            putchar(read_external_eeprom(address + 8));
            putchar(read_external_eeprom(address + 9));

            puts("  SPEED: ");

            putchar(read_external_eeprom(address + 10));
            putchar(read_external_eeprom(address + 11));

            puts("\r\n");
        }
    }

    puts("----- DOWNLOAD COMPLETE -----\r\n");
}

/* Dashboard display */

void display_dashboard(unsigned char event[], unsigned int speed)
{
    unsigned char line1[17];
    unsigned char line2[17];
    unsigned char i;

    get_time();

    for (i = 0; i < 16; i++)
    {
        line1[i] = ' ';
        line2[i] = ' ';
    }

    line1[16] = '\0';
    line2[16] = '\0';

    /* First line labels */

    line1[0] = 'T';
    line1[1] = 'I';
    line1[2] = 'M';
    line1[3] = 'E';

    line1[9] = 'E';

    line1[12] = 'S';
    line1[13] = 'P';

    /* Second line time */

    for (i = 0; i < 8; i++)
    {
        line2[i] = time_data[i];
    }

    /* Event */

    line2[9] = event[0];
    line2[10] = event[1];

    /* Speed */

    if (speed > 99)
    {
        speed = 99;
    }

    line2[12] = (speed / 10) + '0';
    line2[13] = (speed % 10) + '0';

    clcd_print(line1, LINE1(0));
    clcd_print(line2, LINE2(0));
}

/* Password display */

void display_password(unsigned char pass_index)
{
    unsigned char line2[17];
    unsigned char i;

    if (screen_changed(PASSWORD_SCREEN) ||
        previous_pass_index != pass_index)
    {
        previous_pass_index = pass_index;

        clcd_print("ENTER PASSWORD  ", LINE1(0));

        for (i = 0; i < 16; i++)
        {
            line2[i] = ' ';
        }

        for (i = 0; i < pass_index && i < 4; i++)
        {
            line2[6 + i] = '*';
        }

        line2[16] = '\0';

        clcd_print(line2, LINE2(0));
    }
}

/* Main menu display - two options */

void display_menu(unsigned char menu_index)
{
    unsigned char line1[17];
    unsigned char line2[17];
    unsigned char next_index;
    unsigned char i;

    if (menu_index >= 5)
    {
        menu_index = 0;
    }

    if (screen_changed(MAIN_MENU_SCREEN) ||
        previous_menu != menu_index)
    {
        previous_menu = menu_index;

        next_index = menu_index + 1;

        if (next_index >= 5)
        {
            next_index = 0;
        }

        for (i = 0; i < 16; i++)
        {
            line1[i] = ' ';
            line2[i] = ' ';
        }

        line1[0] = '>';
        line2[0] = ' ';

        for (i = 0; i < 14; i++)
        {
            line1[i + 1] = menu[menu_index][i];
            line2[i + 1] = menu[next_index][i];
        }

        line1[16] = '\0';
        line2[16] = '\0';

        clcd_print(line1, LINE1(0));
        clcd_print(line2, LINE2(0));
    }
}

/* Clear log and download log screens */

void display_selected_screen(unsigned char screen_flag)
{
    if (screen_changed(screen_flag))
    {
        if (screen_flag == CLEAR_LOG_SCREEN)
        {
            clcd_print("CLEAR LOG       ", LINE1(0));
            clcd_print("LOGS CLEARED    ", LINE2(0));
        }
        else if (screen_flag == DOWNLOAD_LOG_SCREEN)
        {
            clcd_print("DOWNLOAD LOG    ", LINE1(0));
            clcd_print("CHECK UART      ", LINE2(0));
        }
    }
}

/* Change password display */

void display_change_password(unsigned char change_stage,
                             unsigned char pass_index)
{
    unsigned char line1[17];
    unsigned char line2[17];
    unsigned char i;

    if (screen_changed(CHANGE_PASSWORD_SCREEN) ||
        previous_pass_index != pass_index ||
        previous_menu != change_stage)
    {
        previous_pass_index = pass_index;
        previous_menu = change_stage;

        if (change_stage == 0)
        {
            strcpy((char *)line1, "OLD PASSWORD    ");
        }
        else if (change_stage == 1)
        {
            strcpy((char *)line1, "NEW PASSWORD    ");
        }
        else
        {
            strcpy((char *)line1, "RE-ENTER NEW    ");
        }

        for (i = 0; i < 16; i++)
        {
            line2[i] = ' ';
        }

        for (i = 0; i < pass_index && i < 4; i++)
        {
            line2[6 + i] = '*';
        }

        line2[16] = '\0';

        clcd_print(line1, LINE1(0));
        clcd_print(line2, LINE2(0));
    }
}

/* Set time display */

void display_set_time(unsigned char hour,
                      unsigned char minute,
                      unsigned char second,
                      unsigned char stage)
{
    unsigned char line1[17];
    unsigned char line2[17];

    strcpy((char *)line1, "SET TIME        ");

    line2[0] = (hour / 10) + '0';
    line2[1] = (hour % 10) + '0';
    line2[2] = ':';

    line2[3] = (minute / 10) + '0';
    line2[4] = (minute % 10) + '0';
    line2[5] = ':';

    line2[6] = (second / 10) + '0';
    line2[7] = (second % 10) + '0';

    line2[8] = ' ';
    line2[9] = ' ';
    line2[10] = ' ';
    line2[11] = ' ';

    if (stage == 0)
    {
        line2[9] = '^';
    }
    else if (stage == 1)
    {
        line2[10] = '^';
    }
    else
    {
        line2[11] = '^';
    }

    line2[12] = '\0';

    clcd_print(line1, LINE1(0));
    clcd_print(line2, LINE2(0));
}

/* Return to dashboard after inactivity */

void cbb_idle_timeout(unsigned char key,
                      unsigned char *screen_flag)
{
    static unsigned int idle_count = 0;

    if (*screen_flag == DASHBOARD_SCREEN)
    {
        idle_count = 0;
        return;
    }

    if (key == SW1 || key == SW2 || key == SW3 ||
        key == SW4 || key == SW5 || key == SW6)
    {
        idle_count = 0;
    }
    else
    {
        __delay_ms(10);

        idle_count++;

        if (idle_count >= 500)
        {
            *screen_flag = DASHBOARD_SCREEN;

            idle_count = 0;

            previous_screen = 0xFF;
            previous_menu = 0xFF;
            previous_log = 0xFF;
            previous_pass_index = 0xFF;
        }
    }
}
