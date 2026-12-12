/* 
 * File:   cbb.h
 * Author: Cynthia G
 *
 * Created on 6 November, 2026, 12:39 PM
 */

#ifndef CCB_H
#define	CCB_H

#define DASHBOARD_SCREEN        0X01
#define PASSWORD_SCREEN         0x02
#define MAIN_MENU_SCREEN        0x03
#define VIEW_LOG_SCREEN         0x04
#define SET_TIME_SCREEN         0x05
#define CHANGE_PASSWORD_SCREEN  0x06
#define CLEAR_LOG_SCREEN        0X07
#define DOWNLOAD_LOG_SCREEN     0X08

#define RESET_NOTHING           0x00
#define RESET_PASSWORD          0xf1
#define RESET_MENU              0xf2
#define RESET_VIEW_LOG          0xf3

#define RETURN_BACK             0xAA
#define LOGIN_SUCCESS           0xFF


void display_dashboard(unsigned char event[],unsigned int speed);
void log_car_event(unsigned char event[], unsigned int speed);
void eeprom_at24c04_str_write(unsigned char memory_loc,char *data);
unsigned char check_password(unsigned char key,unsigned char reset_flag);
unsigned char  menu_screen(unsigned char key,unsigned char reset_flag);
void eeprom_at24c04_str_read(unsigned char memory_loc, unsigned char *data);
void view_log(unsigned char key,unsigned char reset_flag);
void clear_log(void);
void download_log(void);
unsigned char set_time(unsigned char key, unsigned char reset_flag);
unsigned char change_password(unsigned char key, unsigned char reset_flag);
#endif	/* CCB_H */

