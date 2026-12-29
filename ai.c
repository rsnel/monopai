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
#include <math.h>
#include "monopai.h"
#include "board.h"
#include "estate.h"
#include "money.h"
#include "turn.h"
#include "game.h"
#include "ai.h"

/* default knobs of the income strategy, found with monopai -t (4 players) */
#define HORIZON 30 /* number of rounds that rent is expected to come in */
#define LEVEL 3 /* number of houses we expect to have on a complete group */
#define RESERVE 0.5 /* number of turns of expected rent to keep in cash */

/* default knobs of the rival strategy. Tuning against itself (monopai -t)
 * finds a horizon of 20, but that is much worse against the others. */
#define RIVAL_HORIZON 35
#define RIVAL_LEVEL 4
#define RIVAL_RESERVE 0 /* times mean + standard deviation of our next turn */
#define RIVAL_POWER 2 /* how much an advantage helps to win */
#define RIVAL_GREED 16 /* our part of the profit in the first offer */
#define RIVAL_DEMAND 2 /* our part of the profit that we insist on */

#define MAX_TRADES 3 /* per turn */
#define SALARIES 2 /* future income that can be used to build */
#define OFFERS 8 /* better offers that rival considers after a refusal */

/* expected rent per turn of one opponent */
static double incomes[28][6];

static int group_sizes[10];

/* the same, but only for the next turn, given the field where he is now, and
 * the expected number of times that he lands there */
static double next_incomes[43][28][6];
static double next_landings[43][28];

void ai_init(visit_t *visits) {
	int i, j, k, no;
	for (i = 0; i < 10; i++) group_sizes[i] = game_group_size(i);
	for (i = 0; i < 28; i++) {
		no = house_prices[estates[i].type]?6:
			game_group_size(estates[i].type);
		for (k = 0; k < no; k++) 
			incomes[i][k] = money_income(&estates[i], visits, k);
	}

	for (j = 0; j < 43; j++) {
		double start[43] = { 0 }, end[43];
		visit_t next[43];
		start[j] = 1;
		turn(start, end, next, 0);
		for (i = 0; i < 43; i++) if (fields[i].einfo) 
			next_landings[j][fields[i].einfo - estates] = 
				next[i].number;
		for (i = 0; i < 28; i++) {
			no = house_prices[estates[i].type]?6:
				group_sizes[estates[i].type];
			for (k = 0; k < no; k++) next_incomes[j][i][k] =
				money_income(&estates[i], next, k);
		}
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
	simple_leave_jail, simple_manage, simple_raise, simple_accept, 0 };

/*
 * income: values everything by the rent that it is expected to bring in
 */

/* what one estate brings in now, per turn of one opponent, table is 
 * incomes or one of next_incomes */
static double income_from(game_t *g, int e, double (*table)[6]) {
	estate_type_t type = estates[e].type;
	int owner = g->deeds[e].owner, no;
	if (owner == BANK || g->deeds[e].mortgaged) return 0;
	no = game_no_owned(g, owner, type);
	if (!house_prices[type]) return table[e][no - 1];
	if (!g->deeds[e].houses && no == group_sizes[type]) 
		return 2*table[e][0];
	return table[e][g->deeds[e].houses];
}

static double income_now(game_t *g, int e) {
	return income_from(g, e, incomes);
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
	size = group_sizes[type];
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

/* cash is enough, if necessary after mortgaging */
static int affordable(game_t *g, int me, int e) {
	int i, cash = g->seats[me].cash;
	/* don't sell things if it is not enough anyway */
	for (i = 0; i < 28; i++) 
		if (g->deeds[i].owner == me && !g->deeds[i].mortgaged &&
				!game_group_houses(g, estates[i].type))
			cash += game_mortgage_value(i);
	return cash >= estates[e].price;
}

static int income_buy(game_t *g, int me, int e) {
	return affordable(g, me, e) && 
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

/* lift mortgages and build, as long as there is enough cash */
static void invest(game_t *g, int me, int reserve) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	int i, k, best, houses;
	double max, tmp;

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

static void income_manage(game_t *g, int me) {
	int k;
	for (k = 0; k < MAX_TRADES && propose(g, me); k++);
	invest(g, me, g->seats[me].strategy->knobs.reserve*
			expected_loss(g, me));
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
	3, { HORIZON, LEVEL, RESERVE, 1 } };

/*
 * rival: like income, but it looks at what a deal does to its chance to win.
 * The strength of a player is his cash plus the value of his estates, and
 * his chance is estimated as strength^power/(sum of all strength^power).
 */

/* A complete group is only dangerous if the owner can afford to build. So 
 * his cash (and half of what he can get by mortgaging other estates) is used
 * to buy houses, on the most expensive groups first, up to knobs->level. */
static double strength(knobs_t *knobs, game_t *g, int player) {
	int i, k, type, no[10] = { 0 }, level;
	double price[10] = { 0 }, rent[10][6] = { { 0 } }, houses[10] = { 0 };
	double cash = g->seats[player].cash, sum = cash;
	double budget = cash + SALARIES*go_salary;
	double rounds = knobs->horizon*(g->no_alive - 1);
	double value, now, next, part, costs;

	for (i = 0; i < 28; i++) {
		if (g->deeds[i].owner != player) continue;
		type = estates[i].type;
		no[type]++;
		price[type] += estates[i].price;
		if (g->deeds[i].mortgaged) 
			price[type] -= game_unmortgage_price(i);
		houses[type] += g->deeds[i].houses;
		for (k = 0; k < 6; k++) rent[type][k] += incomes[i][k];
	}

	for (type = 0; type < 10; type++) 
		if (no[type] && (!house_prices[type] || 
					no[type] < group_sizes[type]))
			budget += price[type]/4;

	for (type = 9; type >= 0; type--) {
		if (!no[type]) continue;
		if (!house_prices[type]) 
			value = rounds*rent[type][no[type] - 1];
		else if (no[type] < group_sizes[type]) 
			value = rounds*rent[type][0];
		else {
			/* average number of houses per street, now and later */
			now = houses[type]/no[type];
			costs = no[type]*house_prices[type];
			next = now + budget/costs;
			if (next > knobs->level) next = knobs->level;
			if (next < now) next = now;
			budget -= (next - now)*costs;
			level = next;
			if (level > 4) level = 4;
			part = next - level;
			value = rounds*((1 - part)*(level?rent[type][level]:
						2*rent[type][0]) + 
					part*rent[type][level + 1]) -
				(next - now)*costs;
			price[type] += now*costs/2;
		}
		sum += value > price[type]?value:price[type];
	}
	return sum > 1?sum:1;
}

static void strengths_init(knobs_t *knobs, game_t *g, double *strengths) {
	int i;
	for (i = 0; i < g->no_players; i++) 
		strengths[i] = g->seats[i].alive?strength(knobs, g, i):0;
}

/* chance of player to win */
static double chance_to_win(knobs_t *knobs, game_t *g, double *strengths, 
		int player) {
	int i;
	double sum = 0;
	for (i = 0; i < g->no_players; i++) 
		if (g->seats[i].alive) 
			sum += pow(strengths[i]/strengths[player], 
					knobs->power);
	return 1/sum;
}

/* what if player gets an estate of the bank for this price? */
static double chance_after_sale(knobs_t *knobs, game_t *g, double *strengths,
		int me, int player, int e, double price) {
	double old = strengths[player], chance;
	int cash = g->seats[player].cash;
	g->deeds[e].owner = player;
	g->seats[player].cash -= price;
	strengths[player] = strength(knobs, g, player);
	chance = chance_to_win(knobs, g, strengths, me);
	g->deeds[e].owner = BANK;
	g->seats[player].cash = cash;
	strengths[player] = old;
	return chance;
}

/* what happens to the chances of both players if they trade? */
static void chances_after_trade(knobs_t *knobs, game_t *g, double *strengths,
		trade_t *t, double *from, double *to) {
	double old_from = strengths[t->from], old_to = strengths[t->to];
	int cash_from = g->seats[t->from].cash, cash_to = g->seats[t->to].cash;

	if (t->give != NOTHING) g->deeds[t->give].owner = t->to;
	if (t->get != NOTHING) g->deeds[t->get].owner = t->from;
	g->seats[t->from].cash -= t->cash;
	g->seats[t->to].cash += t->cash;
	strengths[t->from] = strength(knobs, g, t->from);
	strengths[t->to] = strength(knobs, g, t->to);

	*from = chance_to_win(knobs, g, strengths, t->from);
	*to = chance_to_win(knobs, g, strengths, t->to);

	if (t->give != NOTHING) g->deeds[t->give].owner = t->from;
	if (t->get != NOTHING) g->deeds[t->get].owner = t->to;
	g->seats[t->from].cash = cash_from;
	g->seats[t->to].cash = cash_to;
	strengths[t->from] = old_from;
	strengths[t->to] = old_to;
}

/* maximum price that we want to pay for an estate of the bank: at that price 
 * we don't care whether we get it, or the one who benefits most from it */
static double rival_price(game_t *g, int me, int e) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	int i, other = -1;
	double strengths[MAX_PLAYERS], chance, min = 0;
	double low = 0, high = g->seats[me].cash, price;

	if (high < estates[e].price) high = estates[e].price;
	strengths_init(knobs, g, strengths);
	for (i = 0; i < g->no_players; i++) {
		if (i == me || !g->seats[i].alive) continue;
		chance = chance_after_sale(knobs, g, strengths, me, i, e, 
				estates[e].price);
		if (other != -1 && chance >= min) continue;
		other = i;
		min = chance;
	}

	for (i = 0; i < 14; i++) {
		price = (low + high)/2;
		if (chance_after_sale(knobs, g, strengths, me, me, e, price) >=
				chance_after_sale(knobs, g, strengths, me, 
					other, e, price)) low = price;
		else high = price;
	}
	return low;
}

static int rival_buy(game_t *g, int me, int e) {
	/* rival_price is found by bisection, so almost is good enough */
	return affordable(g, me, e) && 
		rival_price(g, me, e) >= estates[e].price*0.99;
}

static int rival_bid(game_t *g, int me, int e) {
	double price = rival_price(g, me, e);
	return price > g->seats[me].cash?g->seats[me].cash:(int)(price + 0.5);
}

/* 
 * Look for the trade that improves our chance the most, but the chance of
 * the other must improve too. Cash is used to make our relative improvement
 * (its logarithm) greed times that of the other. Bit i of refused is set if player i isn't interested.
 */
static int rival_propose(game_t *g, int me, int *refused) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	int get, give, other, completes, i;
	double strengths[MAX_PLAYERS], chances[MAX_PLAYERS];
	double low, high, x, y, best = 1.001;
	trade_t t, best_t;

	strengths_init(knobs, g, strengths);
	for (i = 0; i < g->no_players; i++) 
		if (g->seats[i].alive)
			chances[i] = chance_to_win(knobs, g, strengths, i);
	t.from = me;
	best_t.to = -1;
	for (get = 0; get < 28; get++) {
		other = g->deeds[get].owner;
		if (other == me || other == BANK) continue;
		if (*refused & (1 << other)) continue;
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
			t.to = other;
			t.get = get;
			t.give = give;

			low = -g->seats[other].cash;
			high = g->seats[me].cash;
			for (i = 0; i < 12; i++) {
				t.cash = (low + high)/2;
				chances_after_trade(knobs, g, strengths, &t, 
						&x, &y);
				x /= chances[me];
				y /= chances[other];
				/* never going to be good for both */
				if (x <= 1 && y <= 1) break;
				if (x > 1 && (y <= 1 || log(x) > 
						knobs->greed*log(y))) 
					low = t.cash;
				else high = t.cash;
			}
			if (x <= best || y <= 1.001) continue;
			best = x;
			best_t = t;
		}
	}
	if (best_t.to == -1) return 0;
	if (game_trade(g, &best_t)) return 1;

	/* offer more, but it must remain good for us */
	high = g->seats[me].cash;
	for (i = 0; i < OFFERS; i++) {
		t = best_t;
		t.cash += (high - best_t.cash)/2;
		if (t.cash == best_t.cash) break;
		chances_after_trade(knobs, g, strengths, &t, &x, &y);
		if (x <= 1.001*chances[me]) {
			high = t.cash;
			continue;
		}
		best_t = t;
		if (game_trade(g, &best_t)) return 1;
	}
	*refused |= 1 << best_t.to;
	return 1;
}

/* mean and standard deviation of the rent that we pay in our next turn, if
 * we start from field from */
static double next_loss(game_t *g, int me, int from, double *deviation) {
	int i;
	double tmp, sum = 0, sum2 = 0;
	for (i = 0; i < 28; i++) {
		if (g->deeds[i].owner == me || next_landings[from][i] == 0)
			continue;
		tmp = income_from(g, i, next_incomes[from]);
		sum += tmp;
		/* number*rent^2 */
		sum2 += tmp*tmp/next_landings[from][i];
	}
	*deviation = sum2 > sum*sum?sqrt(sum2 - sum*sum):0;
	return sum;
}

static int rival_leave_jail(game_t *g, int me) {
	int i;
	double deviation;
	for (i = 0; i < 28; i++) if (g->deeds[i].owner == BANK) return 1;
	/* what is waiting for us directly after jail? */
	return next_loss(g, me, board_resolve_bytype(JustVisiting) - fields,
			&deviation) < (double)go_salary/6.;
}

static void rival_manage(game_t *g, int me) {
	int k, refused = 0;
	double mean, deviation;
	for (k = 0; k < MAX_TRADES + g->no_players && 
			rival_propose(g, me, &refused); k++);
	mean = next_loss(g, me, g->seats[me].location, &deviation);
	invest(g, me, g->seats[me].strategy->knobs.reserve*(mean + deviation));
}

/* it must be good for us, and good enough compared to the other */
static int rival_accept(game_t *g, int me, trade_t *t) {
	knobs_t *knobs = &g->seats[me].strategy->knobs;
	double strengths[MAX_PLAYERS], his, mine;
	strengths_init(knobs, g, strengths);
	chances_after_trade(knobs, g, strengths, t, &his, &mine);
	mine /= chance_to_win(knobs, g, strengths, me);
	his /= chance_to_win(knobs, g, strengths, t->from);
	return mine > 1 && log(mine) >= knobs->demand*log(his);
}

static strategy_t rival = { "rival", rival_buy, rival_bid,
	rival_leave_jail, rival_manage, income_raise, rival_accept,
	6, { RIVAL_HORIZON, RIVAL_LEVEL, RIVAL_RESERVE, RIVAL_POWER, 
		RIVAL_GREED, RIVAL_DEMAND } };

strategy_t *strategies[] = { &simple, &income, &rival, NULL };

strategy_t *ai_variant(strategy_t *base, knobs_t *knobs) {
	char name[80];
	int no;
	strategy_t *s = malloc(sizeof(*s));
	if (!s) FATAL("out of memory\n");
	*s = *base;
	s->knobs = *knobs;
	no = strcspn(base->name, ":");
	if (s->no_knobs == 6) snprintf(name, sizeof(name), 
			"%.*s:%g:%d:%g:%g:%g:%g", no, base->name, knobs->horizon, knobs->level, 
			knobs->reserve, knobs->power, knobs->greed, 
			knobs->demand);
	else snprintf(name, sizeof(name), "%.*s:%g:%d:%g", no, base->name, 
			knobs->horizon, knobs->level, knobs->reserve);
	s->name = strdup(name);
	if (!s->name) FATAL("out of memory\n");
	return s;
}

strategy_t *ai_resolve(char *name) {
	int i, no, length = strcspn(name, ":");
	knobs_t knobs;
	char c;
	for (i = 0; strategies[i]; i++) {
		if (strlen(strategies[i]->name) != length || 
				strncmp(name, strategies[i]->name, length)) 
			continue;
		if (!name[length]) return strategies[i];
		knobs = strategies[i]->knobs;
		no = sscanf(name + length, ":%lf:%d:%lf:%lf:%lf:%lf%c", 
				&knobs.horizon, &knobs.level, &knobs.reserve, 
				&knobs.power, &knobs.greed, &knobs.demand, &c);
		if (!no || no != strategies[i]->no_knobs || 
				!(knobs.horizon >= 0) || 
				!(knobs.reserve >= 0) || !(knobs.power > 0) ||
				!(knobs.greed > 0) || !(knobs.demand >= 0) ||
				knobs.level < 1 || knobs.level > 5)
			FATAL("invalid knobs in %s\n", name);
		return ai_variant(strategies[i], &knobs);
	}
	FATAL("unknown strategy %s\n", name);
}
