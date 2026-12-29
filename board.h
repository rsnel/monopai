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
 * $Id: board.h 22 2004-08-12 21:59:41Z rsnel $
 */
#ifndef INCLUDE_MONOPAI_BOARD_H
#define INCLUDE_MONOPAI_BOARD_H

#include <stdio.h>
#include "estate.h"

typedef enum { Go, Jail1, Jail2, Jail3, FreeParking, GoToJail, Estate,
	Chance, CChest, Tax, JustVisiting } field_type_t;

typedef struct field_s {
	char name[80];
	struct field_s *prev;
	struct field_s *next;
	field_type_t type;
	double probability;
	double pips; /* sum of probability*(number thrown) */
	double special; /* part of probability due to PROCEEDTOTYPE */
	estate_info_t *einfo;
	int amount; /* of tax */
	void (*onproceed)(struct field_s*, void*);
	void (*onreceed)(struct field_s*, void*);
	void (*onland)(struct field_s*, void*);
	void (*onpass)(struct field_s*, void*);
	void *data;
} field_t;

extern field_t fields[43];

extern int go_salary;
extern int start_cash;
extern int jail_fine;

void board_init(FILE*);

void board_prob_init();

field_t *board_resolve(char*);

field_t *board_resolve_bytype(field_type_t);

void field_print(field_t*);

#endif /* INCLUDE_MONOPAI_BOARD_H */
