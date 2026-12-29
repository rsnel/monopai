/* cclike.h - chance and community chest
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
 * $Id: cclike.h 20 2004-08-12 13:44:20Z rsnel $
 */
#ifndef INCLUDE_MONOPAI_CCLIKE_H
#define INCLUDE_MONOPAI_CCLIKE_H

#define MAX_CCLIKES 32

#include "mission.h"

/* cards that are about money have no mission (type None) */
typedef enum { NoMoney, Receive, Pay, ReceiveEach, PayEach, Repairs,
	JailFree } money_type_t;

typedef struct {
	mission_t mission;
	money_type_t money;
	int amount; /* per house in case of Repairs */
	int hotel;
} cclike_t;

extern cclike_t chances[MAX_CCLIKES];
extern int no_chances;
extern double chance_prob;

extern cclike_t cchests[MAX_CCLIKES];
extern int no_cchests;
extern double cchest_prob;

void chance_init(FILE*);

void cchest_init(FILE*);

void chance(player_t*);

void cchest(player_t*);

#endif /* INCLUDE_MONOPAI_MISSION_H */
