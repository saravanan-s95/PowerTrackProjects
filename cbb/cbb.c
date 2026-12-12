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
 
unsigned char time[9];
unsigned char log[11],read_log[11];
unsigned char pos = 0,log_count = 0,log_index = 0;
extern unsigned char sec,return_time;
unsigned char long_press_key = 0;
char spassword[4] = {'1','1','0','0'};

unsigned char *menu[] = {"VIEW LOG","CLEAR LOG","DOWNLOAD LOG","SET TIME","CHANGE PASSWD"};

static void get_time()
{
        unsigned char clock_reg[3];
        
        clock_reg[0] = read_ds1307(HOUR_ADDR); // HH -> BCD 
        clock_reg[1] = read_ds1307(MIN_ADDR); // MM -> BCD 
        clock_reg[2] = read_ds1307(SEC_ADDR); // SS -> BCD 
    
        // HH -> 
        time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
        time[1] = (clock_reg[0] & 0x0F) + '0';
        clcd_putch(time[0],LINE2(0));
        clcd_putch(time[1],LINE2(1));
        clcd_putch(':',LINE2(2));
        
        // MM 
        time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
        time[3] = (clock_reg[1] & 0x0F) + '0';
        clcd_putch(time[2],LINE2(3));
        clcd_putch(time[3],LINE2(4));
        clcd_putch(':',LINE2(5));
        
        // SS
        time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
        time[5] = (clock_reg[2] & 0x0F) + '0';
        clcd_putch(time[4],LINE2(6));
        clcd_putch(time[5],LINE2(7));
        time[8] = '\0';
}

void display_dashboard(unsigned char event[],unsigned int speed)
{
    clcd_print("TIME     EV  SP",LINE1(0));
    get_time();
    clcd_print(event, LINE2(9));
    clcd_putch((speed/10)%10 +'0',LINE2(13));
    clcd_putch((speed % 10) +'0',LINE2(14));
    
}

void log_car_event(unsigned char event[], unsigned int speed)
{
    unsigned char addr ;
    get_time();
    strncpy(log,time,6);
    strncpy(&log[6],event,2);
    log[8] = (speed / 10) + '0';
    log[9] = (speed % 10) + '0';
    log[10] = '\0';
    
    if(pos++ == 10)
        pos;
    
    addr = pos * 10;
    
    if(pos == 10)
        pos = 0;
    
    eeprom_at24c04_str_write(addr,log);
    if(log_count < 10)
    {
        log_count++;
    }
        
}

void eeprom_at24c04_str_write(unsigned char memory_loc,char *data)
{
    while(*data != '\0')
    {
        write_external_eeprom(memory_loc,*data);
        data++;
        memory_loc++;
    }

}

unsigned char check_password(unsigned char key,unsigned char reset_flag)
{
    
    static char npassword[4];
    static char i;
    static unsigned char attempts_rem = 3;
    
    if(reset_flag == RESET_PASSWORD)
    {
        attempts_rem = 3;
        
        npassword[0] = '\0';
        npassword[1] = '\0';
        npassword[2] = '\0';
        npassword[3] = '\0';
        
        i = 0;
        key = 0xFF;
        return_time = 5;
       
    }
    
    if(return_time == 0)
    {
        return RETURN_BACK;
    }
    
    /*entering password sw4 = 1 sw5 = 0*/
    
    __delay_ms(50);
    
    if(key == SW4 && i < 4)
    {
        npassword[i] = '1';
        clcd_putch('*',LINE2(6 + i));
        i++;
        return_time = 5;
    }
    else if(key == SW5 && i < 4)
    {
        npassword[i] = '0';
        clcd_putch('*',LINE2(6+i));
        i++;
        return_time = 5;
        
    }
    if(i == 4)
    {
       
        if(strncmp(spassword,npassword,4) == 0)
        {
            return LOGIN_SUCCESS;
        }
        else
        {
            attempts_rem--;
            
            if(attempts_rem == 0)
            {
                sec = 90;
                
                clear_display();
                clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                __delay_us(100);
                
                clcd_print("You Are Blocked",LINE1(0));
                clcd_print("Wait for...90 sec",LINE2(0));
                
                while(sec)
                {
                    clcd_putch((sec / 10) + '0' , LINE2(11));
                    clcd_putch((sec % 10) + '0' , LINE2(12));
                }
                
                attempts_rem = 3;
            }
            else
            {
                clear_display();
                clcd_print("Wrong Password ",LINE1(0));
                clcd_putch(attempts_rem + '0',LINE2(0));
                clcd_print(" Attempt Remain",LINE2(1));
                __delay_ms(4000);
            }
            
            clear_display();
            clcd_print("Enter Password  ",LINE1(0));
            i = 0;
            return_time = 5;
            clcd_write(DISP_ON_AND_CURSOR_ON,INST_MODE);
            __delay_us(100);
            
        }
    }
   
}


unsigned char menu_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char menu_pos = 0;
    static unsigned int delay = 0;
    static unsigned char long_press = 0;
    static unsigned char previous_key = ALL_RELEASED;

    unsigned char level_key;

    level_key = read_digital_keypad(LEVEL_DETECTION);

    if(reset_flag == RESET_MENU)
    {
        menu_pos = 0;
        delay = 0;
        long_press = 0;
        previous_key = ALL_RELEASED;
        long_press_key = 0;
        clear_display();
    }

    if(level_key == SW4 || level_key == SW5)
    {
        if(previous_key == ALL_RELEASED)
        {
            previous_key = level_key;
            delay = 0;
        }

        if(previous_key == level_key && long_press == 0)
        {
            if(delay < 30)
                delay++;

            if(delay >= 30)
            {
                long_press = 1;

                if(level_key == SW4)
                    long_press_key = L_SW4;
                else
                    long_press_key = L_SW5;
            }
        }

        __delay_ms(10);
    }
    else
    {
        if(previous_key == SW4 && long_press == 0)
        {
            if(menu_pos < 4)
                menu_pos++;

            clear_display();
        }
        else if(previous_key == SW5 && long_press == 0)
        {
            if(menu_pos > 0)
                menu_pos--;

            clear_display();
        }

        delay = 0;
        long_press = 0;
        previous_key = ALL_RELEASED;
    }

    clcd_putch(0x7E, LINE1(0));
    clcd_print(menu[menu_pos], LINE1(2));

    if(menu_pos < 4)
        clcd_print(menu[menu_pos + 1], LINE2(2));

    return menu_pos;
}


void eeprom_at24c04_str_read(unsigned char memory_loc, unsigned char *data)
{
    unsigned char i;

    for(i = 0; i < 10; i++)
    {
        data[i] = read_external_eeprom(memory_loc);
        memory_loc++;
    }

    data[10] = '\0';
}

void view_log(unsigned char key, unsigned char reset_flag)
{
    unsigned char add;
    static unsigned char log_index;

    clcd_print("# TIME     EV SP", LINE1(0));

    if(log_count == 0)
    {
        clcd_print("NO LOGS FOUND", LINE2(0));
    }
    else
    {
        if(reset_flag == RESET_VIEW_LOG)
        {
            log_index = 0;
        }

        if(key == SW4 && log_index < (log_count - 1))
        {
            log_index++;
        }
        else if(key == SW5 && log_index > 0)
        {
            log_index--;
        }

        add = ((pos - log_index + 10) % 10) * 10;

        eeprom_at24c04_str_read(add, read_log);

        clcd_putch(log_index + '0', LINE2(0));

        clcd_putch(read_log[0], LINE2(2));
        clcd_putch(read_log[1], LINE2(3));
        clcd_putch(':', LINE2(4));
        clcd_putch(read_log[2], LINE2(5));
        clcd_putch(read_log[3], LINE2(6));
        clcd_putch(':', LINE2(7));
        clcd_putch(read_log[4], LINE2(8));
        clcd_putch(read_log[5], LINE2(9));

        clcd_putch(read_log[6], LINE2(11));
        clcd_putch(read_log[7], LINE2(12));

        clcd_putch(read_log[8], LINE2(14));
        clcd_putch(read_log[9], LINE2(15));
    }
}

void clear_log(void)
{
    log_count = 0;
    pos = 0;
}

void download_log(void)
{
    unsigned char i, add;

    if(log_count == 0)
    {
        puts("NO LOGS FOUND\r\n");
    }
    else
    {
        puts("TIME    EVENT  SPEED\r\n");

        for(i = 0; i < log_count; i++)
        {
            add = ((pos - i + 10) % 10) * 10;

            eeprom_at24c04_str_read(add, read_log);

            putchar(read_log[0]);
            putchar(read_log[1]);
            putchar(':');
            putchar(read_log[2]);
            putchar(read_log[3]);
            putchar(':');
            putchar(read_log[4]);
            putchar(read_log[5]);

            putchar(' ');
            putchar(read_log[6]);
            putchar(read_log[7]);

            puts("     ");
            putchar(read_log[8]);
            putchar(read_log[9]);

            puts("\r\n");
        }
    }
}


unsigned char set_time(unsigned char key, unsigned char reset_flag)
{
    static unsigned char hours, minutes, seconds, field;

    if(reset_flag == RESET_MENU)
    {
        seconds = read_ds1307(SEC_ADDR);
        minutes = read_ds1307(MIN_ADDR);
        hours = read_ds1307(HOUR_ADDR);

        seconds = ((seconds >> 4) & 0x07) * 10 + (seconds & 0x0F);
        minutes = ((minutes >> 4) & 0x07) * 10 + (minutes & 0x0F);
        hours = ((hours >> 4) & 0x03) * 10 + (hours & 0x0F);

        field = 0;

        clear_display();
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        clcd_print("HH:MM:SS", LINE1(4));
    }
    else if(key == SW4)
    {
        if(field == 0)
        {
            seconds++;
            if(seconds > 59)
                seconds = 0;
        }
        else if(field == 1)
        {
            minutes++;
            if(minutes > 59)
                minutes = 0;
        }
        else if(field == 2)
        {
            hours++;
            if(hours > 23)
                hours = 0;
        }
    }
    else if(key == SW5)
    {
        field++;
        if(field > 2)
            field = 0;
    }
    else if(key == SW6)
    {
        write_ds1307(SEC_ADDR, ((seconds / 10) << 4) | (seconds % 10));
        write_ds1307(MIN_ADDR, ((minutes / 10) << 4) | (minutes % 10));
        write_ds1307(HOUR_ADDR, ((hours / 10) << 4) | (hours % 10));

        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        return 1;
    }

    clcd_putch((hours / 10) + '0', LINE2(4));
    clcd_putch((hours % 10) + '0', LINE2(5));
    clcd_putch(':', LINE2(6));

    clcd_putch((minutes / 10) + '0', LINE2(7));
    clcd_putch((minutes % 10) + '0', LINE2(8));
    clcd_putch(':', LINE2(9));

    clcd_putch((seconds / 10) + '0', LINE2(10));
    clcd_putch((seconds % 10) + '0', LINE2(11));

   
    return 0;
}


unsigned char change_password(unsigned char key, unsigned char reset_flag)
{
    static char new_password[4];
    static char confirm_password[4];
    static unsigned char i, state;

    if(reset_flag == RESET_MENU)
    {
        i = 0;
        state = 0;
        clear_display();
        clcd_print("ENTER NEW PWD", LINE1(0));
    }

    if(key == SW4 && i < 4)
    {
        if(state == 0)
            new_password[i] = '1';
        else
            confirm_password[i] = '1';

        clcd_putch('*', LINE2(6 + i));
        i++;
    }
    else if(key == SW5 && i < 4)
    {
        if(state == 0)
            new_password[i] = '0';
        else
            confirm_password[i] = '0';

        clcd_putch('*', LINE2(6 + i));
        i++;
    }

    if(i == 4)
    {
        i = 0;

        if(state == 0)
        {
            state = 1;
            clear_display();
            clcd_print("RE-ENTER NEW PWD", LINE1(0));
        }
        else
        {
            if(strncmp(new_password, confirm_password, 4) == 0)
            {
                strncpy(spassword, new_password, 4);

                clear_display();
                clcd_print("PASSWORD CHANGED", LINE1(0));
                clcd_print("SUCCESSFULLY", LINE2(0));
                __delay_ms(2000);
                return 1;
            }
            else
            {
                state = 0;
                clear_display();
                clcd_print("PASSWORD MISMATCH", LINE1(0));
                __delay_ms(2000);
                clear_display();
                clcd_print("ENTER NEW PWD", LINE1(0));
            }
        }
    }

    return 0;
}