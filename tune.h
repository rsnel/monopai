/* tune.h - let strategies play each other to improve them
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
#ifndef INCLUDE_MONOPAI_TUNE_H
#define INCLUDE_MONOPAI_TUNE_H

#include "game.h"

/* search for better knobs, beginning with those of start. A match is
 * no_pairs*2 games with no_players (even) at the table */
void tune(strategy_t *start, int no_pairs, int no_players, int seed);

#endif /* INCLUDE_MONOPAI_TUNE_H */
