#pragma once

#include "prelude.h"
#include "proc.h"
#include "unit.h"
#include "face.h"
#include "eventscript.h"

typedef uptr EventScr;

enum
{
	BACKGROUND_0,
	BACKGROUND_1,
	BACKGROUND_2,
	BACKGROUND_3,
	BACKGROUND_4,
	BACKGROUND_5,
	BACKGROUND_6,
	BACKGROUND_7,
	BACKGROUND_8,
	BACKGROUND_9,
	BACKGROUND_10,
	BACKGROUND_11,
	BACKGROUND_12,
	BACKGROUND_13,
	BACKGROUND_14,
	BACKGROUND_15,
	BACKGROUND_16,
	BACKGROUND_17,
	BACKGROUND_18,
	BACKGROUND_19,
	BACKGROUND_20,
};

enum
{
	EVENT_CMDRET_CONTINUE,
	EVENT_CMDRET_JUMPED,
	EVENT_CMDRET_YIELD,
	EVENT_CMDRET_REPEAT,
};

enum
{
	EVENT_FLAG_UNITCAM = 1 << 0,
	EVENT_FLAG_TEXTSKIPPED = 1 << 1,
	EVENT_FLAG_SKIPPED = 1 << 2,
	EVENT_FLAG_DISABLESKIP = 1 << 3,
	EVENT_FLAG_DISABLETEXTSKIP = 1 << 4,
	EVENT_FLAG_ENDMAPMAIN = 1 << 5,
	EVENT_FLAG_NOAUTOCLEAR = 1 << 6,
};

#define EVTCMD_GET_X_RAW(script) (((script) & 0x0000FFFF))
#define EVTCMD_GET_Y_RAW(script) (((script) & 0xFFFF0000) >> 16)

#define EVTCMD_GET_X(script) ((int)(EVTCMD_GET_X_RAW(script) & 0x8000 ? (EventScr)-1 : EVTCMD_GET_X_RAW(script)))
#define EVTCMD_GET_Y(script) ((int)(EVTCMD_GET_Y_RAW(script) & 0x8000 ? (EventScr)-1 : EVTCMD_GET_Y_RAW(script)))

struct EventProc
{
	/* 00 */ PROC_HEADER;

	/* 2C */ EventScr const *script_start;
	/* 30 */ EventScr const *script;
	/* 34 */ void (*on_skip)(void);
	/* 38 */ void (*on_idle)(struct EventProc *proc);
	/* 3C */ struct UnitInfo const *unit_info;
	/* 40 */ i32 msg_param;
	/* 44 */ i8 background;
	/* 45 */ bool8 no_map;
	/* 46 */ u8 flags;
	/* 47 */ // pad
	/* 48 */ u16 sleep_duration;
	/* 4A */ i16 cmd_short;
	/* 4C */ u8 cmd_byte;
	/* 4D */ // pad
	/* 50 */ i32 money_param;
	/* 54 */ u16 iid_param;
	/* 56 */ u8 pid_param;
	/* 57 */ u8 map_change_param;
};

struct EventCmdInfo
{
	int (*func)(struct EventProc *proc);
	int size;
};

extern struct EventCmdInfo CONST_DATA gEventCmdInfoTable[];

struct BackgroundEnt
{
	u8 const *img;
	u8 const *tsa;
	u16 const *pal;
};

extern EventScr const *gEventScriptQueue[]; // COMMON
extern u8 gEventScriptQueueIt; // COMMON

void MoveUnitFromInfo(struct UnitInfo const *info, struct Unit *unit, ProcPtr parent);
void LoadUnitWrapper(struct UnitInfo const *info, ProcPtr parent);
void FakeLoadUnit(struct UnitInfo const *info, struct Unit *unit);
void MoveUnitFromInfo(struct UnitInfo const *info, struct Unit *unit, ProcPtr parent);

void DisableEventSkip(void);
void EventDisableSkip(ProcPtr proc);
void Event_FadeOutOfBackgroundTalk(struct EventProc *proc);
void Event_FadeOutOfSkip(struct EventProc *proc);
void FadeFromBg_FadeToBlack(struct Proc *proc);
void FadeFromBg_FadeFromBlack(struct Proc *proc);
void FadeFromBg_ClearScreen(struct Proc *proc);
void FadeFromSkip_Start(struct Proc *proc);
ProcPtr StartEvent(EventScr const *script);
ProcPtr StartEventLocking(EventScr const *script, ProcPtr parent);
ProcPtr StartEventInternal(EventScr const *script, ProcPtr parent);
bool is_prep_save(void);
void request_prep(struct EventProc *proc);
void cancel_prep(struct EventProc *proc);
void Event_OnInit(struct EventProc *proc);
void Event_OnEnd(struct EventProc *proc);
void Event_ResetText(struct EventProc *proc);
void Event_RestartFromQueued(struct EventProc *proc);
void Event_MaybeEndMapMain(struct EventProc *proc);
void Event_ClearTextOnSkip(struct EventProc *proc);
bool Event_SkipAllowed(struct EventProc *proc);
void Event_DarkenThenFunc(void (*func)(struct EventProc *proc), struct EventProc *eproc);

struct DarkenFuncProc
{
	/* 00 */ PROC_HEADER;

	/* 29 */ u8 pad_29[0x4C - 0x29];

	/* 4C */ struct EventProc *eventProc;
	/* 50 */ void (*func)(struct EventProc *proc);

	/* 54 */ u8 pad_54[0x64 - 0x54];

	/* 64 */ short q4_darkenStep;
	/* 66 */ short q4_darken;
};

void DarkenThenFunc_OnInit(struct DarkenFuncProc *proc);
void DarkenThenFunc_OnLoop(struct DarkenFuncProc *proc);
void DarkenThenFunc_StartDarken(struct DarkenFuncProc *proc);
void DarkenThenFunc_StepDarken(struct DarkenFuncProc *proc);
void Event_MainLoop(struct EventProc *proc);
void Event_WaitForFaceEnd(struct EventProc *proc);
int EvtCmd_Sleep(struct EventProc *proc);
int EvtCmd_Background(struct EventProc *proc);
int EvtCmd_BackgroundMore(struct EventProc *proc);
int EvtCmd_ClearTalk(struct EventProc *proc);
int EvtCmd_ClearSkip(struct EventProc *proc);
void DisplayBackground(int background);
void DisplayBackgroundNoClear(int background);
int EvtCmd_Talk(struct EventProc *proc);
int EvtCmd_TalkMore(struct EventProc *proc);
int EvtCmd_TalkAuto(struct EventProc *proc);
int EvtCmd_TalkContinue(struct EventProc *proc);
void EventTalkWait(struct EventProc *proc);
int EvtCmd_CameraPosition(struct EventProc *proc);
int EvtCmd_CameraPid(struct EventProc *proc);
bool CanDisplayUnitMovement(struct EventProc *proc, int x, int y);
int EvtCmd_MovePosition(struct EventProc *proc);
int EvtCmd_MovePid(struct EventProc *proc);
int EvtCmd_MovePidScript(struct EventProc *proc);
int EvtCmd_MovePositionScript(struct EventProc *proc);
int EvtCmd_MovePidNextTo(struct EventProc *proc);
void TryMoveUnit(struct Unit *unit, int x, int y, i8 moveClosest);
bool TryMoveUnitDisplayed(ProcPtr proc, struct Unit *unit, int x, int y);
bool DisplayMovement(struct EventProc *proc, struct Unit *unit, u8 const *movescr);
void WaitForMu_0800F094(struct Proc *proc);
void WaitForMu_OnLoop(struct Proc *proc);
int EvtCmd_LoadUnits(struct EventProc *proc);
int EvtCmd_LoadUnitsParty(struct EventProc *proc);
int GetNextAvailableBlueUnitId(int start);
bool UnitInfoRequiresNoMovement(struct UnitInfo const *info);
void EventUnitLoadWait(struct EventProc *proc);
void EventLoadUnitsAsParty(struct EventProc *proc);
void EventMovementWait(struct EventProc *proc);
int EvtCmd_WaitForMovement(struct EventProc *proc);
int EvtCmd_UnitCameraOn(struct EventProc *proc);
int EvtCmd_UnitCameraOff(struct EventProc *proc);
int EvtCmd_Func(struct EventProc *proc);
int EvtCmd_FuncUntil(struct EventProc *proc);
int EvtCmd_FuncWhile(struct EventProc *proc);
int EvtCmd_Stop(struct EventProc *proc);
int EvtCmd_Label(struct EventProc *proc);
int EventGotoLabel(ProcPtr proc, int label);
int EvtCmd_Goto(struct EventProc *proc);
int EvtCmd_GotoIfnAlive(struct EventProc *proc);
int EvtCmd_GotoIfnInTeam(struct EventProc *proc);
int EvtCmd_GotoIfyFunc(struct EventProc *proc);
int EvtCmd_GotoIfnFunc(struct EventProc *proc);
int EvtCmd_GotoIfySkip(struct EventProc *proc);
int EvtCmd_GotoIfyFlag(struct EventProc *proc);
int EvtCmd_GotoIfnFlag(struct EventProc *proc);
int EvtCmd_GotoIfyActive(struct EventProc *proc);
int EvtCmd_Jump(struct EventProc *proc);
int EvtCmd_GiveItem(struct EventProc *proc);
int EvtCmd_GiveItemTo(struct EventProc *proc);
int EventGiveItem(struct Unit *unit, u16 iid, struct EventProc *proc);
int EvtCmd_MapChange(struct EventProc *proc);
int EvtCmd_MapChangePosition(struct EventProc *proc);
int EvtCmd_SetFaction(struct EventProc *proc);
int EvtCmd_FlashCursorPosition(struct EventProc *proc);
int EvtCmd_FlashCursorPid(struct EventProc *proc);
void EventFlashCursorWait(struct EventProc *proc);
void FlashCursor_OnInit(struct Proc *proc);
void FlashCursor_OnLoop(struct Proc *proc);
int EvtCmd_PutCursor(struct EventProc *proc);
void EventCursor_OnLoop(struct Proc *proc);
int EvtCmd_ClearCursors(struct EventProc *proc);
int EvtCmd_RemovePid(struct EventProc *proc);
int EvtCmd_RemovePidDisplayed(struct EventProc *proc);
void EventRemoveDisplayedWait(struct EventProc *proc);
void SetUnitAi(struct Unit *unit, u8 ai_a, u8 ai_b, u8 unused);
int EvtCmd_SetAiPid(struct EventProc *proc);
int EvtCmd_SetAiPosition(struct EventProc *proc);
int EvtCmd_SetFlag(struct EventProc *proc);
int EvtCmd_ClearFlag(struct EventProc *proc);
int EvtCmd_PlayBgm(struct EventProc *proc);
int EvtCmd_OverrideBgm(struct EventProc *proc);
int EvtCmd_RestoreBgm(struct EventProc *proc);
int EvtCmd_FadeBgmOut(struct EventProc *proc);
int EvtCmd_LowerBgmVolume(struct EventProc *proc);
int EvtCmd_RestoreBgmVolume(struct EventProc *proc);
int EvtCmd_PlaySe(struct EventProc *proc);
int EventEndBattleMap(ProcPtr proc);
int EvtCmd_NextChapter(struct EventProc *proc);
int EvtCmd_EndGame(struct EventProc *proc);
int EvtCmd_SetMap(struct EventProc *proc);
int EvtCmd_NoSkip(struct EventProc *proc);
void EventFadeFromSkipWait(struct EventProc *proc);
int EvtCmd_NoSkipNoTextSkip(struct EventProc *proc);
int EvtCmd_YesSkip(struct EventProc *proc);
int EvtCmd_FadeToBlack(struct EventProc *proc);
int EvtCmd_FadeFromBlack(struct EventProc *proc);
int EvtCmd_FadeToWhite(struct EventProc *proc);
int EvtCmd_FadeFromWhite(struct EventProc *proc);
int EvtCmd_ExitMap(struct EventProc *proc);
int EvtCmd_EnterMap(struct EventProc *proc);
int EvtCmd_GiveMoney(struct EventProc *proc);
int EvtCmd_FightScript(struct EventProc *proc);
void EventScriptedBattleWait(struct EventProc *proc);
void EventScriptedBattleWaitB(struct EventProc *proc);
int EvtCmd_DisableAutoClear(struct EventProc *proc);
int EvtCmd_FuncOnSkip(struct EventProc *proc);
int EvtCmd_SetWeather(struct EventProc *proc);
void DoChangeWeather(struct Proc *proc);
int EvtCmd_WmStart(struct EventProc *proc);
int EvtCmd_WmEnd(struct EventProc *proc);
int EvtCmd_WmZoomTo(struct EventProc *proc);
int EvtCmd_WmZoomBack(struct EventProc *proc);
void EventWmZoomWait(struct EventProc *proc);
int EvtCmd_WmPutFace(struct EventProc *proc);

struct WmEventFaceProc
{
	/* 00 */ PROC_HEADER;

	/* 2A */ i16 face_slot;
	/* 2C */ i16 x;
	/* 2E */ i16 y;
	/* 30 */ i16 fid;
	/* 32 */ u16 disp;
	/* 34 */ i16 x_offset_start;
	/* 36 */ i16 blend_value;
};

void WmPutFace_OnInit(struct WmEventFaceProc *proc);
void WmPutFace_OnLoop(struct WmEventFaceProc *proc);
int EvtCmd_WmRemoveFace(struct EventProc *proc);
void WmRemoveFace_OnInit(struct WmEventFaceProc *proc);
void WmRemoveFace_OnLoop(struct WmEventFaceProc *proc);
void WmRemoveFace_OnEnd(struct WmEventFaceProc *proc);
int EvtCmd_WmMoveFace(struct EventProc *proc);
void WmMoveFace_OnInit(struct WmEventFaceProc *proc);
void WmMoveFace_OnLoop(struct WmEventFaceProc *proc);
int EvtCmd_WmNop54(struct EventProc *proc);
int EvtCmd_WmNop55(struct EventProc *proc);
int EvtCmd_WmTalk(struct EventProc *proc);
int EvtCmd_WmTalkBoxBottom(struct EventProc *proc);
int EvtCmd_WmTalkBoxTop(struct EventProc *proc);
int EvtCmd_WmTalkBoxRemove(struct EventProc *proc);
int EvtCmd_WmArrow(struct EventProc *proc);
int EvtCmd_WmPutHighlight(struct EventProc *proc);
int EvtCmd_WmRemoveHighlight(struct EventProc *proc);
void EventWmRemoveHighlightWait(struct EventProc *proc);
int EvtCmd_WmRemoveBothHighlights(struct EventProc *proc);
void EventWmRemoveHighlightsWait(struct EventProc *proc);
int EvtCmd_StartWmDot(struct EventProc *proc);
int EvtCmd_WmRemoveDot(struct EventProc *proc);
int EvtCmd_WmPutFlag(struct EventProc *proc);
int EvtCmd_WmRemoveFlag(struct EventProc *proc);
int EvtCmd_WmPutMapText(struct EventProc *proc);
int EvtCmd_WmRemoveMapText(struct EventProc *proc);
int EvtCmd_End(struct EventProc *proc);
int EvtCmd_Kill(struct EventProc *proc);
void EventClearTalkDisplayed(struct EventProc *proc);
void ClearTalk(void);
void func_fe6_08011F4C(void);
void func_fe6_08011F64(void);
bool IsEventRunning(void);
bool IsEventProcRunning(void);
void KillTalkAndEvent(void);
void SetFightEventFaceConfig(void);
ProcPtr StartTalkEvent(int msgid);
ProcPtr StartTalkSupportEvent(int msgid);
void StartWeaponBrokePopup(u16 item, ProcPtr parent);
void StartPopup_08012070(u16 item, ProcPtr parent);
void StartWeaponLevelGainedPopup(u16 item, ProcPtr parent);
void StartPopup_080120D0(int amount, ProcPtr parent);
void StartPopup_08012120(u16 item, ProcPtr parent);
void StartStoleItemPopup(u16 item, ProcPtr parent);
void StartSupportLevelGaindPopup(ProcPtr parent);
void StartGiveItem(struct Unit *unit, u16 iid, ProcPtr parent);
void GiveItem_DoPopup(struct Proc *proc);
void GiveItem_DoGiveItem(struct Proc *proc);
void StartGiveItemEvent(u16 iid);
void StartGiveItemToEvent(u16 pid, u16 iid);
void StartGiveMoneyEvent(int amount);
void StartMapChangeEvent(u8 id);
void StartChestItemEvent(u16 iid, u8 id);
void StartChestMoneyEvent(int amount, u8 id);
void SetEventTalkSkipped(void);
int GetPlayerMaxDeployCount(void);
void InitPlayerDeployUnits(void);
void InitPlayerDeployUnitPositions(void);
void MoveUnitToFirstAvailableDeployPosition(struct Unit *unit);
void func_fe6_080126FC(int a, int b);
void Event_SetExitMap(struct EventProc *proc);
void Event_SetEnterMap(struct EventProc *proc);
void ResetWeather(void);
void func_fe6_08012780(void);
void func_fe6_08012798(void);
void func_fe6_080127B0(void);

extern struct ProcScr CONST_DATA ProcScr_Popup[];
extern struct ProcScr CONST_DATA ProcScr_PopupIconSprite[];
extern struct ProcScr CONST_DATA ProcScr_SceneReturnFromBackgroundTalk[];
extern struct ProcScr CONST_DATA ProcScr_SceneEndFade[];
extern struct ProcScr CONST_DATA ProcScr_Event[];
extern struct ProcScr CONST_DATA ProcScr_Event_Unused_085C4104[];
extern struct ProcScr CONST_DATA ProcScr_DarkenThenFunc[];
extern struct ProcScr CONST_DATA ProcScr_EventWaitForMu[];
extern struct ProcScr CONST_DATA ProcScr_FlashCursor[];
extern struct ProcScr CONST_DATA ProcScr_EventCursor[];
extern struct ProcScr CONST_DATA ProcScr_Unused_085C45B8[];
extern struct ProcScr CONST_DATA ProcScr_WeatherChangeFade[];
extern struct ProcScr CONST_DATA ProcScr_WmEventShowFace[];
extern struct ProcScr CONST_DATA ProcScr_WmEventHideFace[];
extern struct ProcScr CONST_DATA ProcScr_WmEventMoveFace[];

extern struct BackgroundEnt CONST_DATA gBackgroundTable[];
extern struct FaceVramEnt CONST_DATA gWmEventFaceConfig[];
extern struct FaceVramEnt CONST_DATA gFightEventFaceConfig[];

extern EventScr CONST_DATA EventScr_AutoTalk[];
extern EventScr CONST_DATA EventScr_085C46DC[];

extern EventScr CONST_DATA EventScr_Item[];
extern EventScr CONST_DATA EventScr_ItemTo[];
extern EventScr CONST_DATA EventScr_Money[];
extern EventScr CONST_DATA EventScr_MapChange[];
extern EventScr CONST_DATA EventScr_ItemChest[];
extern EventScr CONST_DATA EventScr_MoneyChest[];
