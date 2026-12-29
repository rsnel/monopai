/* game.h - the rules of the game, played with real dice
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
#ifndef INCLUDE_MONOPAI_GAME_H
#define INCLUDE_MONOPAI_GAME_H

#include "cclike.h"

#define MAX_PLAYERS 8
#define MAX_ROUNDS 1000
#define BANK -1
#define NOTHING -1

typedef struct {
	int owner; /* player or BANK */
	int houses; /* 5 is a hotel */
	int mortgaged;
} deed_t;

typedef struct {
	cclike_t *cards;
	int no;
	int order[MAX_CCLIKES];
	int next;
	int holder[MAX_CCLIKES]; /* of a JAILFREE card, or BANK */
} deck_t;

struct strategy_s;

/* parameters of a strategy, see ai.c */
typedef struct {
	double horizon;
	int level;
	double reserve;
	double power;
	double greed;
	double demand;
} knobs_t;

typedef struct {
	struct strategy_s *strategy;
	int alive;
	int cash;
	int location; /* index in fields */
} seat_t;

typedef struct {
	int no_players;
	int no_alive;
	int round;
	int houses, hotels; /* left in the bank */
	seat_t seats[MAX_PLAYERS];
	deed_t deeds[28]; /* same index as estates */
	deck_t chance, cchest;
	long landed[43];
} game_t;

/* from gives an estate and cash to to, and gets another estate,
 * both estates can be NOTHING and cash can be negative */
typedef struct {
	int from, to;
	int give, get;
	int cash;
} trade_t;

/* This is the interface between the game and the 'AI'. The game calls these
 * functions if there is something to decide. They may look at everything in
 * game_t, but they must only change it with the game_* functions below;
 * those check the rules and return 0 if something isn't allowed. */
typedef struct strategy_s {
	char *name;

	/* landed on an estate of the bank, buy it for the normal price? */
	int (*buy)(game_t*, int me, int estate);

	/* maximum bid in an auction, 0 if not interested */
	int (*bid)(game_t*, int me, int estate);

	/* leave jail with a card or by paying, before throwing? */
	int (*leave_jail)(game_t*, int me);

	/* start of turn: build, trade, mortgage, etc. */
	void (*manage)(game_t*, int me);

	/* cash is less than needed, do something about it. The game sells
	 * things itself if this isn't enough */
	void (*raise)(game_t*, int me, int needed);

	/* accept the trade that is proposed by trade->from? */
	int (*accept)(game_t*, int me, trade_t*);

	int no_knobs; /* that are used, in the order of knobs_t */
	knobs_t knobs;
} strategy_t;

/* things that a strategy can do */
int game_build(game_t*, int me, int estate);

int game_sell_house(game_t*, int me, int estate);

int game_mortgage(game_t*, int me, int estate);

int game_unmortgage(game_t*, int me, int estate);

int game_trade(game_t*, trade_t*);

/* things that a strategy may want to know */
int game_no_owned(game_t*, int player, estate_type_t);

int game_group_size(estate_type_t);

int game_group_houses(game_t*, estate_type_t);

int game_jail_cards(game_t*, int player);

int game_mortgage_value(int estate);

int game_unmortgage_price(int estate);

/* cash, estates (half the price if mortgaged) and buildings */
int game_worth(game_t*, int player);

/* the richest player, or -1 if there is more than one */
int game_richest(game_t*);

/* returns the number of the winner, or -1 after max_rounds */
int game_play(game_t*, strategy_t **strategies, int no_players, 
		int max_rounds);

#endif /* INCLUDE_MONOPAI_GAME_H */
