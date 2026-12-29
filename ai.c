/* ai.c - the players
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
#include "monopai.h"
#include "estate.h"
#include "money.h"
#include "turn.h"
#include "game.h"
#include "ai.h"

/* default knobs of the income strategy, found with monopai -t (4 players) */
#define HORIZON 30 /* number of rounds that rent is expected to come in */
#define LEVEL 3 /* number of houses we expect to have on a complete group */
#define RESERVE 0.5 /* number of turns of expected rent to keep in cash */

#define MAX_TRADES 3 /* per turn */

/* expected rent per turn of one opponent */
static double incomes[28][6];

void ai_init(visit_t *visits) {
	int i, k, no;
	for (i = 0; i < 28; i++) {
		no = house_prices[estates[i].type]?6:
			game_group_size(estates[i].type);
		for (k = 0; k < no; k++) 
			incomes[i][k] = money_income(&estates[i], visits, k);
	}
}

/* 
 * simple: buys everything, builds if possible, never trades
 */

static int simple_buy(game_t *g, int me, int e) {
	return g->seats[me].cash >= estates[e].price;
}

static int simple_bid(game_t *g, int me, int e) {
	return estates[e].price;
}

static int simple_leave_jail(game_t *g, int me) {
	return 1;
}

static void simple_manage(game_t *g, int me) {
	int i, again;
	for (i = 0; i < 28; i++) game_unmortgage(g, me, i);
	do {
		again = 0;
		for (i = 0; i < 28; i++) again |= game_build(g, me, i);
	} while (again);
}

static void simple_raise(game_t *g, int me, int needed) {
	/* leave it to the game */
}

static int simple_accept(game_t *g, int me, trade_t *t) {
	return 0;
}

static strategy_t simple = { "simple", simple_buy, simple_bid,
	simple_leave_jail, simple_manage, simple_raise, simple_accept };

/*
 * income: values everything by the rent that it is expected to bring in
 */

/* what one estate brings in now, per turn of one opponent */
static double income_now(game_t *g, int e) {
	estate_type_t type = estates[e].type;
	int owner = g->deeds[e].owner, no;
	if (owner == BANK || g->deeds[e].mortgaged) return 0;
	no = game_no_owned(g, owner, type);
	if (!house_prices[type]) return incomes[e][no - 1];
	if (!g->deeds[e].houses && no == game_group_size(type)) 
		return 2*incomes[e][0];
	return incomes[e][g->deeds[e].houses];
}

/* expected rent that we have to pay in one turn */
static double expected_loss(game_t *g, int me) {
	int i;
	double sum = 0;
	for (i = 0; i < 28; i++) 
		if (g->deeds[i].owner != me) sum += income_now(g, i);
	return sum;
}

/* value of all estates of one type to a player */
static double group_value(knobs_t *knobs, game_t *g, int player, estate_type_t type) {
	int i, no = game_no_owned(g, player, type), size;
	double price = 0, rent = 0, value, rounds;
	if (!no) return 0;
	size = game_group_size(type);
	rounds = knobs->horizon*(g->no_alive - 1);

	for (i = 0; i < 28; i++) {
		if (estates[i].type != type) continue;
		if (g->deeds[i].owner != player) continue;
		price += estates[i].price;
		if (g->deeds[i].mortgaged) price -= game_unmortgage_price(i);
		if (!house_prices[type]) rent += incomes[i][no - 1];
		else if (no == size) rent += incomes[i][knobs->level];
		else rent += incomes[i][0];
	}
	value = rounds*rent;
	if (house_prices[type] && no == size) 
		value -= knobs->level*size*house_prices[type];
	return value > price?value:price;
}

/* how much does the value of the possessions of player change
 * if he gets the estates get and loses give */
static double gain(knobs_t *knobs, game_t *g, int player, int get, 
		int give) {
	int old_get = 0, old_give = 0;
	double before = 0, after = 0;
	int same = get != NOTHING && give != NOTHING && 
		estates[get].type == estates[give].type;

	if (get != NOTHING) 
		before += group_value(knobs, g, player, estates[get].type);
	if (give != NOTHING && !same) 
		before += group_value(knobs, g, player, estates[give].type);

	if (get != NOTHING) {
		old_get = g->deeds[get].owner;
		g->deeds[get].owner = player;
	}
	if (give != NOTHING) {
		old_give = g->deeds[give].owner;
		g->deeds[give].owner = BANK;
	}

	if (get != NOTHING) 
		after += group_value(knobs, g, player, estates[get].type);
	if (give != NOTHING && !same) 
		after += group_value(knobs, g, player, estates[give].type);

	if (get != NOTHING) g->deeds[get].owner = old_get;
	if (give != NOTHING) g->deeds[give].owner = old_give;
	return after - before;
}

/* it is also worth something to prevent that somebody else gets it */
static double value_to_me(game_t *g, int me, int e) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	int i;
	double tmp, max = 0;
	for (i = 0; i < g->no_players; i++) {
		if (i == me || !g->seats[i].alive) continue;
		tmp = gain(knobs, g, i, e, NOTHING) - estates[e].price;
		if (tmp > max) max = tmp;
	}
	return gain(knobs, g, me, e, NOTHING) + max/(g->no_alive - 1);
}

static int income_buy(game_t *g, int me, int e) {
	int i, cash = g->seats[me].cash;
	/* don't sell things if it is not enough anyway */
	for (i = 0; i < 28; i++) 
		if (g->deeds[i].owner == me && !g->deeds[i].mortgaged &&
				!game_group_houses(g, estates[i].type))
			cash += game_mortgage_value(i);
	return cash >= estates[e].price && 
		value_to_me(g, me, e) >= estates[e].price;
}

static int income_bid(game_t *g, int me, int e) {
	double value = value_to_me(g, me, e);
	return value > g->seats[me].cash?g->seats[me].cash:(int)value;
}

static int income_leave_jail(game_t *g, int me) {
	int i;
	/* there are still things to buy */
	for (i = 0; i < 28; i++) if (g->deeds[i].owner == BANK) return 1;
	/* jail is a nice place if walking around is expensive */
	return expected_loss(g, me) < (double)go_salary/6.;
}

/* sell what costs the least income per unit of cash */
static void income_raise(game_t *g, int me, int needed) {
	int i, best, sell, houses;
	double cost, min, value;
	while (g->seats[me].cash < needed) {
		best = -1;
		min = 0;
		sell = 0;
		for (i = 0; i < 28; i++) {
			if (g->deeds[i].owner != me) continue;
			houses = g->deeds[i].houses;
			if (houses) {
				value = house_prices[estates[i].type]/2;
				cost = incomes[i][houses] - 
					incomes[i][houses - 1];
			} else {
				if (g->deeds[i].mortgaged) continue;
				if (game_group_houses(g, estates[i].type))
					continue;
				value = game_mortgage_value(i);
				cost = income_now(g, i);
			}
			if (best != -1 && cost/value >= min) continue;
			/* houses must be sold evenly */
			if (houses) {
				int j;
				for (j = 0; j < 28; j++) 
					if (estates[j].type == estates[i].type
							&& g->deeds[j].houses
							> houses) break;
				if (j < 28) continue;
			}
			best = i;
			min = cost/value;
			sell = houses;
		}
		if (best == -1) return;
		if (sell) game_sell_house(g, me, best);
		else game_mortgage(g, me, best);
	}
}

/* 
 * Look for a trade that completes a group for one of the two players. Cash
 * is used to divide the profit equally, so the other should agree if he
 * thinks like us.
 */
static int propose(game_t *g, int me) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	int get, give, other, completes;
	double mine, his, best = 0, cash;
	trade_t t, best_t;
	t.from = me;
	for (get = 0; get < 28; get++) {
		other = g->deeds[get].owner;
		if (other == me || other == BANK) continue;
		if (game_group_houses(g, estates[get].type)) continue;
		completes = game_no_owned(g, me, estates[get].type) + 1 ==
			game_group_size(estates[get].type);
		for (give = NOTHING; give < 28; give++) {
			if (give != NOTHING) {
				if (g->deeds[give].owner != me) continue;
				if (estates[give].type == estates[get].type)
					continue;
				if (game_group_houses(g, estates[give].type))
					continue;
			}
			if (!completes && (give == NOTHING || 
					game_no_owned(g, other, 
						estates[give].type) + 1 !=
					game_group_size(estates[give].type)))
				continue;
			mine = gain(knobs, g, me, get, give);
			his = gain(knobs, g, other, give, get);
			if (mine + his <= best) continue;
			cash = (mine - his)/2;
			/* use what is available if somebody is short */
			if (cash > g->seats[me].cash) 
				cash = g->seats[me].cash;
			if (-cash > g->seats[other].cash) 
				cash = -g->seats[other].cash;
			t.to = other;
			t.get = get;
			t.give = give;
			t.cash = cash;
			if (mine - t.cash <= 0 || his + t.cash <= 0) continue;
			best = mine + his;
			best_t = t;
		}
	}
	if (best <= 0) return 0;
	return game_trade(g, &best_t);
}

static void income_manage(game_t *g, int me) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	int i, k, best, houses;
	double max, tmp;
	int reserve;

	for (k = 0; k < MAX_TRADES && propose(g, me); k++);

	reserve = knobs->reserve*expected_loss(g, me);

	/* complete groups first, because they can be built on */
	for (k = 1; k >= 0; k--) for (i = 0; i < 28; i++) {
		if (g->deeds[i].owner != me || !g->deeds[i].mortgaged) continue;
		if (k && (!house_prices[estates[i].type] || 
				game_no_owned(g, me, estates[i].type) !=
				game_group_size(estates[i].type))) continue;
		if (g->seats[me].cash - game_unmortgage_price(i) >= reserve)
			game_unmortgage(g, me, i);
	}

	/* look ahead to level, because the first house is never attractive */
	for (;;) {
		best = -1;
		max = 0;
		for (i = 0; i < 28; i++) {
			int j, price = house_prices[estates[i].type];
			if (g->deeds[i].owner != me || !price) continue;
			if (g->seats[me].cash - price < reserve) continue;
			houses = g->deeds[i].houses;
			if (houses == 5) continue;
			for (j = 0; j < 28; j++) {
				if (estates[j].type != estates[i].type) 
					continue;
				if (g->deeds[j].owner != me || 
						g->deeds[j].mortgaged ||
						g->deeds[j].houses < houses)
					break;
			}
			if (j < 28) continue;
			if (houses < knobs->level) 
				tmp = (incomes[i][knobs->level] - incomes[i][houses])/
					(knobs->level - houses);
			else tmp = incomes[i][houses + 1] - incomes[i][houses];
			if (tmp/price > max) {
				max = tmp/price;
				best = i;
			}
		}
		if (best == -1 || !game_build(g, me, best)) break;
	}
}

static int income_accept(game_t *g, int me, trade_t *t) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	double mine = gain(knobs, g, me, t->give, t->get) + t->cash;
	double his = gain(knobs, g, t->from, t->get, t->give) - t->cash;
	/* don't make somebody else much richer than ourselves */
	return mine > 0 && 2*mine >= his;
}

static strategy_t income = { "income", income_buy, income_bid,
	income_leave_jail, income_manage, income_raise, income_accept,
	{ HORIZON, LEVEL, RESERVE } };

strategy_t *strategies[] = { &simple, &income, NULL };

strategy_t *ai_income(knobs_t *knobs) {
	char name[80];
	strategy_t *s = malloc(sizeof(*s));
	if (!s) FATAL("out of memory\n");
	*s = income;
	s->knobs = *knobs;
	snprintf(name, sizeof(name), "income:%g:%d:%g", knobs->horizon,
			knobs->level, knobs->reserve);
	s->name = strdup(name);
	if (!s->name) FATAL("out of memory\n");
	return s;
}

strategy_t *ai_resolve(char *name) {
	int i;
	knobs_t knobs;
	char c;
	for (i = 0; strategies[i]; i++) 
		if (!strcmp(name, strategies[i]->name)) return strategies[i];
	if (sscanf(name, "income:%lf:%d:%lf%c", &knobs.horizon, &knobs.level,
				&knobs.reserve, &c) == 3) {
		if (!(knobs.horizon >= 0) || !(knobs.reserve >= 0) || 
				knobs.level < 1 || knobs.level > 5)
			FATAL("invalid knobs in %s\n", name);
		return ai_income(&knobs);
	}
	FATAL("unknown strategy %s\n", name);
}
