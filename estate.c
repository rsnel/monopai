/* estate.c - everything about the types of estates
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
 * $Id: estate.c 20 2004-08-12 13:44:20Z rsnel $
 */
#include <stdlib.h>
#include <string.h>
#include "monopai.h"
#include "line_in.h"
#include "estate.h"

char estate_type_names[10][128];

estate_info_t estates[28];

void estate_init(FILE *fp) {
	int i;
	for (i = 0; i < 10; i++)
		line_in(estate_type_names[i], fp);
}

estate_type_t estate_resolve(char *type) {
	int i;
	for (i = 0; i < 10; i++)
		if (!strcmp(type, estate_type_names[i])) return i;
	FATAL("unable to resolve estate type %s\n", type);
}
