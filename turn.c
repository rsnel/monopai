/* turn.c - a complete turn, including doubles and jail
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
#include <string.h>
#include <math.h>
#include "monopai.h"
#include "board.h"
#include "player.h"
#include "roll.h"
#include "turn.h"

#define MAX_TURNS 100000
#define EPSILON 1e-14

/* throw once from every field in from, chance is the probability
 * of the kind of throw (doubles or not) that roll_func does */
static void throw_dice(double *from, void (*roll_func)(player_t*), 
		double chance, double *to, visit_t *visits) {
	int i;
	player_t p;
	board_prob_init();
	for (i = 0; i < 43; i++) {
		if (from[i] == 0) continue;
		memset(&p, 0, sizeof(p));
		directly(&p, &fields[i]);
		p.probability = from[i]*chance;
		(*roll_func)(&p);
	}
	for (i = 0; i < 43; i++) {
		to[i] += fields[i].probability;
		visits[i].number += fields[i].probability;
		visits[i].pips += fields[i].pips;
		visits[i].special += fields[i].special;
	}
}

void turn(double *start, double *end, visit_t *visits, int pay) {
	int i, k;
	int jail1 = board_resolve_bytype(Jail1) - fields;
	int jail2 = board_resolve_bytype(Jail2) - fields;
	int jail3 = board_resolve_bytype(Jail3) - fields;
	int visiting = board_resolve_bytype(JustVisiting) - fields;
	double at[43], next[43], jail[43];

	for (i = 0; i < 43; i++) {
		at[i] = start[i];
		jail[i] = end[i] = 0;
	}
	memset(visits, 0, 43*sizeof(*visits));

	if (pay) at[visiting] += at[jail1] + at[jail2] + at[jail3];
	else {
		jail[jail1] = at[jail1];
		jail[jail2] = at[jail2];
		jail[jail3] = at[jail3];

		/* doubles: free, but no extra throw */
		throw_dice(jail, roll_eq, 1./6., end, visits);

		/* no doubles: wait, or pay and go after the third time */
		end[jail2] += 5./6.*jail[jail1];
		end[jail3] += 5./6.*jail[jail2];
		jail[jail1] = jail[jail2] = 0;
		throw_dice(jail, roll_neq, 5./6., end, visits);
	}
	at[jail1] = at[jail2] = at[jail3] = 0;

	for (k = 0; k < 3; k++) {
		throw_dice(at, roll_neq, 5./6., end, visits);
		if (k == 2) break;
		for (i = 0; i < 43; i++) next[i] = 0;
		throw_dice(at, roll_eq, 1./6., next, visits);

		/* going to jail ends the turn */
		end[jail1] += next[jail1];
		next[jail1] = 0;
		memcpy(at, next, sizeof(at));
	}

	/* three times doubles */
	for (i = 0; i < 43; i++) {
		end[jail1] += at[i]/6.;
		visits[jail1].number += at[i]/6.;
	}
}

int turn_equilibrium(double *equi, visit_t *visits, int pay) {
	int i, k;
	double out[43], diff;

	for (i = 0; i < 43; i++) equi[i] = i==0;

	for (k = 1; k <= MAX_TURNS; k++) {
		turn(equi, out, visits, pay);
		diff = 0;
		for (i = 0; i < 43; i++) {
			diff += fabs(out[i] - equi[i]);
			equi[i] = out[i];
		}
		if (diff < EPSILON) return k;
	}
	FATAL("no equilibrium after %d turns\n", MAX_TURNS);
}
