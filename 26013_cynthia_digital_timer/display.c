#include "display.h"
#include "i2c.h"
#include "ds1307.h"
#include "clcd.h"
#include "external_eeprom.h"
#include "digital_keypad.h"

char time[7];
char date[7];

unsigned char event_time[2] = {0, 0};
unsigned char duration[3] = {0, 0, 0};

char am_pm[2][3] = {"AM", "PM"};
char event_type[3][2] = {"O", "D", "W"};

unsigned char am_pm_pos = 0;
unsigned char event_type_pos = 0;
unsigned char event_pos = 0;
unsigned char event_index = 0;
unsigned char event_count = 0;

void get_time(void)
{
    unsigned char clock_reg[3];

    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);

    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
    time[1] = (clock_reg[0] & 0x0F) + '0';

    clcd_print("TIME:", LINE1(0));
    clcd_putch(time[0], LINE1(6));
    clcd_putch(time[1], LINE1(7));
    clcd_putch(':', LINE1(8));

    time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[3] = (clock_reg[1] & 0x0F) + '0';

    clcd_putch(time[2], LINE1(9));
    clcd_putch(time[3], LINE1(10));
    clcd_putch(':', LINE1(11));

    time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[5] = (clock_reg[2] & 0x0F) + '0';
    time[6] = '\0';

    clcd_putch(time[4], LINE1(12));
    clcd_putch(time[5], LINE1(13));
}

void get_date(void)
{
    unsigned char date_reg[3];

    date_reg[0] = read_ds1307(DATE_ADDR);
    date_reg[1] = read_ds1307(MONTH_ADDR);
    date_reg[2] = read_ds1307(YEAR_ADDR);

    date[0] = ((date_reg[0] >> 4) & 0x07) + '0';
    date[1] = (date_reg[0] & 0x0F) + '0';

    clcd_print("DATE:", LINE2(0));
    clcd_putch(date[0], LINE2(6));
    clcd_putch(date[1], LINE2(7));
    clcd_putch('-', LINE2(8));

    date[2] = ((date_reg[1] >> 4) & 0x07) + '0';
    date[3] = (date_reg[1] & 0x0F) + '0';

    clcd_putch(date[2], LINE2(9));
    clcd_putch(date[3], LINE2(10));
    clcd_putch('-', LINE2(11));

    date[4] = ((date_reg[2] >> 4) & 0x0F) + '0';
    date[5] = (date_reg[2] & 0x0F) + '0';
    date[6] = '\0';

    clcd_putch(date[4], LINE2(12));
    clcd_putch(date[5], LINE2(13));
}

void display_date_time(void)
{
    clear_display();
    get_time();
    get_date();
}

void display_config_menu(unsigned char menu_pos)
{
    clcd_print("SET/VIEW EVENT", LINE1(2));
    clcd_print("SET TIME/DATE", LINE2(2));

    if (menu_pos == 0)
    {
        clcd_putch(0x7E, LINE1(0));
        clcd_print("  ", LINE2(0));
    }
    else
    {
        clcd_print("  ", LINE1(0));
        clcd_putch(0x7E, LINE2(0));
    }
}

void display_event_menu(unsigned char menu_pos)
{
    clcd_print("SET EVENT", LINE1(2));
    clcd_print("VIEW EVENT", LINE2(2));

    if (menu_pos == 0)
    {
        clcd_putch(0x7E, LINE1(0));
        clcd_print("  ", LINE2(0));
    }
    else
    {
        clcd_print("  ", LINE1(0));
        clcd_putch(0x7E, LINE2(0));
    }
}

void display_date_time_menu(unsigned char menu_pos)
{
    clcd_print("SET DATE", LINE1(2));
    clcd_print("SET TIME", LINE2(2));

    if (menu_pos == 0)
    {
        clcd_putch(0x7E, LINE1(0));
        clcd_print("  ", LINE2(0));
    }
    else
    {
        clcd_print("  ", LINE1(0));
        clcd_putch(0x7E, LINE2(0));
    }
}

void display_date(char *ptr)
{
    clcd_putch(ptr[0], LINE2(4));
    clcd_putch(ptr[1], LINE2(5));
    clcd_putch(':', LINE2(6));
    clcd_putch(ptr[2], LINE2(7));
    clcd_putch(ptr[3], LINE2(8));
    clcd_putch(':', LINE2(9));
    clcd_putch(ptr[4], LINE2(10));
    clcd_putch(ptr[5], LINE2(11));
}

void display_set_date(void)
{
    clcd_print("DD:MM:YY", LINE1(4));
    display_date(date);
}

void display_set_time(void)
{
    clcd_print("HH:MM:SS", LINE1(4));
    display_date(time);
}

void display_set_event(void)
{
    clcd_print("TIME - ", LINE1(0));
    clcd_putch((event_time[0] / 10) + '0', LINE1(7));
    clcd_putch((event_time[0] % 10) + '0', LINE1(8));
    clcd_putch(':', LINE1(9));
    clcd_putch((event_time[1] / 10) + '0', LINE1(10));
    clcd_putch((event_time[1] % 10) + '0', LINE1(11));
    clcd_putch(' ', LINE1(12));
    clcd_print(am_pm[am_pm_pos], LINE1(13));

    clcd_print("DUR - ", LINE2(0));
    clcd_putch((duration[0] / 10) + '0', LINE2(6));
    clcd_putch((duration[0] % 10) + '0', LINE2(7));
    clcd_putch(':', LINE2(8));
    clcd_putch((duration[1] / 10) + '0', LINE2(9));
    clcd_putch((duration[1] % 10) + '0', LINE2(10));
    clcd_putch(':', LINE2(11));
    clcd_putch((duration[2] / 10) + '0', LINE2(12));
    clcd_putch((duration[2] % 10) + '0', LINE2(13));
    clcd_putch(' ', LINE2(14));
    clcd_putch(event_type[event_type_pos][0], LINE2(15));
}

void event_next_field(void)
{
    event_pos++;

    if (event_pos > 6)
    {
        event_pos = 0;
    }
}

void event_increment(void)
{
    switch (event_pos)
    {
        case 0:
            event_time[0]++;
            if (event_time[0] > 12)
                event_time[0] = 1;
            break;

        case 1:
            event_time[1]++;
            if (event_time[1] > 59)
                event_time[1] = 0;
            break;

        case 2:
            am_pm_pos = !am_pm_pos;
            break;

        case 3:
            duration[0]++;
            if (duration[0] > 23)
                duration[0] = 0;
            break;

        case 4:
            duration[1]++;
            if (duration[1] > 59)
                duration[1] = 0;
            break;

        case 5:
            duration[2]++;
            if (duration[2] > 59)
                duration[2] = 0;
            break;

        case 6:
            event_type_pos++;
            if (event_type_pos > 2)
                event_type_pos = 0;
            break;
    }
}

void get_event_data(unsigned char *ptr)
{
    ptr[0] = event_time[0];
    ptr[1] = event_time[1];
    ptr[2] = am_pm_pos;
    ptr[3] = duration[0];
    ptr[4] = duration[1];
    ptr[5] = duration[2];
    ptr[6] = event_type_pos;
}

void display_view_event(void)
{
    clcd_putch('#', LINE1(0));
    clcd_putch('T', LINE1(2));
    clcd_putch('-', LINE1(4));

    clcd_putch(event_time[0] / 10 + '0', LINE1(6));
    clcd_putch(event_time[0] % 10 + '0', LINE1(7));
    clcd_putch(':', LINE1(8));
    clcd_putch(event_time[1] / 10 + '0', LINE1(9));
    clcd_putch(event_time[1] % 10 + '0', LINE1(10));

    clcd_print(am_pm[am_pm_pos], LINE1(12));
    clcd_putch(' ', LINE1(15));

    clcd_putch(event_index + 1 + '0', LINE2(0));
    clcd_putch('D', LINE2(2));
    clcd_putch('-', LINE2(4));

    clcd_putch(duration[0] / 10 + '0', LINE2(6));
    clcd_putch(duration[0] % 10 + '0', LINE2(7));
    clcd_putch(':', LINE2(8));
    clcd_putch(duration[1] / 10 + '0', LINE2(9));
    clcd_putch(duration[1] % 10 + '0', LINE2(10));
    clcd_putch(':', LINE2(11));
    clcd_putch(duration[2] / 10 + '0', LINE2(12));
    clcd_putch(duration[2] % 10 + '0', LINE2(13));

    clcd_putch(event_type[event_type_pos][0], LINE2(15));
}

void display_default_event(void)
{
    get_time();

    clcd_print("EVENT ", LINE2(0));

    clcd_putch((event_time[0] / 10) + '0', LINE2(6));
    clcd_putch((event_time[0] % 10) + '0', LINE2(7));
    clcd_putch(':', LINE2(8));
    clcd_putch((event_time[1] / 10) + '0', LINE2(9));
    clcd_putch((event_time[1] % 10) + '0', LINE2(10));

    clcd_putch(' ', LINE2(11));
    clcd_print(am_pm[am_pm_pos], LINE2(12));
    clcd_putch(' ', LINE2(14));
    clcd_putch(event_type[event_type_pos][0], LINE2(15));
}

void init_event_storage(void)
{
    if (read_external_eeprom(255) != 0xA6)
    {
        write_external_eeprom(0, 0);
        write_external_eeprom(255, 0xA6);
    }

    event_count = read_external_eeprom(0);

    if (event_count > MAX_EVENTS)
    {
        event_count = 0;
        write_external_eeprom(0, 0);
    }
}

unsigned char save_event_data(unsigned char *ptr)
{
    unsigned char i;
    unsigned char address;

    if (event_count >= MAX_EVENTS)
    {
        return 0;
    }

    address = 1 + (event_count * 7);

    for (i = 0; i < 7; i++)
    {
        write_external_eeprom(address + i, ptr[i]);
    }

    event_count++;
    write_external_eeprom(0, event_count);

    return 1;
}

unsigned char load_event_data(unsigned char index)
{
    unsigned char i;
    unsigned char address;
    unsigned char data[7];

    if (index >= event_count)
    {
        return 0;
    }

    address = 1 + (index * 7);

    for (i = 0; i < 7; i++)
    {
        data[i] = read_external_eeprom(address + i);
    }

    event_time[0] = data[0];
    event_time[1] = data[1];
    am_pm_pos = data[2];

    duration[0] = data[3];
    duration[1] = data[4];
    duration[2] = data[5];

    event_type_pos = data[6];

    if (event_time[0] > 12 || event_time[1] > 59 ||
        am_pm_pos > 1 || duration[0] > 23 ||
        duration[1] > 59 || duration[2] > 59 ||
        event_type_pos > 2)
    {
        return 0;
    }

    return 1;
}

void read_event_data(void)
{
    if (event_count > 0)
    {
        load_event_data(0);
    }
    else
    {
        event_time[0] = 0;
        event_time[1] = 0;
        am_pm_pos = 0;
        duration[0] = 0;
        duration[1] = 0;
        duration[2] = 0;
        event_type_pos = 0;
    }
}

void view_event(unsigned char key, unsigned char reset_flag)
{
    static unsigned char index;

    if (reset_flag == RESET_VIEW_EVENT)
    {
        index = 0;
        event_index = 0;
        event_count = read_external_eeprom(0);
    }

    if (event_count == 0 || event_count > MAX_EVENTS)
    {
        clcd_print("NO EVENTS", LINE1(0));
        clcd_print("                ", LINE2(0));
        return;
    }

    if (key == SW3)
    {
        if (index > 0)
        {
            index--;
        }
    }
    else if (key == SW4)
    {
        if (index < event_count - 1)
        {
            index++;
        }
    }

    event_index = index;

    if (load_event_data(index))
    {
        display_view_event();
    }
    else
    {
        clcd_print("INVALID EVENT", LINE1(0));
        clcd_print("                ", LINE2(0));
    }
}