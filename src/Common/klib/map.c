#include "prelude.h"
#include "unit.h"
#include "map.h"
#include "klib.h"

inline bool IsPositionValid(int x, int y)
{
	if (x < 0)
		return false;

	if (y < 0)
		return false;

	if (x > gMapSize.x)
		return false;

	if (y > gMapSize.y)
		return false;

	return true;
}

/*
 * The unit standing on a tile, or NULL.  gMapUnit keeps the unit id per tile
 * (0 = empty), so this is just the map lookup with the bounds clamp that a
 * scan of a neighbourhood needs: the aura scan walks tiles around a unit and
 * must not read past the map on the edges.
 */
struct Unit *GetUnitAtPosition(int x, int y)
{
	if (x < 0 || y < 0)
		return NULL;

	if (x >= gMapSize.x || y >= gMapSize.y)
		return NULL;

	return GetUnit(gMapUnit[y][x]);
}
