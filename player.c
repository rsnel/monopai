/* player.c - everything about the player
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
 * $Id: player.c 22 2004-08-12 21:59:41Z rsnel $
 */
#include <assert.h>
#include "monopai.h"
#include "mission.h"
#include "board.h"

void proceed(player_t *p) {
	assert(p->location->next);
	p->location = p->location->next;
	if (p->location->onproceed) (*p->location->onproceed)(p->location, p);
}

void receed(player_t *p) {
	assert(p->location->prev);
	p->location = p->location->prev;
	if (p->location->onreceed) (*p->location->onreceed)(p->location, p);
}

void directly(player_t *p, field_t *f) {
	assert(f);
	p->location = f;
}

void location_print(player_t *p) {
	field_print(p->location);
}

