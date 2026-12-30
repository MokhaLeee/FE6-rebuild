#include "prelude.h"
#include "chapterinfo.h"
#include "map.h"

static const u16 tiles_village_ruins[] = {
	METATILE(903), METATILE(904), METATILE(905),
	METATILE(935), METATILE(936), METATILE(937),
	METATILE(967), METATILE(968), METATILE(969),
};

static const u16 tiles_village_closed[] = {
	METATILE(32),
};

/* GetMapChangeIdAt 取最后一个匹配项，村口关门记录须排在整村废墟之后。 */
const struct MapChangeInfo MapChange_Ch1[] = {
	{
		.id = 0,
		.x = 14,
		.y = 17,
		.width = 3,
		.height = 3,
		.metatiles = tiles_village_ruins,
	},
	{
		.id = 1,
		.x = 6,
		.y = 7,
		.width = 3,
		.height = 3,
		.metatiles = tiles_village_ruins,
	},
	{
		.id = 2,
		.x = 15,
		.y = 19,
		.width = 1,
		.height = 1,
		.metatiles = tiles_village_closed,
	},
	{
		.id = 3,
		.x = 7,
		.y = 9,
		.width = 1,
		.height = 1,
		.metatiles = tiles_village_closed,
	},
	{ .id = -1 }
};
