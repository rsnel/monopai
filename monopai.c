/* monopai.c - monopoly simulator/ai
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
 * $Id: monopai.c 22 2004-08-12 21:59:41Z rsnel $
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "monopai.h"
#include "board.h"
#include "mission.h"
#include "player.h"
#include "cclike.h"
#include "roll.h"
#include "line_in.h"

int debug = 0, quiet = 0;

char game[80];

double probs[41][41];
double dice_eq[41][41];
double dice_neq[41][41];
double dice_eqj[41][41];

double equi[41];
double out[41];
double test0[41];
double test1[41];
double test2[41];

int main(int argc, char **argv) {
	FILE *fp;
	player_t p;
	int i, j, k;

	fp = fopen("original", "r");
	if (!fp) FATAL("error: %s\n", strerror(errno));
	line_in(game, fp);
	VERBOSE("reading definitions for '%s'\n", game);
	estate_init(fp);
	board_init(fp);
	chance_init(fp);
	cchest_init(fp);
	fclose(fp);

	p.probability = 1;

	for (j = 0; j < 43; j++) {
		board_prob_init();
		directly(&p, &fields[j]);
		p.probability = 5./6.;
		roll_neq(&p);
		p.probability = 1./6.;
		roll_eq(&p);
		equi[j] = j==0;

		for (i = 0; i < 43; i++) {
#if 0
			fprintf(stderr, "%.9lf", fields[i].probability);
			field_print(&fields[i]);
			fprintf(stderr, "\n");
#endif
			probs[j][i] = fields[i].probability;
		}
		proceed(&p);
	}

	for (i = 0; i < 43; i++) {
		board_prob_init();
		directly(&p, &fields[i]);
		p.probability = 1./6.;
		roll_eq(&p);
		for (j = 0; j < 43; j++) 
			dice_eq[j][i] = fields[j].probability;
	}

	for (i = 0; i < 43; i++) {
		board_prob_init();
		directly(&p, &fields[i]);
		p.probability = 1./6.;
		accomplish_jail(&p);
		for (j = 0; j < 43; j++)
			dice_eqj[j][i] = fields[j].probability;
	}

	for (i = 0; i < 40; i++) {
		board_prob_init();
		directly(&p, &fields[i]);
		p.probability = 5./6.;
		roll_neq(&p);
		for (j = 0; j < 41; j++) 
			dice_neq[j][i] = fields[j].probability;
	}

	board_prob_init();
	directly(&p, &fields[40]);
	p.probability = 5./6.;
	accomplish_jail(&p);
	for (j = 0; j < 41; j++) 
		dice_neq[j][40] = fields[j].probability;

	for (k = 0; k < 1; k++) {
		for (i = 0; i < 43; i++) {
			out[i] = 0;
			for (j = 0; j < 41; j++) 
				out[i] += probs[j][i]*equi[j];
		}
		for (i = 0; i < 43; i++) {
			equi[i] = out[i];
		}
//		fprintf(stderr, "\r%.9lf", equi[0]);
//		usleep(10000);
	}

	for (i = 0; i < 43; i++) {
		test0[i] = dice_neq[i][0];
		test1[i] = dice_eq[i][0];
		test2[i] = 0;
	}
	test0[40] += test1[40];
	test1[40] = 0;

	for (i = 0; i < 43; i++) {
		for (j = 0; j < 43; j++) {
			test0[i] += dice_neq[i][j]*test1[j];
		}
	}

	for (i = 0; i < 43; i++) {
		for (j = 0; j < 43; j++) {
			test2[i] += dice_eq[i][j]*test1[j];
		}
	}
	test0[40] += test2[40];
	test2[40] = 0;

	for (i = 0; i < 43; i++) {
		//if (fields[i].type != Estate) continue;
		printf("%.9lf %.9lf %.9lf %s\n", test0[i], test1[i], test2[i], fields[i].name);
	}

#if 0
	for (i = 0; i < 43; i++) {
		//if (fields[i].type != Estate) continue;
		printf("%.9lf %s (%s)\n", dice_eqj[i][10], fields[i].name, estates[fields[i].einfo.type]);
	}
#endif

	exit(0);
}


