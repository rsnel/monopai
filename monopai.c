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
#include "game.h"
#include "ai.h"
#include "tune.h"

int debug = 0, quiet = 0;

char game[80];

double start[43];
double equi[43];
visit_t visits[43];

static void usage(FILE *fp) {
	int i;
	fprintf(fp, "usage: monopai [-1dhpq] [-g GAMES [-a STRATEGIES] [-s SEED]] "
		"[BOARD]\n"
		"       monopai -t [-n PLAYERS] [-g GAMES] [-a START] "
		"[-s SEED] [BOARD]\n\n"
		"BOARD is a file with a board definition (default: original)\n"
		"  -1  only show the first turn, starting from the first field\n"
		"  -p  pay to leave jail immediately, instead of trying to\n"
		"      throw doubles first\n"
		"  -g  play this number of games\n"
		"  -a  strategies of the players, separated by commas\n"
		"      (default: rival,income)\n"
		"      income:HORIZON:LEVEL:RESERVE or\n"
		"      rival:HORIZON:LEVEL:RESERVE:POWER:GREED:DEMAND\n"
		"      sets the knobs\n"
		"  -t  tune the knobs of the strategy after -a (default: rival),\n"
		"      -g is the number of games per match (default: 4000)\n"
		"  -n  number of players for -t (even, default: 4)\n"
		"  -s  seed of the random generator (default: 1)\n"
		"  -d  debug, use it with -g 1 to follow a game\n"
		"  -q  quiet\n"
		"  -h  this help\n\navailable strategies:");
	for (i = 0; strategies[i]; i++) fprintf(fp, " %s", strategies[i]->name);
	fprintf(fp, "\n");
}

static void fields_print(double *end) {
	int i;
	printf("probability to end a turn on a field, and the expected number "
			"of times\nthat it is landed on per turn\n");
	for (i = 0; i < 43; i++) 
		printf("%.9lf %.9lf %s\n", end[i], visits[i].number, 
				fields[i].name);
}

/* the players change seats after each game, so nobody always starts */
static void games_play(int no_games, char *names) {
	strategy_t *players[MAX_PLAYERS], *seats[MAX_PLAYERS];
	int i, k, winner, no = 0, undecided = 0, wins[MAX_PLAYERS] = { 0 };
	double rounds = 0;
	char *name;
	game_t g;

	for (name = strtok(names, ","); name; name = strtok(NULL, ",")) {
		if (no == MAX_PLAYERS) FATAL("too many players\n");
		players[no++] = ai_resolve(name);
	}
	if (no < 2) FATAL("at least two players are needed\n");

	for (k = 0; k < no_games; k++) {
		for (i = 0; i < no; i++) seats[i] = players[(i + k)%no];
		winner = game_play(&g, seats, no, MAX_ROUNDS);
		if (winner == -1) undecided++;
		else {
			wins[(winner + k)%no]++;
			rounds += g.round;
		}
	}

	for (i = 0; i < no; i++) 
		printf("player %d %-26s won %6d (%5.1lf%%)\n", i + 1, 
				players[i]->name, wins[i], 
				100.*wins[i]/no_games);
	printf("undecided after %d rounds            %6d (%5.1lf%%)\n", MAX_ROUNDS,
			undecided, 100.*undecided/no_games);
	if (undecided < no_games) printf("average length %.1lf rounds\n", 
			rounds/(no_games - undecided));
}

int main(int argc, char **argv) {
	FILE *fp;
	char *filename = "original";
	char *names = NULL;
	int c, turns, first = 0, pay = 0;
	int no_games = 0, seed = 1, tuning = 0, no_players = 4;

	while ((c = getopt(argc, argv, "1a:dg:hn:pqs:t")) != -1) {
		switch (c) {
			case '1':
				first = 1;
				break;
			case 'a':
				names = optarg;
				break;
			case 'd':
				debug = 1;
				break;
			case 'g':
				no_games = atoi(optarg);
				if (no_games < 1) 
					FATAL("invalid number of games\n");
				break;
			case 'h':
				usage(stdout);
				exit(0);
			case 'n':
				no_players = atoi(optarg);
				if (no_players < 2 || no_players%2 || 
						no_players > MAX_PLAYERS)
					FATAL("invalid number of players\n");
				break;
			case 'p':
				pay = 1;
				break;
			case 'q':
				quiet = 1;
				break;
			case 's':
				seed = atoi(optarg);
				break;
			case 't':
				tuning = 1;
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

	if (tuning) {
		strategy_t *s = ai_resolve(names?names:"rival");
		if (!s->no_knobs) 
			FATAL("%s can't be tuned\n", s->name);
		ai_init(visits);
		if (!no_games) no_games = 4000;
		if (no_games < 4) FATAL("too few games\n");
		tune(s, no_games/2, no_players, seed);
		exit(0);
	}

	if (no_games) {
		char def[] = "rival,income";
		srandom(seed);
		ai_init(visits);
		games_play(no_games, names?names:def);
		exit(0);
	}

	fields_print(equi);
	printf("\n");
	money_print_estates(visits);
	printf("\n");
	money_print_groups(visits);

	exit(0);
}
