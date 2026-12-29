/* player.h - everything about the player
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
 * $Id: player.h 21 2004-08-12 14:26:30Z rsnel $
 */
#ifndef INCLUDE_MONOPAI_PLAYER_H
#define INCLUDE_MONOPAI_PLAYER_H

#include "board.h"

typedef struct {
	field_t *location;
	double probability;
	int pips; /* number thrown to get here */
	int special; /* moved by a PROCEEDTOTYPE card */
} player_t;

void proceed(player_t*);

void receed(player_t*);

void directly(player_t*, field_t*);

void location_print(player_t*);

#endif /* INCLUDE_MONOPAI_PLAYER_H */
