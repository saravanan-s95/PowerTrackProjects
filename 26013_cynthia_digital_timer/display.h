#ifndef DISPLAY_H
#define DISPLAY_H

#define DEFAULT_SCREEN      0x01
#define CONFIG_SCREEN       0x02
#define SET_TIME_DATE       0x03
#define SET_VIEW_ALARM      0x04
#define SET_DATE_TIME_MENU  0x05
#define SET_DATE            0x06
#define SET_TIME            0x07
#define SET_EVENT           0x08
#define EVENT_MENU          0x09

#define MAX_EVENTS          10
#define RESET_VIEW_EVENT    1
#define RESET_NOTHING       0

extern unsigned char event_count;
extern unsigned char event_index;

extern unsigned char event_time[2];
extern unsigned char duration[3];
extern unsigned char am_pm_pos;
extern unsigned char event_type_pos;
extern unsigned char event_pos;

void get_time(void);
void get_date(void);
void display_date_time(void);
void display_date_time_menu(unsigned char menu_pos);
void display_config_menu(unsigned char menu_pos);
void display_event_menu(unsigned char menu_pos);
void display_set_date(void);
void display_set_time(void);
void get_event_data(unsigned char *ptr);
void display_set_event(void);
void display_view_event(void);
void event_increment(void);
void event_next_field(void);
void read_event_data(void);
void display_default_event(void);

void init_event_storage(void);
unsigned char save_event_data(unsigned char *ptr);
unsigned char load_event_data(unsigned char index);
void view_event(unsigned char key, unsigned char reset_flag);

#endif