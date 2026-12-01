#include "prelude.h"
#include "unit.h"
#include "support.h"
#include "item.h"
#include "constants/icons.h"

extern const unsigned char GFX_AffinIcon_Light[];
extern const unsigned char GFX_AffinIcon_Dark[];
extern const unsigned char GFX_AffinIcon_Thunder[];
extern const unsigned char GFX_AffinIcon_Wind[];
extern const unsigned char GFX_AffinIcon_Anima[];
extern const unsigned char GFX_AffinIcon_Ice[];
extern const unsigned char GFX_AffinIcon_Fire[];

CONTENT_DATA u8 const *const gAffinIcons[] = {
	[AFFINITY_1] = GFX_AffinIcon_Fire,
	[AFFINITY_2] = GFX_AffinIcon_Thunder,
	[AFFINITY_3] = GFX_AffinIcon_Wind,
	[AFFINITY_4] = GFX_AffinIcon_Ice,
	[AFFINITY_5] = GFX_AffinIcon_Dark,
	[AFFINITY_6] = GFX_AffinIcon_Light,
	[AFFINITY_7] = GFX_AffinIcon_Anima,
};

extern const unsigned char GFX_MountIcon_Mount[];
extern const unsigned char GFX_MountIcon_Wyvern[];
extern const unsigned char GFX_MountIcon_Pegasus[];

CONTENT_DATA u8 const *const gMountIcons[] = {
	[1] = GFX_MountIcon_Mount,
	[2] = GFX_MountIcon_Wyvern,
	[3] = GFX_MountIcon_Pegasus,
};

extern const unsigned char GFX_WtypeIcon_Light[];
extern const unsigned char GFX_WtypeIcon_Dark[];
extern const unsigned char GFX_WtypeIcon_Anima[];
extern const unsigned char GFX_WtypeIcon_Bow[];
extern const unsigned char GFX_WtypeIcon_Lance[];
extern const unsigned char GFX_WtypeIcon_Staff[];
extern const unsigned char GFX_WtypeIcon_Sword[];
extern const unsigned char GFX_WtypeIcon_Axe[];

CONTENT_DATA u8 const *const gWTypeIcons[] = {
	[ITEM_KIND_SWORD] = GFX_WtypeIcon_Sword,
	[ITEM_KIND_AXE] = GFX_WtypeIcon_Axe,
	[ITEM_KIND_LANCE] = GFX_WtypeIcon_Lance,
	[ITEM_KIND_BOW] = GFX_WtypeIcon_Bow,
	[ITEM_KIND_ANIMA] = GFX_WtypeIcon_Anima,
	[ITEM_KIND_LIGHT] = GFX_WtypeIcon_Light,
	[ITEM_KIND_ELDER] = GFX_WtypeIcon_Dark,
	[ITEM_KIND_STAFF] = GFX_WtypeIcon_Staff,
};

/* Item icons as a pointer table, one entry per icon slot 0x00..0x9F. */
extern const unsigned char GFX_ItemIcon_IronSword[];
extern const unsigned char GFX_ItemIcon_IronBlade[];
extern const unsigned char GFX_ItemIcon_SteelSword[];
extern const unsigned char GFX_ItemIcon_SilverSword[];
extern const unsigned char GFX_ItemIcon_SlimSword[];
extern const unsigned char GFX_ItemIcon_PoisonSword[];
extern const unsigned char GFX_ItemIcon_BraveSword[];
extern const unsigned char GFX_ItemIcon_LightBrand[];
extern const unsigned char GFX_ItemIcon_Durandal[];
extern const unsigned char GFX_ItemIcon_Armorslayer[];
extern const unsigned char GFX_ItemIcon_Rapier[];
extern const unsigned char GFX_ItemIcon_KillingEdge[];
extern const unsigned char GFX_ItemIcon_Lancereaver[];
extern const unsigned char GFX_ItemIcon_WoDao[];
extern const unsigned char GFX_ItemIcon_BindingBlade[];
extern const unsigned char GFX_ItemIcon_IronLance[];
extern const unsigned char GFX_ItemIcon_SteelLance[];
extern const unsigned char GFX_ItemIcon_SilverLance[];
extern const unsigned char GFX_ItemIcon_SlimLance[];
extern const unsigned char GFX_ItemIcon_PoisonLance[];
extern const unsigned char GFX_ItemIcon_BraveLance[];
extern const unsigned char GFX_ItemIcon_Javelin[];
extern const unsigned char GFX_ItemIcon_Maltet[];
extern const unsigned char GFX_ItemIcon_Horseslayer[];
extern const unsigned char GFX_ItemIcon_KillerLance[];
extern const unsigned char GFX_ItemIcon_Axereaver[];
extern const unsigned char GFX_ItemIcon_IronAxe[];
extern const unsigned char GFX_ItemIcon_SteelAxe[];
extern const unsigned char GFX_ItemIcon_SilverAxe[];
extern const unsigned char GFX_ItemIcon_PoisonAxe[];
extern const unsigned char GFX_ItemIcon_BraveAxe[];
extern const unsigned char GFX_ItemIcon_HandAxe[];
extern const unsigned char GFX_ItemIcon_Armads[];
extern const unsigned char GFX_ItemIcon_Hammer[];
extern const unsigned char GFX_ItemIcon_KillerAxe[];
extern const unsigned char GFX_ItemIcon_Swordreaver[];
extern const unsigned char GFX_ItemIcon_DevilAxe[];
extern const unsigned char GFX_ItemIcon_Halberd[];
extern const unsigned char GFX_ItemIcon_IronBow[];
extern const unsigned char GFX_ItemIcon_SteelBow[];
extern const unsigned char GFX_ItemIcon_SilverBow[];
extern const unsigned char GFX_ItemIcon_PoisonBow[];
extern const unsigned char GFX_ItemIcon_KillerBow[];
extern const unsigned char GFX_ItemIcon_BraveBow[];
extern const unsigned char GFX_ItemIcon_Longbow[];
extern const unsigned char GFX_ItemIcon_Mulagir[];
extern const unsigned char GFX_ItemIcon_Ballista[];
extern const unsigned char GFX_ItemIcon_IronBallista[];
extern const unsigned char GFX_ItemIcon_KillerBallista[];
extern const unsigned char GFX_ItemIcon_Fire[];
extern const unsigned char GFX_ItemIcon_Thunder[];
extern const unsigned char GFX_ItemIcon_Fimbulvetr[];
extern const unsigned char GFX_ItemIcon_Elfire[];
extern const unsigned char GFX_ItemIcon_Aircalibur[];
extern const unsigned char GFX_ItemIcon_Fenrir[];
extern const unsigned char GFX_ItemIcon_Bolting[];
extern const unsigned char GFX_ItemIcon_Forblaze[];
extern const unsigned char GFX_ItemIcon_Lightning[];
extern const unsigned char GFX_ItemIcon_Divine[];
extern const unsigned char GFX_ItemIcon_Purge[];
extern const unsigned char GFX_ItemIcon_Aureola[];
extern const unsigned char GFX_ItemIcon_Flux[];
extern const unsigned char GFX_ItemIcon_Nosferatu[];
extern const unsigned char GFX_ItemIcon_Eclipse[];
extern const unsigned char GFX_ItemIcon_Apocalypse[];
extern const unsigned char GFX_ItemIcon_Heal[];
extern const unsigned char GFX_ItemIcon_Mend[];
extern const unsigned char GFX_ItemIcon_Recover[];
extern const unsigned char GFX_ItemIcon_Physic[];
extern const unsigned char GFX_ItemIcon_Fortify[];
extern const unsigned char GFX_ItemIcon_Warp[];
extern const unsigned char GFX_ItemIcon_Rescue[];
extern const unsigned char GFX_ItemIcon_Restore[];
extern const unsigned char GFX_ItemIcon_Silence[];
extern const unsigned char GFX_ItemIcon_Sleep[];
extern const unsigned char GFX_ItemIcon_TorchStaff[];
extern const unsigned char GFX_ItemIcon_Hammerne[];
extern const unsigned char GFX_ItemIcon_WatchStaff[];
extern const unsigned char GFX_ItemIcon_Berserk[];
extern const unsigned char GFX_ItemIcon_Unlock[];
extern const unsigned char GFX_ItemIcon_Barrier[];
extern const unsigned char GFX_ItemIcon_Firestone[];
extern const unsigned char GFX_ItemIcon_Divinestone[];
extern const unsigned char GFX_ItemIcon_DemonStone[];
extern const unsigned char GFX_ItemIcon_SecretBook[];
extern const unsigned char GFX_ItemIcon_GoddessIcon[];
extern const unsigned char GFX_ItemIcon_AngelicRobe[];
extern const unsigned char GFX_ItemIcon_Dragonshield[];
extern const unsigned char GFX_ItemIcon_EnergyRing[];
extern const unsigned char GFX_ItemIcon_Speedwings[];
extern const unsigned char GFX_ItemIcon_Talisman[];
extern const unsigned char GFX_ItemIcon_Boots[];
extern const unsigned char GFX_ItemIcon_BodyRing[];
extern const unsigned char GFX_ItemIcon_HeroCrest[];
extern const unsigned char GFX_ItemIcon_KnightCrest[];
extern const unsigned char GFX_ItemIcon_OrionsBolt[];
extern const unsigned char GFX_ItemIcon_ElysianWhip[];
extern const unsigned char GFX_ItemIcon_GuidingRing[];
extern const unsigned char GFX_ItemIcon_ChestKey[];
extern const unsigned char GFX_ItemIcon_DoorKey[];
extern const unsigned char GFX_ItemIcon_BridgeKey[];
extern const unsigned char GFX_ItemIcon_Lockpick[];
extern const unsigned char GFX_ItemIcon_Vulnerary[];
extern const unsigned char GFX_ItemIcon_Elixir[];
extern const unsigned char GFX_ItemIcon_PureWater[];
extern const unsigned char GFX_ItemIcon_Torch[];
extern const unsigned char GFX_ItemIcon_Antitoxin[];
extern const unsigned char GFX_ItemIcon_MemberCard[];
extern const unsigned char GFX_ItemIcon_SilverCard[];
extern const unsigned char GFX_ItemIcon_Gold[];
extern const unsigned char GFX_ItemIcon_SteelBlade[];
extern const unsigned char GFX_ItemIcon_SilverBlade[];
extern const unsigned char GFX_ItemIcon_KindSword[];
extern const unsigned char GFX_ItemIcon_KindLance[];
extern const unsigned char GFX_ItemIcon_KindAxe[];
extern const unsigned char GFX_ItemIcon_KindBow[];
extern const unsigned char GFX_ItemIcon_KindStaff[];
extern const unsigned char GFX_ItemIcon_KindAnima[];
extern const unsigned char GFX_ItemIcon_KindLight[];
extern const unsigned char GFX_ItemIcon_KindElder[];
extern const unsigned char GFX_ItemIcon_Eckesachs[];
extern const unsigned char GFX_ItemIcon_DarkBreath[];
extern const unsigned char GFX_ItemIcon_AffinityFire[];
extern const unsigned char GFX_ItemIcon_AffinityThunder[];
extern const unsigned char GFX_ItemIcon_AffinityWind[];
extern const unsigned char GFX_ItemIcon_AffinityIce[];
extern const unsigned char GFX_ItemIcon_AffinityDark[];
extern const unsigned char GFX_ItemIcon_AffinityLight[];
extern const unsigned char GFX_ItemIcon_AffinityAnima[];
extern const unsigned char GFX_ItemIcon_AidMount[];
extern const unsigned char GFX_ItemIcon_AidPegasus[];
extern const unsigned char GFX_ItemIcon_AidWyvern[];
extern const unsigned char GFX_ItemIcon_AlsSword[];
extern const unsigned char GFX_ItemIcon_GantsLance[];
extern const unsigned char GFX_ItemIcon_TinasStaff[];
extern const unsigned char GFX_ItemIcon_Wyrmslayer[];
extern const unsigned char GFX_ItemIcon_SaintsStaff[];
extern const unsigned char GFX_ItemIcon_RedGem[];
extern const unsigned char GFX_ItemIcon_BlueGem[];
extern const unsigned char GFX_ItemIcon_WhiteGem[];
extern const unsigned char GFX_ItemIcon_DelphiShield[];
extern const unsigned char GFX_ItemIcon_ShortBow[];
extern const unsigned char GFX_ItemIcon_Runesword[];
extern const unsigned char GFX_ItemIcon_Tomahawk[];
extern const unsigned char GFX_ItemIcon_Spear[];
extern const unsigned char GFX_ItemIcon_MpCost[];
extern const unsigned char GFX_ItemIcon_x92[];
extern const unsigned char GFX_ItemIcon_x93[];
extern const unsigned char GFX_ItemIcon_x94[];
extern const unsigned char GFX_ItemIcon_x95[];
extern const unsigned char GFX_ItemIcon_x96[];
extern const unsigned char GFX_ItemIcon_x97[];
extern const unsigned char GFX_ItemIcon_x98[];
extern const unsigned char GFX_ItemIcon_x99[];
extern const unsigned char GFX_ItemIcon_x9a[];
extern const unsigned char GFX_ItemIcon_x9b[];
extern const unsigned char GFX_ItemIcon_x9c[];
extern const unsigned char GFX_ItemIcon_x9d[];
extern const unsigned char GFX_ItemIcon_x9e[];
extern const unsigned char GFX_ItemIcon_x9f[];

CONTENT_DATA u8 const *const gItemIcons[] = {
	[ICON_ITEM_IRONSWORD] = GFX_ItemIcon_IronSword,
	[ICON_ITEM_IRONBLADE] = GFX_ItemIcon_IronBlade,
	[ICON_ITEM_STEELSWORD] = GFX_ItemIcon_SteelSword,
	[ICON_ITEM_SILVERSWORD] = GFX_ItemIcon_SilverSword,
	[ICON_ITEM_SLIMSWORD] = GFX_ItemIcon_SlimSword,
	[ICON_ITEM_POISONSWORD] = GFX_ItemIcon_PoisonSword,
	[ICON_ITEM_BRAVESWORD] = GFX_ItemIcon_BraveSword,
	[ICON_ITEM_LIGHTBRAND] = GFX_ItemIcon_LightBrand,
	[ICON_ITEM_DURANDAL] = GFX_ItemIcon_Durandal,
	[ICON_ITEM_ARMORSLAYER] = GFX_ItemIcon_Armorslayer,
	[ICON_ITEM_RAPIER] = GFX_ItemIcon_Rapier,
	[ICON_ITEM_KILLINGEDGE] = GFX_ItemIcon_KillingEdge,
	[ICON_ITEM_LANCEREAVER] = GFX_ItemIcon_Lancereaver,
	[ICON_ITEM_WODAO] = GFX_ItemIcon_WoDao,
	[ICON_ITEM_BINDINGBLADE] = GFX_ItemIcon_BindingBlade,
	[ICON_ITEM_IRONLANCE] = GFX_ItemIcon_IronLance,
	[ICON_ITEM_STEELLANCE] = GFX_ItemIcon_SteelLance,
	[ICON_ITEM_SILVERLANCE] = GFX_ItemIcon_SilverLance,
	[ICON_ITEM_SLIMLANCE] = GFX_ItemIcon_SlimLance,
	[ICON_ITEM_POISONLANCE] = GFX_ItemIcon_PoisonLance,
	[ICON_ITEM_BRAVELANCE] = GFX_ItemIcon_BraveLance,
	[ICON_ITEM_JAVELIN] = GFX_ItemIcon_Javelin,
	[ICON_ITEM_MALTET] = GFX_ItemIcon_Maltet,
	[ICON_ITEM_HORSESLAYER] = GFX_ItemIcon_Horseslayer,
	[ICON_ITEM_KILLERLANCE] = GFX_ItemIcon_KillerLance,
	[ICON_ITEM_AXEREAVER] = GFX_ItemIcon_Axereaver,
	[ICON_ITEM_IRONAXE] = GFX_ItemIcon_IronAxe,
	[ICON_ITEM_STEELAXE] = GFX_ItemIcon_SteelAxe,
	[ICON_ITEM_SILVERAXE] = GFX_ItemIcon_SilverAxe,
	[ICON_ITEM_POISONAXE] = GFX_ItemIcon_PoisonAxe,
	[ICON_ITEM_BRAVEAXE] = GFX_ItemIcon_BraveAxe,
	[ICON_ITEM_HANDAXE] = GFX_ItemIcon_HandAxe,
	[ICON_ITEM_ARMADS] = GFX_ItemIcon_Armads,
	[ICON_ITEM_HAMMER] = GFX_ItemIcon_Hammer,
	[ICON_ITEM_KILLERAXE] = GFX_ItemIcon_KillerAxe,
	[ICON_ITEM_SWORDREAVER] = GFX_ItemIcon_Swordreaver,
	[ICON_ITEM_DEVILAXE] = GFX_ItemIcon_DevilAxe,
	[ICON_ITEM_HALBERD] = GFX_ItemIcon_Halberd,
	[ICON_ITEM_IRONBOW] = GFX_ItemIcon_IronBow,
	[ICON_ITEM_STEELBOW] = GFX_ItemIcon_SteelBow,
	[ICON_ITEM_SILVERBOW] = GFX_ItemIcon_SilverBow,
	[ICON_ITEM_POISONBOW] = GFX_ItemIcon_PoisonBow,
	[ICON_ITEM_KILLERBOW] = GFX_ItemIcon_KillerBow,
	[ICON_ITEM_BRAVEBOW] = GFX_ItemIcon_BraveBow,
	[ICON_ITEM_LONGBOW] = GFX_ItemIcon_Longbow,
	[ICON_ITEM_MULAGIR] = GFX_ItemIcon_Mulagir,
	[ICON_ITEM_BALLISTA] = GFX_ItemIcon_Ballista,
	[ICON_ITEM_LONGBALLISTA] = GFX_ItemIcon_IronBallista,
	[ICON_ITEM_KILLERBALLISTA] = GFX_ItemIcon_KillerBallista,
	[ICON_ITEM_FIRE] = GFX_ItemIcon_Fire,
	[ICON_ITEM_THUNDER] = GFX_ItemIcon_Thunder,
	[ICON_ITEM_FIMBULVETR] = GFX_ItemIcon_Fimbulvetr,
	[ICON_ITEM_ELFIRE] = GFX_ItemIcon_Elfire,
	[ICON_ITEM_AIRCALIBUR] = GFX_ItemIcon_Aircalibur,
	[ICON_ITEM_FENRIR] = GFX_ItemIcon_Fenrir,
	[ICON_ITEM_BOLTING] = GFX_ItemIcon_Bolting,
	[ICON_ITEM_FORBLAZE] = GFX_ItemIcon_Forblaze,
	[ICON_ITEM_LIGHTNING] = GFX_ItemIcon_Lightning,
	[ICON_ITEM_DIVINE] = GFX_ItemIcon_Divine,
	[ICON_ITEM_PURGE] = GFX_ItemIcon_Purge,
	[ICON_ITEM_AUREOLA] = GFX_ItemIcon_Aureola,
	[ICON_ITEM_FLUX] = GFX_ItemIcon_Flux,
	[ICON_ITEM_NOSFERATU] = GFX_ItemIcon_Nosferatu,
	[ICON_ITEM_ECLIPSE] = GFX_ItemIcon_Eclipse,
	[ICON_ITEM_APOCALYPSE] = GFX_ItemIcon_Apocalypse,
	[ICON_ITEM_HEALSTAFF] = GFX_ItemIcon_Heal,
	[ICON_ITEM_MENDSTAFF] = GFX_ItemIcon_Mend,
	[ICON_ITEM_RECOVERSTAFF] = GFX_ItemIcon_Recover,
	[ICON_ITEM_PHYSICSTAFF] = GFX_ItemIcon_Physic,
	[ICON_ITEM_FORTIFYSTAFF] = GFX_ItemIcon_Fortify,
	[ICON_ITEM_WARPSTAFF] = GFX_ItemIcon_Warp,
	[ICON_ITEM_RESCUESTAFF] = GFX_ItemIcon_Rescue,
	[ICON_ITEM_RESTORESTAFF] = GFX_ItemIcon_Restore,
	[ICON_ITEM_SILENCESTAFF] = GFX_ItemIcon_Silence,
	[ICON_ITEM_SLEEPSTAFF] = GFX_ItemIcon_Sleep,
	[ICON_ITEM_TORCHSTAFF] = GFX_ItemIcon_TorchStaff,
	[ICON_ITEM_HAMMERNESTAFF] = GFX_ItemIcon_Hammerne,
	[ICON_ITEM_WATCHSTAFF] = GFX_ItemIcon_WatchStaff,
	[ICON_ITEM_BERSERKSTAFF] = GFX_ItemIcon_Berserk,
	[ICON_ITEM_UNLOCKSTAFF] = GFX_ItemIcon_Unlock,
	[ICON_ITEM_BARRIERSTAFF] = GFX_ItemIcon_Barrier,
	[ICON_ITEM_FIRESTONE] = GFX_ItemIcon_Firestone,
	[ICON_ITEM_DIVINESTONE] = GFX_ItemIcon_Divinestone,
	[ICON_ITEM_DEMONSTONE] = GFX_ItemIcon_DemonStone,
	[ICON_ITEM_SECRETBOOK] = GFX_ItemIcon_SecretBook,
	[ICON_ITEM_GODDESSICON] = GFX_ItemIcon_GoddessIcon,
	[ICON_ITEM_SERAPHROBE] = GFX_ItemIcon_AngelicRobe,
	[ICON_ITEM_DRACOSHIELD] = GFX_ItemIcon_Dragonshield,
	[ICON_ITEM_ENERGYRING] = GFX_ItemIcon_EnergyRing,
	[ICON_ITEM_SPEEDWING] = GFX_ItemIcon_Speedwings,
	[ICON_ITEM_TALISMAN] = GFX_ItemIcon_Talisman,
	[ICON_ITEM_BOOTS] = GFX_ItemIcon_Boots,
	[ICON_ITEM_BODYRING] = GFX_ItemIcon_BodyRing,
	[ICON_ITEM_HEROCREST] = GFX_ItemIcon_HeroCrest,
	[ICON_ITEM_KNIGHTCREST] = GFX_ItemIcon_KnightCrest,
	[ICON_ITEM_ORIONSBOLT] = GFX_ItemIcon_OrionsBolt,
	[ICON_ITEM_ELYSIANWHIP] = GFX_ItemIcon_ElysianWhip,
	[ICON_ITEM_GUIDINGRING] = GFX_ItemIcon_GuidingRing,
	[ICON_ITEM_CHESTKEY] = GFX_ItemIcon_ChestKey,
	[ICON_ITEM_DOORKEY] = GFX_ItemIcon_DoorKey,
	[ICON_ITEM_BRIDGEKEY] = GFX_ItemIcon_BridgeKey,
	[ICON_ITEM_LOCKPICK] = GFX_ItemIcon_Lockpick,
	[ICON_ITEM_VULNERARY] = GFX_ItemIcon_Vulnerary,
	[ICON_ITEM_ELIXIR] = GFX_ItemIcon_Elixir,
	[ICON_ITEM_PUREWATER] = GFX_ItemIcon_PureWater,
	[ICON_ITEM_TORCH] = GFX_ItemIcon_Torch,
	[ICON_ITEM_ANTITOXIN] = GFX_ItemIcon_Antitoxin,
	[ICON_ITEM_MEMBERCARD] = GFX_ItemIcon_MemberCard,
	[ICON_ITEM_SILVERCARD] = GFX_ItemIcon_SilverCard,
	[ICON_ITEM_GOLD] = GFX_ItemIcon_Gold,
	[ICON_ITEM_STEELBLADE] = GFX_ItemIcon_SteelBlade,
	[ICON_ITEM_SILVERBLADE] = GFX_ItemIcon_SilverBlade,
	[ICON_ITEM_KIND_BASE] = GFX_ItemIcon_KindSword,
	[ICON_ITEM_KIND_BASE + 1] = GFX_ItemIcon_KindLance,
	[ICON_ITEM_KIND_BASE + 2] = GFX_ItemIcon_KindAxe,
	[ICON_ITEM_KIND_BASE + 3] = GFX_ItemIcon_KindBow,
	[ICON_ITEM_KIND_BASE + 4] = GFX_ItemIcon_KindStaff,
	[ICON_ITEM_KIND_BASE + 5] = GFX_ItemIcon_KindAnima,
	[ICON_ITEM_KIND_BASE + 6] = GFX_ItemIcon_KindLight,
	[ICON_ITEM_KIND_BASE + 7] = GFX_ItemIcon_KindElder,
	[ICON_ITEM_ECKESACHS] = GFX_ItemIcon_Eckesachs,
	[ICON_ITEM_DARKBREATH] = GFX_ItemIcon_DarkBreath,
	[ICON_AFFINITY_BASE + 0] = GFX_ItemIcon_AffinityFire,
	[ICON_AFFINITY_BASE + 1] = GFX_ItemIcon_AffinityThunder,
	[ICON_AFFINITY_BASE + 2] = GFX_ItemIcon_AffinityWind,
	[ICON_AFFINITY_BASE + 3] = GFX_ItemIcon_AffinityIce,
	[ICON_AFFINITY_BASE + 4] = GFX_ItemIcon_AffinityDark,
	[ICON_AFFINITY_BASE + 5] = GFX_ItemIcon_AffinityLight,
	[ICON_AFFINITY_BASE + 6] = GFX_ItemIcon_AffinityAnima,
	[ICON_AID_MOUNT] = GFX_ItemIcon_AidMount,
	[ICON_AID_PEGASUS] = GFX_ItemIcon_AidPegasus,
	[ICON_AID_WYVERN] = GFX_ItemIcon_AidWyvern,
	[ICON_ITEM_ALSSWORD] = GFX_ItemIcon_AlsSword,
	[ICON_ITEM_GANTSLANCE] = GFX_ItemIcon_GantsLance,
	[ICON_ITEM_TINASSTAFF] = GFX_ItemIcon_TinasStaff,
	[ICON_ITEM_WYRMSLAYER] = GFX_ItemIcon_Wyrmslayer,
	[ICON_ITEM_SAINTSSTAFF] = GFX_ItemIcon_SaintsStaff,
	[ICON_ITEM_REDGEM] = GFX_ItemIcon_RedGem,
	[ICON_ITEM_BLUEGEM] = GFX_ItemIcon_BlueGem,
	[ICON_ITEM_WHITEGEM] = GFX_ItemIcon_WhiteGem,
	[ICON_ITEM_DELPHISHIELD] = GFX_ItemIcon_DelphiShield,
	[ICON_ITEM_SHORTBOW] = GFX_ItemIcon_ShortBow,
	[ICON_ITEM_RUNESWORD] = GFX_ItemIcon_Runesword,
	[ICON_ITEM_TOMAHAWK] = GFX_ItemIcon_Tomahawk,
	[ICON_ITEM_SPEAR] = GFX_ItemIcon_Spear,
	[ICON_ITEM_MPCOST] = GFX_ItemIcon_MpCost,
	[0x92] = GFX_ItemIcon_x92,
	[0x93] = GFX_ItemIcon_x93,
	[0x94] = GFX_ItemIcon_x94,
	[0x95] = GFX_ItemIcon_x95,
	[0x96] = GFX_ItemIcon_x96,
	[0x97] = GFX_ItemIcon_x97,
	[0x98] = GFX_ItemIcon_x98,
	[0x99] = GFX_ItemIcon_x99,
	[0x9A] = GFX_ItemIcon_x9a,
	[0x9B] = GFX_ItemIcon_x9b,
	[0x9C] = GFX_ItemIcon_x9c,
	[0x9D] = GFX_ItemIcon_x9d,
	[0x9E] = GFX_ItemIcon_x9e,
	[0x9F] = GFX_ItemIcon_x9f,
};
