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
#include "cclike.h"
#include "line_in.h"
#include "turn.h"
#include "money.h"

int debug = 0, quiet = 0;

char game[80];

double start[43];
double equi[43];
visit_t visits[43];

static void usage(FILE *fp) {
	fprintf(fp, "usage: monopai [-1dhpq] [BOARD]\n\n"
		"BOARD is a file with a board definition (default: original)\n"
		"  -1  only show the first turn, starting from the first field\n"
		"  -p  pay to leave jail immediately, instead of trying to\n"
		"      throw doubles first\n"
		"  -d  debug\n"
		"  -q  quiet\n"
		"  -h  this help\n");
}

static void fields_print(double *end) {
	int i;
	printf("probability to end a turn on a field, and the expected number "
			"of times\nthat it is landed on per turn\n");
	for (i = 0; i < 43; i++) 
		printf("%.9lf %.9lf %s\n", end[i], visits[i].number, 
				fields[i].name);
}

int main(int argc, char **argv) {
	FILE *fp;
	char *filename = "original";
	int c, turns, first = 0, pay = 0;

	while ((c = getopt(argc, argv, "1dhpq")) != -1) {
		switch (c) {
			case '1':
				first = 1;
				break;
			case 'd':
				debug = 1;
				break;
			case 'h':
				usage(stdout);
				exit(0);
			case 'p':
				pay = 1;
				break;
			case 'q':
				quiet = 1;
				break;
			default:
				usage(stderr);
				exit(1);
		}
	}
	if (argc - optind > 1) {
		usage(stderr);
		exit(1);
	}
	if (optind < argc) filename = argv[optind];

	fp = fopen(filename, "r");
	if (!fp) FATAL("unable to open %s: %s\n", filename, strerror(errno));
	line_in(game, fp);
	VERBOSE("reading definitions for '%s'\n", game);
	estate_init(fp);
	board_init(fp);
	chance_init(fp);
	cchest_init(fp);
	fclose(fp);

	if (first) {
		start[0] = 1;
		turn(start, equi, visits, pay);
		fields_print(equi);
		exit(0);
	}

	turns = turn_equilibrium(equi, visits, pay);
	VERBOSE("equilibrium reached after %d turns\n", turns);
	fields_print(equi);
	printf("\n");
	money_print_estates(visits);
	printf("\n");
	money_print_groups(visits);

	exit(0);
}
