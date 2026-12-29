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

#include "turn.h"

/* expected rent per turn of one opponent */
void money_print_estates(visit_t*);

/* number of turns (of one opponent) to earn back investments */
void money_print_groups(visit_t*);

#endif /* INCLUDE_MONOPAI_MONEY_H */
