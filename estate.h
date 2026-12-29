/* estate.h - everything about the types of estates
 *
 * Copyright (C) 2004 Rik Snel <snel@phys.uu.nl>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; only version 2 of the License, not
 * any other version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA. 
 *
 * $Id: estate.h 20 2004-08-12 13:44:20Z rsnel $
 */
#ifndef INCLUDE_MONOPAI_ESTATE_H
#define INCLUDE_MONOPAI_ESTATE_H

#include <stdio.h>

typedef enum { ENone = -1, DarkPurple, LightBlue, Purple, Orange, Red,
	Yellow, Green, DarkBlue, Station, Utility } estate_type_t;

/* every player (and the bank) has a linked list of owned estates */
typedef struct estate_info_s {
	struct estate_info_s *next;
	int price;
	estate_type_t type;
	union {
		struct {
			int no_buildings;
			int one_house;
			int two_houses;
			int three_houses;
			int four_houses;
			int hotel;
		} street;
		struct {
			int one;
			int two;
			int three;
			int four;
		} station;
		struct {
			int one_factor;
			int two_factor;
		} utility;
	} rent;
} estate_info_t;

extern char estate_type_names[10][128];

/* price of one house, 0 if it is not possible to build */
extern int house_prices[10];

extern estate_info_t estates[28];

void estate_init(FILE*);

estate_type_t estate_resolve(char*);

#endif /* INCLUDE_MONOPAI_ESTATE_H */
