/* 
 * File:   microoven.h
 * Author: Cynthia G
 *
 * Created on December 1, 2026, 8:12 PM
 */

#ifndef MICROOVEN_H
#define	MICROOVEN_H

void power_on_screen(void);
void clear_screen(void);
void display_menu_screen(void);
void set_time(unsigned char key,unsigned char reset_flag);
void display_time(void);
void set_temp(unsigned char key,unsigned char reset_flag);
void heat_food(void);

#endif	/* MICROOVEN_H */

