/* money.c - expected income from estates
 *
 * Copyright (C) 2026 Rik Snel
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
 * $Id$
 */
#include <stdio.h>
#include <stdlib.h>
#include "monopai.h"
#include "board.h"
#include "estate.h"
#include "turn.h"
#include "money.h"

/* average of two dice */
#define AVERAGE_THROW 7

static int no_levels(estate_type_t type) {
	switch (type) {
		case Station: return 4;
		case Utility: return 2;
		default: return 6;
	}
}

/* level is the number of houses (5 is a hotel) for streets and
 * the number of owned estates of the same type minus one for the others */
static double income(estate_info_t *e, visit_t *v, int level) {
	int street[6] = {
		e->rent.street.no_buildings, e->rent.street.one_house,
		e->rent.street.two_houses, e->rent.street.three_houses,
		e->rent.street.four_houses, e->rent.street.hotel };
	int station[4] = {
		e->rent.station.one, e->rent.station.two,
		e->rent.station.three, e->rent.station.four };
	int utility[2] = {
		e->rent.utility.one_factor, e->rent.utility.two_factor };

	switch (e->type) {
		case Station:
			/* the card says: pay double rent */
			return station[level]*(v->number + v->special);
		case Utility:
			/* the card says: throw again and pay the high factor */
			return utility[level]*v->pips + 
				utility[1]*AVERAGE_THROW*v->special;
		default:
			return street[level]*v->number;
	}
}

double money_income(estate_info_t *e, visit_t *visits, int level) {
	int i;
	for (i = 0; i < 43; i++) 
		if (fields[i].einfo == e) return income(e, &visits[i], level);
	FATAL("estate is not on the board\n");
}

void money_print_estates(visit_t *visits) {
	int i, k;
	printf("expected rent per turn of one opponent, with 0-4 houses and "
			"a hotel\n(or with 1, 2, ... owned of the same type)\n");
	for (i = 0; i < 43; i++) {
		if (fields[i].type != Estate) continue;
		printf("%-28s", fields[i].name);
		for (k = 0; k < no_levels(fields[i].einfo->type); k++) 
			printf(" %9.3lf", income(fields[i].einfo, 
						&visits[i], k));
		printf("\n");
	}
}

/* everything of this type is owned by the same player */
static double group_income(estate_type_t type, visit_t *visits, int level) {
	int i;
	double sum = 0;
	for (i = 0; i < 43; i++) {
		if (fields[i].type != Estate) continue;
		if (fields[i].einfo->type != type) continue;
		sum += income(fields[i].einfo, &visits[i], level);
	}
	/* double rent for a complete group without houses */
	if (house_prices[type] && level == 0) sum *= 2;
	return sum;
}

void money_print_groups(visit_t *visits) {
	int i, k, no, price;
	double last, now;
	printf("turns of one opponent needed to earn back a complete group, "
			"and after that\neach next house on all its streets\n");
	printf("%-28s %9s %9s %9s %9s %9s %9s\n", "", "ground", "1st", 
			"2nd", "3rd", "4th", "hotel");
	for (i = 0; i < 10; i++) {
		no = price = 0;
		for (k = 0; k < 28; k++) {
			if (estates[k].type != i) continue;
			no++;
			price += estates[k].price;
		}
		last = group_income(i, visits, 
				house_prices[i]?0:no_levels(i) - 1);
		printf("%-28s %9.1lf", estate_type_names[i], price/last);
		for (k = 1; house_prices[i] && k < 6; k++) {
			now = group_income(i, visits, k);
			printf(" %9.1lf", no*house_prices[i]/(now - last));
			last = now;
		}
		printf("\n");
	}
}
