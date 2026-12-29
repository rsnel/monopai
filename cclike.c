/* cclike.c - chance and community chest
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
 * $Id: cclike.c 20 2004-08-12 13:44:20Z rsnel $
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include "monopai.h"
#include "mission.h"
#include "board.h"
#include "player.h"
#include "cclike.h"
#include "line_in.h"

cclike_t chances[MAX_CCLIKES];
int no_chances;
double chance_prob;

cclike_t cchests[MAX_CCLIKES];
int no_cchests;
double cchest_prob;

static void parse(cclike_t *c, FILE *fp) {
	char buffer[256];
	int tmp;
	line_in(buffer, fp);

	c->money = NoMoney;
	c->amount = c->hotel = 0;

	if (!strncmp(buffer, "PROCEEDTO ", 10)) {
		c->mission.spec.to = board_resolve(buffer + 10);
		c->mission.type = ProceedTo;
	} else if (!strncmp(buffer, "PROCEEDTOTYPE ", 14)) {
		c->mission.spec.totype = estate_resolve(buffer + 14);
		c->mission.type = ProceedToType;
	} else if (!strncmp(buffer, "RECEDETO ", 9)) {
		c->mission.spec.to = board_resolve(buffer + 9);
		c->mission.type = RecedeTo;
	} else if (!strncmp(buffer, "RECEDEBY ", 9)) {
		if (sscanf(buffer + 9, "%d\n", &tmp) != 1) 
			FATAL("format error\n");
		c->mission.spec.by = -tmp;
		c->mission.type = ProceedBy;
	} else if (!strncmp(buffer, "DIRECTLYTO ", 11)) {
		c->mission.spec.to = board_resolve(buffer + 11);
		c->mission.type = DirectTo;
	} else if (sscanf(buffer, "RECEIVE %d", &c->amount) == 1) {
		c->money = Receive;
		c->mission.type = None;
	} else if (sscanf(buffer, "PAY %d", &c->amount) == 1) {
		c->money = Pay;
		c->mission.type = None;
	} else if (sscanf(buffer, "RECEIVEEACH %d", &c->amount) == 1) {
		c->money = ReceiveEach;
		c->mission.type = None;
	} else if (sscanf(buffer, "PAYEACH %d", &c->amount) == 1) {
		c->money = PayEach;
		c->mission.type = None;
	} else if (sscanf(buffer, "REPAIRS %d %d", &c->amount, 
				&c->hotel) == 2) {
		c->money = Repairs;
		c->mission.type = None;
	} else if (!strcmp(buffer, "JAILFREE")) {
		c->money = JailFree;
		c->mission.type = None;
	} else if (!strncmp(buffer, "NOP", 3)) {
		c->mission.type = None;
	} else FATAL("format error\n");
}

static void cclike_init(cclike_t *cclike, int *no, FILE *fp) {
	int i;
	if (fscanf(fp, "%d\n", no) != 1) FATAL("format error\n");
	DEBUG("no_cclikes=%d\n", *no);
	if (*no > MAX_CCLIKES || *no < 0) FATAL("too much or too little\n");
	for (i = 0; i < *no; i++) parse(&cclike[i], fp);
}

void chance_init(FILE *fp) {
	cclike_init(chances, &no_chances, fp);
	chance_prob = 1./(double)no_chances;
}

void cchest_init(FILE *fp) {
	cclike_init(cchests, &no_cchests, fp);
	cchest_prob = 1./(double)no_cchests;
}

static void cclike(player_t *start, cclike_t *cclike, int *no, double prob) {
	int i;
	player_t p;
	for (i = 0; i < *no; i++) {
		memcpy(&p, start, sizeof(p));
		p.probability *= prob;
		if (cclike[i].mission.type == None) 
			p.location->probability += p.probability;
		else accomplish(&p, &cclike[i].mission);
	}
}

void chance(player_t *p) {
	cclike(p, chances, &no_chances, chance_prob);
}

void cchest(player_t *p) {
	cclike(p, cchests, &no_cchests, cchest_prob);
}
