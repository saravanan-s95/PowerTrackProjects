#ifndef CBB_H
#define CBB_H

#define DASHBOARD_SCREEN       0x01
#define PASSWORD_SCREEN        0x02
#define MAIN_MENU_SCREEN       0x03
#define VIEW_LOG_SCREEN        0x04
#define CLEAR_LOG_SCREEN       0x05
#define DOWNLOAD_LOG_SCREEN    0x06
#define SET_TIME_SCREEN        0x07
#define CHANGE_PASSWORD_SCREEN 0x08

#define MAX_LOGS               5
#define LOG_START_ADDRESS      0x10
#define LOG_SIZE               12

void cbb_init(void);

void cbb_save_password(unsigned char password[]);
void cbb_load_password(unsigned char password[]);
unsigned char cbb_check_password(unsigned char entered[]);

void cbb_save_log(unsigned char event[], unsigned int speed);
void cbb_display_log(unsigned char index);
void cbb_clear_logs(void);
void cbb_download_logs(void);

void display_dashboard(unsigned char event[], unsigned int speed);
void display_password(unsigned char pass_index);
void display_menu(unsigned char menu_index);
void display_selected_screen(unsigned char screen_flag);

void display_change_password(unsigned char change_stage,
                             unsigned char pass_index);

void display_set_time(unsigned char hour,
                      unsigned char minute,
                      unsigned char second,
                      unsigned char stage);

void cbb_idle_timeout(unsigned char key,
                      unsigned char *screen_flag);

#endif