/* mission.c - everything about the walk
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
 * $Id: mission.c 21 2004-08-12 14:26:30Z rsnel $
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "monopai.h"
#include "board.h"
#include "player.h"
#include "cclike.h"
#include "mission.h"

static void proceedby(player_t *p, int by) {
	int i = 0;
	if (by == 0) FATAL("nonsense!\n");
	if (by > 0) while (i++ < by) proceed(p);
	else while (i++ < -by) receed(p);
}

static void proceedto(player_t *p, field_t *f) {
	if (p->location == f) FATAL("already there, nonsense!\n");
	while (p->location != f) proceed(p);
}

static void proceedtotype(player_t *p, estate_type_t t) {
	if (p->location->type == Estate && p->location->einfo->type == t) 
		FATAL("already there, nonsense!\n");
	while (!(p->location->type == Estate && 
				p->location->einfo->type == t)) proceed(p);
}

static void recedeto(player_t *p, field_t *f) {
	if (p->location == f) FATAL("already there, nonsense!\n");
	while (p->location != f) receed(p);
}
	
void accomplish(player_t *p, mission_t *m) {
	switch (m->type) {
		case ProceedBy:
			proceedby(p, m->spec.by);
			break;
		case ProceedTo:
			proceedto(p, m->spec.to);
			break;
		case ProceedToType:
			proceedtotype(p, m->spec.totype);
			p->special = 1;
			break;
		case RecedeTo:
			recedeto(p, m->spec.to);
			break;
		case DirectTo:
			directly(p, m->spec.to);
			break;
		case None:
			FATAL("no mission not allowed\n");
			break;
	}
	/* land */
	switch (p->location->type) {
		case GoToJail:
			directly(p, board_resolve_bytype(Jail1));
		case Estate:
		case Go:
		case FreeParking:
		case Tax:
		case Jail1:
		case Jail2:
		case Jail3:
		case JustVisiting:
			p->location->probability += p->probability;
			if (p->special) p->location->special += p->probability;
			else p->location->pips += p->probability*p->pips;
			break;
		case Chance:
			chance(p);
			break;
		case CChest:
			cchest(p);
			break;
	}
}

void accomplish_jail(player_t *p) {
	mission_t m;
	m.type = DirectTo;
	m.spec.to = board_resolve_bytype(Jail1);
	accomplish(p, &m);
}
