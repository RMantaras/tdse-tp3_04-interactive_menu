/*
 * Copyright (c) 2023 Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @file   : task_menu.c
 * @date   : Set 26, 2023
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 * @version	v1.0.0
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_menu_attribute.h"
#include "task_menu_interface.h"
#include "display.h"

/********************** macros and definitions *******************************/
#define G_TASK_MEN_CNT_INI			0ul
#define G_TASK_MEN_TICK_CNT_INI		0ul

#define MOTOR_QTY 					2ul

#define DEL_MEN_XX_MIN				0ul
#define DEL_MEN_XX_MED				50ul
#define DEL_MEN_XX_MAX				5000ul

const char* task_menu_motor_option_string [] = {[POWER] = "POWER" , [SPEED] = "SPEED" , [SPIN] = "SPIN" };

const uint32_t task_menu_motor_speed[] = {0,1,2,3,4,5,6,7,8,9};

const char* task_menu_motor_power_string [] = {[ON] = "ON" , [OFF] = "OFF" };

const char* task_menu_motor_spin_string [] = {[LEFT] = "L" , [OFF] = "R" };
/********************** internal data declaration ****************************/
task_menu_motor_t task_menu_motors[MOTOR_QTY] = {
{OFF , 0 , LEFT},
{OFF , 0 , LEFT},
};

task_menu_dta_t task_menu_dta =
	{DEL_MEN_XX_MIN, ST_MEN_XX_IDLE, EV_MEN_ENT_IDLE, false , 0 , 0};


#define MENU_DTA_QTY	(sizeof(task_menu_dta)/sizeof(task_menu_dta_t))

/********************** internal functions declaration ***********************/
void task_menu_statechart(void);
void display_show_idle(void);
void display_show_motor(uint8_t);
void display_show_option(task_menu_motor_option_t);
void display_show_choose(task_menu_motor_option_t , uint8_t);

/********************** internal data definition *****************************/
const char *p_task_menu 		= "Task Menu (Interactive Menu)";
const char *p_task_menu_ 		= "Non-Blocking & Update By Time Code";

/********************** external data declaration ****************************/
uint32_t g_task_menu_cnt;
volatile uint32_t g_task_menu_tick_cnt;

/********************** external functions definition ************************/
void task_menu_init(void *parameters)
{
	task_menu_dta_t *p_task_menu_dta;
	task_menu_st_t	state;
	task_menu_ev_t	event;
	bool b_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - %s", GET_NAME(task_menu_init), p_task_menu);
	LOGGER_INFO("  %s is a %s", GET_NAME(task_menu), p_task_menu_);

	/* Init & Print out: Task execution counter */
	g_task_menu_cnt = G_TASK_MEN_CNT_INI;
	LOGGER_INFO("   %s = %lu", GET_NAME(g_task_menu_cnt), g_task_menu_cnt);

	init_queue_event_task_menu();

	/* Update Task Actuator Configuration & Data Pointer */
	p_task_menu_dta = &task_menu_dta;

	/* Init & Print out: Task execution FSM */
	state = ST_MEN_XX_IDLE;
	p_task_menu_dta->state = state;

	event = EV_MEN_ENT_IDLE;
	p_task_menu_dta->event = event;

	b_event = false;
	p_task_menu_dta->flag = b_event;

	LOGGER_INFO(" ");
	LOGGER_INFO("   %s = %lu   %s = %lu   %s = %s",
				 GET_NAME(state), (uint32_t)state,
				 GET_NAME(event), (uint32_t)event,
				 GET_NAME(b_event), (b_event ? "true" : "false"));

	/* Init & Print out: LCD Display */

	displayInit( DISPLAY_CONNECTION_GPIO_4BITS );
	/*
    displayCharPositionWrite(0, 0);
	displayStringWrite("TdSE Bienvenidos");

	displayCharPositionWrite(0, 1);
	displayStringWrite("Test Nro: ");
	*/
	display_show_idle();
}

void task_menu_update(void *parameters)
{
	bool b_time_update_required = false;

	/* Protect shared resource */
	__asm("CPSID i");	/* disable interrupts */
    if (G_TASK_MEN_TICK_CNT_INI < g_task_menu_tick_cnt)
    {
		/* Update Tick Counter */
    	g_task_menu_tick_cnt--;
    	b_time_update_required = true;
    }
    __asm("CPSIE i");	/* enable interrupts */

    while (b_time_update_required)
    {
		/* Update Task Counter */
		g_task_menu_cnt++;

		/* Run Task Menu Statechart */
    	task_menu_statechart();

    	/* Protect shared resource */
		__asm("CPSID i");	/* disable interrupts */
		if (G_TASK_MEN_TICK_CNT_INI < g_task_menu_tick_cnt)
		{
			/* Update Tick Counter */
			g_task_menu_tick_cnt--;
			b_time_update_required = true;
		}
		else
		{
			b_time_update_required = false;
		}
		__asm("CPSIE i");	/* enable interrupts */
	}
}

void task_menu_statechart(void)
{
	task_menu_dta_t *p_task_menu_dta;
	char menu_str[8];

    /* Update Task Menu Data Pointer */
	p_task_menu_dta = &task_menu_dta;

	if (true == any_event_task_menu())
	{
		p_task_menu_dta->flag = true;
		p_task_menu_dta->event = get_event_task_menu();
	}

	switch (p_task_menu_dta->state)
	{
		case ST_MEN_XX_IDLE:

			if ((true == p_task_menu_dta->flag) && (EV_MEN_ENT_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->flag = false;
				p_task_menu_dta->state = ST_MEN_XX_ACTIVE;
				p_task_menu_dta->n_motor = 0;
				display_show_motor(p_task_menu_dta->n_motor);
			}

			break;

		case ST_MEN_XX_ACTIVE:

			if ((true == p_task_menu_dta->flag) && (EV_MEN_NEX_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->flag = false;
				p_task_menu_dta->n_motor ++;
				if(p_task_menu_dta->n_motor == MOTOR_QTY) p_task_menu_dta->n_motor = 0;
				display_show_motor(p_task_menu_dta->n_motor);

			}
			if ((true == p_task_menu_dta->flag) && (EV_MEN_ESC_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->flag = false;
				p_task_menu_dta->state = ST_MEN_XX_IDLE;
				display_show_idle();

			}
			if ((true == p_task_menu_dta->flag) && (EV_MEN_ENT_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->flag = false;
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->n_option = 0;
				p_task_menu_dta->state = ST_MEN_XX_OPTION;
				display_show_option(p_task_menu_dta->n_option);
			}
			else
			{
				p_task_menu_dta->tick--;
				if (DEL_MEN_XX_MIN == p_task_menu_dta->tick)
				{

					/* Print out: LCD Display */
					display_show_idle();
					p_task_menu_dta->state = ST_MEN_XX_IDLE;
				}
			}

			break;
		case ST_MEN_XX_OPTION:
			if ((true == p_task_menu_dta->flag) && (EV_MEN_NEX_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->flag = false;
				p_task_menu_dta->n_option ++;
				if(p_task_menu_dta->n_option == 3) p_task_menu_dta->n_option = 0;
				display_show_option(p_task_menu_dta->n_option);

			}
			if ((true == p_task_menu_dta->flag) && (EV_MEN_ESC_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->flag = false;
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->state = ST_MEN_XX_ACTIVE;
				display_show_motor(p_task_menu_dta->n_motor);

			}
			if ((true == p_task_menu_dta->flag) && (EV_MEN_ENT_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->flag = false;
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->n_choose = 0;
				p_task_menu_dta->state = ST_MEN_XX_CHOOSE;
				display_show_choose(p_task_menu_dta->n_option ,p_task_menu_dta->n_choose );
			}
			else
			{
				p_task_menu_dta->tick--;
				if (DEL_MEN_XX_MIN == p_task_menu_dta->tick)
				{

					/* Print out: LCD Display */
					display_show_idle();
					p_task_menu_dta->state = ST_MEN_XX_IDLE;
				}
			}
			break;
		case ST_MEN_XX_CHOOSE:
			if ((true == p_task_menu_dta->flag) && (EV_MEN_NEX_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->flag = false;
				p_task_menu_dta->n_choose ++;
				switch(p_task_menu_dta->n_option){
				case POWER:
					if(p_task_menu_dta->n_choose == 2) p_task_menu_dta->n_choose = 0;
					break;
				case SPEED:
					if(p_task_menu_dta->n_choose == 10) p_task_menu_dta->n_choose = 0;
					break;
				case SPIN:
					if(p_task_menu_dta->n_choose == 2) p_task_menu_dta->n_choose = 0;
					break;
				}
				display_show_choose(p_task_menu_dta->n_option , p_task_menu_dta->n_choose);

			}
			if ((true == p_task_menu_dta->flag) && (EV_MEN_ESC_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->flag = false;
				p_task_menu_dta->tick = DEL_MEN_XX_MAX;
				p_task_menu_dta->state = ST_MEN_XX_OPTION;
				display_show_option(p_task_menu_dta->n_option);

			}
			if ((true == p_task_menu_dta->flag) && (EV_MEN_ENT_ACTIVE == p_task_menu_dta->event))
			{
				p_task_menu_dta->flag = false;
				p_task_menu_dta->state = ST_MEN_XX_IDLE;

				switch(p_task_menu_dta->n_option){
				case POWER:
					task_menu_motors[p_task_menu_dta->n_motor].power = p_task_menu_dta->n_choose;
					break;
				case SPEED:
					task_menu_motors[p_task_menu_dta->n_motor].speed = p_task_menu_dta->n_choose;
					break;
				case SPIN:
					task_menu_motors[p_task_menu_dta->n_motor].spin = p_task_menu_dta->n_choose;
					break;
				}

				display_show_idle();
			}
			else
			{
				p_task_menu_dta->tick--;
				if (DEL_MEN_XX_MIN == p_task_menu_dta->tick)
				{

					/* Print out: LCD Display */
					display_show_idle();
					p_task_menu_dta->state = ST_MEN_XX_IDLE;
				}
			}
			break;

		default:

			p_task_menu_dta->tick  = DEL_MEN_XX_MIN;
			p_task_menu_dta->state = ST_MEN_XX_IDLE;
			p_task_menu_dta->event = EV_MEN_ENT_IDLE;
			p_task_menu_dta->flag  = false;

			break;
	}
}

void display_show_idle(void){
	char menu_str[17];
	for (uint8_t i = 0 ; i < MOTOR_QTY ; i++){
		snprintf(menu_str, sizeof(menu_str), "MOTOR%d: %s,%lu,%s  ", i+1 , task_menu_motor_power_string[ task_menu_motors[i].power] , task_menu_motors[i].speed , task_menu_motor_spin_string[ task_menu_motors[i].spin]);
		displayCharPositionWrite(0, i);
		displayStringWrite(menu_str);
	}
}
void display_show_motor(uint8_t motor){
	char menu_str[17];
	snprintf(menu_str, sizeof(menu_str), " ENTER/NEXT/ESC ");
	displayCharPositionWrite(0, 0);
	displayStringWrite(menu_str);

	snprintf(menu_str, sizeof(menu_str), ">MOTOR%d          " , motor+1 );
	displayCharPositionWrite(0, 1);
	displayStringWrite(menu_str);

}
void display_show_option(task_menu_motor_option_t option){
	char menu_str[17];
	snprintf(menu_str, sizeof(menu_str), " ENTER/NEXT/ESC ");
	displayCharPositionWrite(0, 0);
	displayStringWrite(menu_str);

	snprintf(menu_str, sizeof(menu_str), ">%s              " , task_menu_motor_option_string[option] );
	displayCharPositionWrite(0, 1);
	displayStringWrite(menu_str);

}
void display_show_choose(task_menu_motor_option_t option , uint8_t n_choose){
	char menu_str[17];
	snprintf(menu_str, sizeof(menu_str), " ENTER/NEXT/ESC ");
	displayCharPositionWrite(0, 0);
	displayStringWrite(menu_str);

	switch(option){
	case POWER:
		snprintf(menu_str, sizeof(menu_str), ">%s               " , task_menu_motor_power_string[n_choose] );
		break;
	case SPEED:
		snprintf(menu_str, sizeof(menu_str), ">%d               " , n_choose );
		break;
	case SPIN:
		snprintf(menu_str, sizeof(menu_str), ">%s               " , task_menu_motor_spin_string[n_choose] );
		break;
	}

	displayCharPositionWrite(0, 1);
	displayStringWrite(menu_str);


}

/********************** end of file ******************************************/
