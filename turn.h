/* turn.h - a complete turn, including doubles and jail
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
#ifndef INCLUDE_MONOPAI_TURN_H
#define INCLUDE_MONOPAI_TURN_H

/* expected number of times that a field is landed on */
typedef struct {
	double number;
	double pips; /* sum of probability*(number thrown) */
	double special; /* part of number due to PROCEEDTOTYPE */
} visit_t;

/* start and end are distributions over the 43 fields, if pay is set, then
 * the player buys himself out of jail immediately, otherwise he tries to
 * throw doubles and only pays after the third failure */
void turn(double *start, double *end, visit_t *visits, int pay);

/* iterate turn until the distribution doesn't change anymore,
 * returns the number of turns needed */
int turn_equilibrium(double *equi, visit_t *visits, int pay);

#endif /* INCLUDE_MONOPAI_TURN_H */
