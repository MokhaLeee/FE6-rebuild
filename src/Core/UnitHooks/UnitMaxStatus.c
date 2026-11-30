#include "prelude.h"
#include "unit.h"
#include "faction.h"

#include "lvup.h"

#define UNIT_STATUS_MAX 120

/**
 * in replace of UNIT_POW_CAP...
 */

int GetUnitMaxStatusHp(struct Unit *unit)
{
	int status = UNIT_HP_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].hp;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusPow(struct Unit *unit)
{
	int status = UNIT_POW_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].pow;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusMag(struct Unit *unit)
{
	int status = UNIT_MAG_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].mag;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusMp(struct Unit *unit)
{
	int status = UNIT_MP_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].mp;
	LIMIT_AREA(status, 0, UNIT_MP_MAX);
	return status;
}

int GetUnitMaxStatusSkl(struct Unit *unit)
{
	int status = UNIT_SKL_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].skl;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusSpd(struct Unit *unit)
{
	int status = UNIT_SPD_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].spd;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusLck(struct Unit *unit)
{
	int status = UNIT_LCK_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].lck;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusDef(struct Unit *unit)
{
	int status = UNIT_DEF_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].def;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusRes(struct Unit *unit)
{
	int status = UNIT_RES_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].res;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusMov(struct Unit *unit)
{
	int status = UNIT_MOV_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].mov;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}

int GetUnitMaxStatusCon(struct Unit *unit)
{
	int status = UNIT_CON_CAP(unit);
	u8 pid = UNIT_PID(unit);

	status += gpUnitMaxStatusConfigTable[pid].con;
	LIMIT_AREA(status, 0, UNIT_STATUS_MAX);
	return status;
}
