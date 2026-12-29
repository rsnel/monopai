/* ai.h - the players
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
#ifndef INCLUDE_MONOPAI_AI_H
#define INCLUDE_MONOPAI_AI_H

#include "turn.h"
#include "game.h"

/* NULL terminated */
extern strategy_t *strategies[];

/* visits is the equilibrium as calculated by turn_equilibrium */
void ai_init(visit_t *visits);

/* make a variant of a strategy with other knobs */
strategy_t *ai_variant(strategy_t*, knobs_t*);

/* a name from strategies, optionally followed by the knobs:
 * income:HORIZON:LEVEL:RESERVE or
 * rival:HORIZON:LEVEL:RESERVE:POWER:GREED:DEMAND */
strategy_t *ai_resolve(char *name);

#endif /* INCLUDE_MONOPAI_AI_H */
