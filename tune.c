/* tune.c - let strategies play each other to improve them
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
#include <math.h>
#include "monopai.h"
#include "game.h"
#include "ai.h"
#include "tune.h"

/* A challenger must win by this number of standard deviations. We try a lot
 * of them, so with 2 there would be a lucky one too often. */
#define SIGNIFICANT 3.

/* The richest player wins after this number of rounds. If those games would
 * be undecided, then never trading looks like a good idea, because nobody 
 * loses. It also saves a lot of time. */
#define TUNE_ROUNDS 200

static double horizons[] = { 5, 7, 10, 15, 20, 30, 40, 60, 80, 120, 160, 240 };
static double levels[] = { 1, 2, 3, 4, 5 };
static double reserves[] = { 0, 0.5, 1, 2, 3, 5, 7, 10, 15, 20, 30 };
static double powers[] = { 0.5, 1, 1.5, 2, 3, 4, 6, 8 };

#define LENGTH(a) ((int)(sizeof(a)/sizeof(*(a))))

static double greeds[] = { 1, 2, 4, 8, 16, 32, 64 };
static double demands[] = { 0, 0.5, 1, 2, 3, 4, 6, 8 };

static struct {
	char *name;
	double *values;
	int no;
} grid[6] = {
	{ "horizon", horizons, LENGTH(horizons) },
	{ "level", levels, LENGTH(levels) },
	{ "reserve", reserves, LENGTH(reserves) },
	{ "power", powers, LENGTH(powers) },
	{ "greed", greeds, LENGTH(greeds) },
	{ "demand", demands, LENGTH(demands) }
};

static double knob_get(knobs_t *k, int i) {
	switch (i) {
		case 0: return k->horizon;
		case 1: return k->level;
		case 2: return k->reserve;
		case 3: return k->power;
		case 4: return k->greed;
		default: return k->demand;
	}
}

static void knob_set(knobs_t *k, int i, double value) {
	switch (i) {
		case 0: k->horizon = value; break;
		case 1: k->level = value; break;
		case 2: k->reserve = value; break;
		case 3: k->power = value; break;
		case 4: k->greed = value; break;
		default: k->demand = value; break;
	}
}

/* every match gets new dice */
static unsigned int next_seed;

/* The strategies a and b alternate at the table. Every game is played again
 * with the same dice, but with a and b exchanged. Returns the score of a
 * (win = 1, equally rich = 1/2), and the standard deviation of that score. */
static double match(strategy_t *a, strategy_t *b, int no_pairs, 
		int no_players, double *deviation) {
	int i, j, k, winner;
	double score, sum = 0, sum2 = 0, mean;
	strategy_t *seats[MAX_PLAYERS];
	game_t g;
	for (k = 0; k < no_pairs; k++) {
		score = 0;
		for (j = 0; j < 2; j++) {
			for (i = 0; i < no_players; i++) 
				seats[i] = (i + j)%2?b:a;
			srandom(next_seed);
			winner = game_play(&g, seats, no_players,
					TUNE_ROUNDS);
			if (winner == -1) winner = game_richest(&g);
			if (winner == -1) score += 0.25;
			else if ((winner + j)%2 == 0) score += 0.5;
		}
		next_seed++;
		sum += score;
		sum2 += score*score;
	}
	mean = sum/no_pairs;
	*deviation = sqrt((sum2/no_pairs - mean*mean)/(no_pairs - 1));
	return mean;
}

static void match_print(strategy_t *a, strategy_t *b, int no_pairs, 
		int no_players) {
	double deviation, score = match(a, b, no_pairs, no_players, 
			&deviation);
	printf("%s against %s: %.1lf%% +- %.1lf%%\n", a->name, b->name, 
			100*score, 100*deviation);
	fflush(stdout);
}

/* find the value on the grid that is d steps away, returns 0 if there
 * is none */
static int neighbour(knobs_t *k, int i, int d) {
	int j;
	double now = knob_get(k, i);
	for (j = 0; j < grid[i].no && grid[i].values[j] < now; j++);
	/* not on the grid itself: j is already one step up */
	if (d > 0 && (j == grid[i].no || grid[i].values[j] != now)) d--;
	j += d;
	if (j < 0 || j >= grid[i].no) return 0;
	knob_set(k, i, grid[i].values[j]);
	return 1;
}

void tune(strategy_t *start, int no_pairs, int no_players, int seed) {
	/* also try two steps, one step may be too small to notice */
	static int steps[4] = { 1, -1, 2, -2 };
	int i, j, unchanged = 0;
	strategy_t *best = start, *s;
	knobs_t knobs;
	double score, deviation;
	next_seed = seed;

	printf("start with %s, %d players, %d games per match\n", 
			best->name, no_players, 2*no_pairs);

	/* stop if none of the knobs can be improved */
	for (i = 0; unchanged < start->no_knobs; 
			i = (i + 1)%start->no_knobs) {
		unchanged++;
		for (j = 0; j < 4; j++) {
			knobs = best->knobs;
			if (!neighbour(&knobs, i, steps[j])) continue;
			s = ai_variant(best, &knobs);
			score = match(s, best, no_pairs, no_players, 
					&deviation);
			VERBOSE("%-8s %-26s %5.1lf%% +- %.1lf%%\n",
					grid[i].name, s->name, 100*score, 
					100*deviation);
			if (score - 0.5 <= SIGNIFICANT*deviation) continue;
			best = s;
			unchanged = 0;
			printf("better: %s\n", best->name);
			fflush(stdout);
			j = -1; /* continue from here */
		}
	}

	/* the scores above are flattered, because we selected them */
	printf("\nbest: %s, check with new dice:\n", best->name);
	if (best != start) match_print(best, start, 2*no_pairs, no_players);
	for (i = 0; strategies[i]; i++) {
		/* not against its own kind */
		if (strategies[i]->accept == best->accept) continue;
		match_print(best, strategies[i], no_pairs, no_players);
		if (best != start) match_print(start, strategies[i], no_pairs,
				no_players);
	}
}
