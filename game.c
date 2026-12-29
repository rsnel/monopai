/* game.c - the rules of the game, played with real dice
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
#include <assert.h>
#include "monopai.h"
#include "board.h"
#include "estate.h"
#include "cclike.h"
#include "game.h"

#define NO_HOUSES 32
#define NO_HOTELS 12

static int field_no(field_type_t type) {
	return board_resolve_bytype(type) - fields;
}

static int in_jail(int location) {
	return fields[location].type == Jail1 || 
		fields[location].type == Jail2 ||
		fields[location].type == Jail3;
}

static int estate_no(int location) {
	return fields[location].einfo - estates;
}

static char *estate_name(int e) {
	int i;
	for (i = 0; i < 43; i++) 
		if (fields[i].einfo == &estates[e]) return fields[i].name;
	return "nothing";
}

static int random_int(int n) {
	long r, max = RAND_MAX - RAND_MAX%n;
	do r = random(); while (r >= max);
	return r%n;
}

int game_no_owned(game_t *g, int player, estate_type_t type) {
	int i, no = 0;
	for (i = 0; i < 28; i++) 
		if (estates[i].type == type && g->deeds[i].owner == player)
			no++;
	return no;
}

int game_group_size(estate_type_t type) {
	int i, no = 0;
	for (i = 0; i < 28; i++) if (estates[i].type == type) no++;
	return no;
}

int game_group_houses(game_t *g, estate_type_t type) {
	int i, no = 0;
	for (i = 0; i < 28; i++) 
		if (estates[i].type == type) no += g->deeds[i].houses;
	return no;
}

static int deck_jail_cards(deck_t *d, int player) {
	int i, no = 0;
	for (i = 0; i < d->no; i++) 
		if (d->cards[i].money == JailFree && d->holder[i] == player)
			no++;
	return no;
}

int game_jail_cards(game_t *g, int player) {
	return deck_jail_cards(&g->chance, player) + 
		deck_jail_cards(&g->cchest, player);
}

int game_mortgage_value(int e) {
	return estates[e].price/2;
}

static int interest(int e) {
	return (game_mortgage_value(e) + 9)/10;
}

int game_unmortgage_price(int e) {
	return game_mortgage_value(e) + interest(e);
}

static int valid(game_t *g, int me, int e) {
	return e >= 0 && e < 28 && g->deeds[e].owner == me;
}

int game_build(game_t *g, int me, int e) {
	int i;
	estate_type_t type;
	if (!valid(g, me, e)) return 0;
	type = estates[e].type;
	if (!house_prices[type]) return 0;
	if (g->seats[me].cash < house_prices[type]) return 0;
	if (g->deeds[e].houses == 5) return 0;
	for (i = 0; i < 28; i++) {
		if (estates[i].type != type) continue;
		if (g->deeds[i].owner != me || g->deeds[i].mortgaged) return 0;
		if (g->deeds[i].houses < g->deeds[e].houses) return 0;
	}
	if (g->deeds[e].houses == 4) {
		if (!g->hotels) return 0;
		g->hotels--;
		g->houses += 4;
	} else {
		if (!g->houses) return 0;
		g->houses--;
	}
	g->deeds[e].houses++;
	g->seats[me].cash -= house_prices[type];
	DEBUG("%d builds number %d on %s\n", me, g->deeds[e].houses, 
			estate_name(e));
	return 1;
}

int game_sell_house(game_t *g, int me, int e) {
	int i;
	estate_type_t type;
	if (!valid(g, me, e) || !g->deeds[e].houses) return 0;
	type = estates[e].type;
	for (i = 0; i < 28; i++) 
		if (estates[i].type == type && 
				g->deeds[i].houses > g->deeds[e].houses)
			return 0;

	if (g->deeds[e].houses == 5 && g->houses < 4) {
		/* the bank can't replace the hotel, sell the whole group */
		for (i = 0; i < 28; i++) {
			if (estates[i].type != type) continue;
			g->seats[me].cash += 
				g->deeds[i].houses*house_prices[type]/2;
			if (g->deeds[i].houses == 5) g->hotels++;
			else g->houses += g->deeds[i].houses;
			g->deeds[i].houses = 0;
		}
		DEBUG("%d sells everything on %s\n", me, 
				estate_type_names[type]);
		return 1;
	}

	if (g->deeds[e].houses == 5) {
		g->hotels++;
		g->houses -= 4;
	} else g->houses++;
	g->deeds[e].houses--;
	g->seats[me].cash += house_prices[type]/2;
	DEBUG("%d sells a building on %s\n", me, estate_name(e));
	return 1;
}

int game_mortgage(game_t *g, int me, int e) {
	if (!valid(g, me, e) || g->deeds[e].mortgaged) return 0;
	if (game_group_houses(g, estates[e].type)) return 0;
	g->deeds[e].mortgaged = 1;
	g->seats[me].cash += game_mortgage_value(e);
	DEBUG("%d mortgages %s\n", me, estate_name(e));
	return 1;
}

int game_unmortgage(game_t *g, int me, int e) {
	if (!valid(g, me, e) || !g->deeds[e].mortgaged) return 0;
	if (g->seats[me].cash < game_unmortgage_price(e)) return 0;
	g->deeds[e].mortgaged = 0;
	g->seats[me].cash -= game_unmortgage_price(e);
	DEBUG("%d lifts the mortgage of %s\n", me, estate_name(e));
	return 1;
}

/* interest on a mortgage must be paid when it changes hands */
static int trade_interest(game_t *g, int e) {
	return (e != NOTHING && g->deeds[e].mortgaged)?interest(e):0;
}

int game_trade(game_t *g, trade_t *t) {
	int cash_from, cash_to;
	if (t->from == t->to || t->to < 0 || t->to >= g->no_players) return 0;
	if (!g->seats[t->from].alive || !g->seats[t->to].alive) return 0;
	if (t->give == NOTHING && t->get == NOTHING) return 0;
	if (t->give != NOTHING && (!valid(g, t->from, t->give) ||
				game_group_houses(g, estates[t->give].type)))
		return 0;
	if (t->get != NOTHING && (!valid(g, t->to, t->get) ||
				game_group_houses(g, estates[t->get].type)))
		return 0;
	if (t->cash > g->seats[t->from].cash || 
			-t->cash > g->seats[t->to].cash) return 0;
	cash_from = g->seats[t->from].cash - t->cash - 
		trade_interest(g, t->get);
	cash_to = g->seats[t->to].cash + t->cash - 
		trade_interest(g, t->give);
	if (cash_from < 0 || cash_to < 0) return 0;

	if (!(*g->seats[t->to].strategy->accept)(g, t->to, t)) return 0;

	g->seats[t->from].cash = cash_from;
	g->seats[t->to].cash = cash_to;
	if (t->give != NOTHING) g->deeds[t->give].owner = t->to;
	if (t->get != NOTHING) g->deeds[t->get].owner = t->from;
	DEBUG("%d trades %s and %d for %s of %d\n", t->from, 
			estate_name(t->give), t->cash, estate_name(t->get), 
			t->to);
	return 1;
}

/* everybody writes down his maximum, the highest bidder pays just
 * a little bit more than the second */
static void auction(game_t *g, int e) {
	int i, bid, best = 0, second = 0, winner = -1;
	int first = random_int(g->no_players); /* in case of a draw */
	for (i = 0; i < g->no_players; i++) {
		int p = (first + i)%g->no_players;
		if (!g->seats[p].alive) continue;
		bid = (*g->seats[p].strategy->bid)(g, p, e);
		if (bid > g->seats[p].cash) bid = g->seats[p].cash;
		if (bid > best) {
			second = best;
			best = bid;
			winner = p;
		} else if (bid > second) second = bid;
	}
	if (winner == -1) return;
	if (second < best) second++;
	g->seats[winner].cash -= second;
	g->deeds[e].owner = winner;
	DEBUG("%d gets %s for %d in an auction\n", winner, estate_name(e), 
			second);
}

static void jail_cards_move(deck_t *d, int from, int to) {
	int i;
	for (i = 0; i < d->no; i++) 
		if (d->holder[i] == from) d->holder[i] = to;
}

static void bankrupt(game_t *g, int me, int creditor) {
	int i, tmp, mine[28];
	seat_t *s = &g->seats[me];
	DEBUG("%d is bankrupt, creditor %d\n", me, creditor);

	for (i = 0; i < 28; i++) {
		if (g->deeds[i].owner != me) continue;
		s->cash += g->deeds[i].houses*house_prices[estates[i].type]/2;
		if (g->deeds[i].houses == 5) g->hotels++;
		else g->houses += g->deeds[i].houses;
		g->deeds[i].houses = 0;
	}
	s->alive = 0;
	g->no_alive--;
	if (creditor != BANK) g->seats[creditor].cash += s->cash;
	s->cash = 0;
	jail_cards_move(&g->chance, me, creditor);
	jail_cards_move(&g->cchest, me, creditor);

	for (i = 0; i < 28; i++) {
		mine[i] = g->deeds[i].owner == me;
		if (!mine[i]) continue;
		g->deeds[i].owner = creditor;
		if (creditor == BANK) g->deeds[i].mortgaged = 0;
		else {
			tmp = trade_interest(g, i);
			if (tmp > g->seats[creditor].cash) 
				tmp = g->seats[creditor].cash;
			g->seats[creditor].cash -= tmp;
		}
	}
	if (creditor != BANK || g->no_alive < 2) return;
	for (i = 0; i < 28; i++) if (mine[i]) auction(g, i);
}

/* sell something, no matter what, returns 0 if there is nothing left */
static int sell_something(game_t *g, int me) {
	int i;
	for (i = 0; i < 28; i++) if (game_mortgage(g, me, i)) return 1;
	for (i = 0; i < 28; i++) if (game_sell_house(g, me, i)) return 1;
	return 0;
}

/* returns 0 if the payment caused bankruptcy */
static int pay(game_t *g, int me, int to, int amount) {
	seat_t *s = &g->seats[me];
	if (s->cash < amount) (*s->strategy->raise)(g, me, amount);
	while (s->cash < amount && sell_something(g, me));
	if (s->cash < amount) {
		bankrupt(g, me, to);
		return 0;
	}
	s->cash -= amount;
	if (to != BANK) g->seats[to].cash += amount;
	return 1;
}

static void deck_init(deck_t *d, cclike_t *cards, int no) {
	int i, j, tmp;
	d->cards = cards;
	d->no = no;
	d->next = 0;
	for (i = 0; i < no; i++) {
		d->order[i] = i;
		d->holder[i] = BANK;
	}
	for (i = no - 1; i > 0; i--) {
		j = random_int(i + 1);
		tmp = d->order[i];
		d->order[i] = d->order[j];
		d->order[j] = tmp;
	}
}

/* used cards go to the bottom, so the order never changes */
static int deck_draw(deck_t *d) {
	int c;
	do {
		c = d->order[d->next];
		d->next = (d->next + 1)%d->no;
	} while (d->holder[c] != BANK);
	return c;
}

static int use_jail_card(deck_t *d, int me) {
	int i;
	for (i = 0; i < d->no; i++) {
		if (d->holder[i] != me) continue;
		d->holder[i] = BANK;
		return 1;
	}
	return 0;
}

static void land(game_t*, int, int, int);

/* move forward to field number to, and get salary if appropriate */
static void forward(game_t *g, int me, int to) {
	int from = g->seats[me].location;
	if (in_jail(from)) from = field_no(JustVisiting);
	if (to <= from) g->seats[me].cash += go_salary;
	g->seats[me].location = to;
}

static void card(game_t *g, int me, deck_t *d, int thrown) {
	int i, no = deck_draw(d), amount = 0;
	int location = g->seats[me].location;
	cclike_t *c = &d->cards[no];

	switch (c->money) {
		case NoMoney:
			break;
		case Receive:
			g->seats[me].cash += c->amount;
			break;
		case Pay:
			pay(g, me, BANK, c->amount);
			break;
		case ReceiveEach:
			for (i = 0; i < g->no_players; i++) 
				if (i != me && g->seats[i].alive) 
					pay(g, i, me, c->amount);
			break;
		case PayEach:
			for (i = 0; i < g->no_players; i++) {
				if (i == me || !g->seats[i].alive) continue;
				if (!pay(g, me, i, c->amount)) break;
			}
			break;
		case Repairs:
			for (i = 0; i < 28; i++) {
				if (g->deeds[i].owner != me) continue;
				if (g->deeds[i].houses == 5) 
					amount += c->hotel;
				else amount += g->deeds[i].houses*c->amount;
			}
			pay(g, me, BANK, amount);
			break;
		case JailFree:
			d->holder[no] = me;
			break;
	}

	switch (c->mission.type) {
		case None:
			return;
		case ProceedBy:
			location += c->mission.spec.by;
			if (location < 0) location += 40;
			if (c->mission.spec.by > 0) 
				forward(g, me, location%40);
			else g->seats[me].location = location;
			break;
		case ProceedTo:
			forward(g, me, c->mission.spec.to - fields);
			break;
		case ProceedToType:
			do location = (location + 1)%40;
			while (fields[location].type != Estate ||
					fields[location].einfo->type != 
					c->mission.spec.totype);
			forward(g, me, location);
			break;
		case RecedeTo:
		case DirectTo:
			g->seats[me].location = c->mission.spec.to - fields;
			break;
	}
	land(g, me, thrown, c->mission.type == ProceedToType);
}

static int rent(game_t *g, int e, int thrown, int special) {
	estate_info_t *info = &estates[e];
	int no = game_no_owned(g, g->deeds[e].owner, info->type);
	int street[6] = {
		info->rent.street.no_buildings, info->rent.street.one_house,
		info->rent.street.two_houses, info->rent.street.three_houses,
		info->rent.street.four_houses, info->rent.street.hotel };
	int station[4] = {
		info->rent.station.one, info->rent.station.two,
		info->rent.station.three, info->rent.station.four };

	switch (info->type) {
		case Station:
			return station[no - 1]*(special?2:1);
		case Utility:
			if (special) return info->rent.utility.two_factor*
				(random_int(6) + random_int(6) + 2);
			return thrown*(no == 2?info->rent.utility.two_factor:
					info->rent.utility.one_factor);
		default:
			if (!g->deeds[e].houses && 
					no == game_group_size(info->type))
				return 2*street[0];
			return street[g->deeds[e].houses];
	}
}

static void land_estate(game_t *g, int me, int thrown, int special) {
	int e = estate_no(g->seats[me].location), owner = g->deeds[e].owner;
	seat_t *s = &g->seats[me];

	if (owner == BANK) {
		if ((*s->strategy->buy)(g, me, e)) {
			if (s->cash < estates[e].price) 
				(*s->strategy->raise)(g, me, estates[e].price);
			if (s->cash >= estates[e].price) {
				s->cash -= estates[e].price;
				g->deeds[e].owner = me;
				DEBUG("%d buys %s\n", me, estate_name(e));
				return;
			}
		}
		auction(g, e);
	} else if (owner != me && !g->deeds[e].mortgaged) {
		int amount = rent(g, e, thrown, special);
		DEBUG("%d pays %d to %d for %s\n", me, amount, owner, 
				estate_name(e));
		pay(g, me, owner, amount);
	}
}

static void land(game_t *g, int me, int thrown, int special) {
	field_t *f = &fields[g->seats[me].location];
	switch (f->type) {
		case GoToJail:
			g->seats[me].location = field_no(Jail1);
			break;
		case Estate:
			land_estate(g, me, thrown, special);
			break;
		case Tax:
			pay(g, me, BANK, f->amount);
			break;
		case Chance:
			card(g, me, &g->chance, thrown);
			/* NOP and money cards: the player stays here */
			if (&fields[g->seats[me].location] != f) return;
			break;
		case CChest:
			card(g, me, &g->cchest, thrown);
			if (&fields[g->seats[me].location] != f) return;
			break;
		default:
			break;
	}
	g->landed[g->seats[me].location]++;
}

static void turn_play(game_t *g, int me) {
	seat_t *s = &g->seats[me];
	int a, b, k, was_in_jail;

	(*s->strategy->manage)(g, me);

	if (in_jail(s->location) && (game_jail_cards(g, me) || 
				s->cash >= jail_fine) && 
			(*s->strategy->leave_jail)(g, me)) {
		if (!use_jail_card(&g->chance, me) && 
				!use_jail_card(&g->cchest, me)) 
			s->cash -= jail_fine;
		s->location = field_no(JustVisiting);
	}
	was_in_jail = in_jail(s->location);

	for (k = 0; k < 3; k++) {
		a = random_int(6) + 1;
		b = random_int(6) + 1;
		if (was_in_jail) {
			if (a != b && fields[s->location].type != Jail3) {
				s->location++;
				return;
			}
			if (a != b && !use_jail_card(&g->chance, me) &&
					!use_jail_card(&g->cchest, me) &&
					!pay(g, me, BANK, jail_fine)) return;
			s->location = field_no(JustVisiting);
		} else if (k == 2 && a == b) {
			s->location = field_no(Jail1);
			g->landed[s->location]++;
			return;
		}
		forward(g, me, (s->location + a + b)%40);
		DEBUG("%d (cash %d) throws %d+%d to %s\n", me, s->cash, a, b,
				fields[s->location].name);
		land(g, me, a + b, 0);
		if (!s->alive || g->no_alive < 2) return;
		if (a != b || was_in_jail || in_jail(s->location)) return;
	}
}

int game_worth(game_t *g, int player) {
	int i, worth = g->seats[player].cash;
	for (i = 0; i < 28; i++) {
		if (g->deeds[i].owner != player) continue;
		worth += g->deeds[i].mortgaged?game_mortgage_value(i):
			estates[i].price;
		worth += g->deeds[i].houses*house_prices[estates[i].type];
	}
	return worth;
}

int game_richest(game_t *g) {
	int i, worth, max = -1, richest = -1;
	for (i = 0; i < g->no_players; i++) {
		if (!g->seats[i].alive) continue;
		worth = game_worth(g, i);
		if (worth == max) richest = -1;
		if (worth <= max) continue;
		max = worth;
		richest = i;
	}
	return richest;
}

int game_play(game_t *g, strategy_t **strategies, int no_players, 
		int max_rounds) {
	int i;
	assert(no_players >= 2 && no_players <= MAX_PLAYERS);
	memset(g, 0, sizeof(*g));
	g->no_players = g->no_alive = no_players;
	g->houses = NO_HOUSES;
	g->hotels = NO_HOTELS;
	for (i = 0; i < no_players; i++) {
		g->seats[i].strategy = strategies[i];
		g->seats[i].alive = 1;
		g->seats[i].cash = start_cash;
	}
	for (i = 0; i < 28; i++) g->deeds[i].owner = BANK;
	deck_init(&g->chance, chances, no_chances);
	deck_init(&g->cchest, cchests, no_cchests);

	for (g->round = 1; g->round <= max_rounds; g->round++) {
		for (i = 0; i < no_players; i++) {
			if (g->seats[i].alive) turn_play(g, i);
			if (g->no_alive == 1) break;
		}
		if (g->no_alive == 1) break;
	}
	if (g->no_alive > 1) return -1;
	for (i = 0; !g->seats[i].alive; i++);
	return i;
}
