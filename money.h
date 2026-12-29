/* money.h - expected income from estates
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
#ifndef INCLUDE_MONOPAI_MONEY_H
#define INCLUDE_MONOPAI_MONEY_H

#include "estate.h"
#include "turn.h"

/* expected rent of an estate per turn of one opponent, level is the number
 * of houses (5 is a hotel) for streets and the number of owned estates of
 * the same type minus one for the others */
double money_income(estate_info_t*, visit_t*, int level);

/* expected rent per turn of one opponent */
void money_print_estates(visit_t*);

/* number of turns (of one opponent) to earn back investments */
void money_print_groups(visit_t*);

#endif /* INCLUDE_MONOPAI_MONEY_H */
