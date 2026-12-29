/* board.h - everything about the board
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
 * $Id: board.c 22 2004-08-12 21:59:41Z rsnel $
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "monopai.h"
#include "board.h"
#include "estate.h"
#include "line_in.h"

field_t fields[43];

int go_salary;
int start_cash;
int jail_fine;

field_type_t default_types[43] = {
	Go, Estate, CChest, Estate, Tax,
	Estate, Estate, Chance, Estate, Estate,
	JustVisiting, Estate, Estate, Estate, Estate,
	Estate, Estate, CChest, Estate, Estate,
	FreeParking, Estate, Chance, Estate, Estate,
	Estate, Estate, Estate, Estate, Estate,
	GoToJail, Estate, Estate, CChest, Estate,
	Estate, Chance, Estate, Tax, Estate,
	Jail1, Jail2, Jail3
};

estate_type_t default_etypes[43] = {
	-1, DarkPurple, -1, DarkPurple, -1,
	Station, LightBlue, -1, LightBlue, LightBlue,
	-1, Purple, Utility, Purple, Purple,
	Station, Orange, -1, Orange, Orange,
	-1, Red, -1, Red, Red,
	Station, Yellow, Yellow, Utility, Yellow,
	-1, Green, Green, -1, Green,
	Station, -1, DarkBlue, -1, DarkBlue,
	-1, -1, -1
};

static void scan_station(estate_info_t *e, char *money) {
	if (sscanf(money, "%d,%d,%d,%d", &e->rent.station.one,
				&e->rent.station.two,
				&e->rent.station.three,
				&e->rent.station.four) != 4) {
		FATAL("format error\n");
	}
}

static void scan_utility(estate_info_t *e, char *money) {
	if (sscanf(money, "%d,%d", &e->rent.utility.one_factor,
				&e->rent.utility.two_factor) != 2) {
		FATAL("format error\n");
	}
}

static void scan_street(estate_info_t *e, char *money) {
	if (sscanf(money, "%d,%d,%d,%d,%d,%d", &e->rent.street.no_buildings,
				&e->rent.street.one_house,
				&e->rent.street.two_houses,
				&e->rent.street.three_houses,
				&e->rent.street.four_houses,
				&e->rent.street.hotel) != 6) {
		FATAL("format error\n");
		exit(1);
	}
}

static void add_name(field_t *f, field_type_t type, estate_type_t etype, 
		int *eno, FILE *fp) {
	char *money;
	line_in(f->name, fp);
	f->type = type;
	f->amount = 0;
	if (type == Go || type == Tax) {
		money = strchr(f->name, ',');
		if (!money) FATAL("format error\n");
		*money = '\0';
		money++;
		if (type == Go) {
			if (sscanf(money, "%d,%d,%d", &go_salary, &start_cash,
						&jail_fine) != 3)
				FATAL("format error\n");
		} else if (sscanf(money, "%d", &f->amount) != 1)
			FATAL("format error\n");
	}
	if (type == Estate) {
		f->einfo = &estates[(*eno)++];
		f->einfo->next = NULL;
		f->einfo->type = etype;
		money = strchr(f->name, ',');
		if (!money) FATAL("format error\n");
		*money = '\0';
		money++;
		if (sscanf(money, "%d", &f->einfo->price) != 1) 
			FATAL("format error\n");
		money = strchr(money, ',');
		if (!money) FATAL("format error\n");
		money++;
		switch (f->einfo->type) {
			case Station:
				scan_station(f->einfo, money);
				break;
			case Utility:
				scan_utility(f->einfo, money);
				break;
			default:
				scan_street(f->einfo, money);
				break;
		}
	} else f->einfo = NULL;
}

void board_init(FILE *fp) {
	int i, estate_no = 0;
	for (i = 0; i < 43; i++) {
		add_name(&fields[i], default_types[i], default_etypes[i], 
				&estate_no, fp);
		if (i > 0 && i < 40) fields[i].prev = &fields[i-1];
		if (i < 39) fields[i].next = &fields[i+1];
	}
	fields[0].prev = &fields[39];
	fields[39].next = &fields[0];
	fields[40].prev = NULL;
	fields[40].next = &fields[11];
	fields[41].prev = NULL;
	fields[41].next = &fields[11];
	fields[42].prev = NULL;
	fields[42].next = &fields[11];
}

void board_prob_init() {
	int i;
	for (i = 0; i < 43; i++) {
		fields[i].probability = 0;
		fields[i].pips = 0;
		fields[i].special = 0;
	}
}

field_t *board_resolve(char *name) {
	int i;
	field_t *f;
	for (i = 0; i < 43; i++) {
		f = &fields[i];
		if (!strcmp(name, f->name)) return f;
	}
	FATAL("unable to resolve %s\n", name);
}

field_t *board_resolve_bytype(field_type_t type) {
	int i;
	field_t *f;
	for (i = 0; i < 43; i++) {
		f = &fields[i];
		if (f->type == type) return f;
	}
	FATAL("nonexistent type\n");
}

void field_print(field_t *f) {
	VERBOSE("%s", f->name);
}

