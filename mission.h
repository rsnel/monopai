/* mission.h - everything about the walk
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
 * $Id: mission.h 21 2004-08-12 14:26:30Z rsnel $
 */
#ifndef INCLUDE_MONOPAI_MISSION_H
#define INCLUDE_MONOPAI_MISSION_H

#include "board.h"
#include "estate.h"
#include "player.h"

typedef enum { ProceedBy, ProceedTo, ProceedToType,
	RecedeTo, DirectTo, None } mission_type_t;

typedef struct {
	mission_type_t type;
	union {
		int by;
		field_t *to;
		estate_type_t totype;
	} spec;
} mission_t;

void accomplish(player_t*, mission_t*);

void accomplish_jail(player_t*);

#endif /* INCLUDE_MONOPAI_MISSION_H */
