/* roll.h - let's roll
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
 * $Id: roll.h 20 2004-08-12 13:44:20Z rsnel $
 */
#ifndef INCLUDE_MONOPAI_ROLL_H
#define INCLUDE_MONOPAI_ROLL_H

#include "player.h"

void roll_eq(player_t*);

void roll_neq(player_t*);

void roll(player_t*);

#endif /* INCLUDE_MONOPAI_ROLL_H */
