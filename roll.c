/* roll.c - let's roll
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
 * $Id: roll.c 20 2004-08-12 13:44:20Z rsnel $
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mission.h"
#include "player.h"

double steiner[11]  = {
	1./36., 2./36, 3./36., 4./36., 5./36., 6./36.,
	5./36., 4./36, 3./36., 2./36., 1./36. };

double steiner_neq[9] = { 1./15., 1./15., 2./15., 2./15., 3./15.,
	2./15., 2./15., 1./15., 1./15. };

void roll_neq(player_t *start) {
	int i;
	player_t p;
	mission_t m;
	m.type = ProceedBy;
	for (i = 0; i < 9; i++) {
		m.spec.by = i + 3;
		memcpy(&p, start, sizeof(p));
		p.probability *= steiner_neq[i];
		p.pips = m.spec.by;
		accomplish(&p, &m);
	}
}

void roll_eq(player_t *start) {
	int i;
	player_t p;
	mission_t m;
	m.type = ProceedBy;
	for (i = 0; i < 6; i++) {
		m.spec.by = 2*(i + 1);
		memcpy(&p, start, sizeof(p));
		p.probability *= 1./6.;
		p.pips = m.spec.by;
		accomplish(&p, &m);
	}
}

void roll(player_t *start) {
	player_t p;
	memcpy(&p, start, sizeof(p));
	p.probability *= 1./6.;
	roll_eq(&p);
	memcpy(&p, start, sizeof(p));
	p.probability *= 5./6.;
	roll_neq(&p);
}

#if 0
void roll(player_t *start) {
	int i;
	player_t p;
	mission_t m;
	m.type = ProceedBy;
	for (i = 0; i < 11; i++) {
		m.spec.by = i + 2;
		memcpy(&p, start, sizeof(p));
		p.probability *= steiner[i];
		accomplish(&p, &m);
	}
}
#endif
