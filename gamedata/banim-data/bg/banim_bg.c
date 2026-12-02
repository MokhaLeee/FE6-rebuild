#include "prelude.h"
#include "banim.h"

#if 0
CONTENT_DATA struct BanimBgConf gBattleBGDataTable[] = {
	{ Img_BanimBg1, Tsa_BanimBg1, Pal_BanimBg1 },
	{ Img_BanimBg2, Tsa_BanimBg2, Pal_BanimBg2 },
	{ Img_BanimBg3, Tsa_BanimBg3, Pal_BanimBg3 },
	{ Img_BanimBg4, Tsa_BanimBg4, Pal_BanimBg4 },
	{ Img_BanimBg5, Tsa_BanimBg5, Pal_BanimBg5 },
	{ Img_BanimBg6, Tsa_BanimBg6, Pal_BanimBg6 },
	{ Img_BanimBg7, Tsa_BanimBg7, Pal_BanimBg7 },
	{ Img_BanimBg8, Tsa_BanimBg8, Pal_BanimBg8 },
	{ Img_BanimBg9, Tsa_BanimBg9, Pal_BanimBg9 },
	{ Img_BanimBg10, Tsa_BanimBg10, Pal_BanimBg10 },
	{ Img_BanimBg11, Tsa_BanimBg11, Pal_BanimBg11 },
	{ Img_BanimBg12, Tsa_BanimBg12, Pal_BanimBg12 },
	{ Img_BanimBg13, Tsa_BanimBg13, Pal_BanimBg13 },
	{ Img_BanimBg14, Tsa_BanimBg14, Pal_BanimBg14 },
	{ Img_BanimBg15, Tsa_BanimBg15, Pal_BanimBg15 },
	{ Img_BanimBg16, Tsa_BanimBg16, Pal_BanimBg16 },
	{ Img_BanimBg17, Tsa_BanimBg17, Pal_BanimBg17 },
	{ Img_BanimBg18, Tsa_BanimBg18, Pal_BanimBg18 },
	{ Img_BanimBg19, Tsa_BanimBg19, Pal_BanimBg19 },
	{ Img_BanimBg20, Tsa_BanimBg20, Pal_BanimBg20 },
	{ Img_BanimBg21, Tsa_BanimBg21, Pal_BanimBg21 },
	{ Img_BanimBg22, Tsa_BanimBg22, Pal_BanimBg22 },
	{ Img_BanimBg23, Tsa_BanimBg23, Pal_BanimBg23 },
	{ Img_BanimBg24, Tsa_BanimBg24, Pal_BanimBg24 },
	{ Img_BanimBg25, Tsa_BanimBg25, Pal_BanimBg25 },
	{ Img_BanimBg26, Tsa_BanimBg26, Pal_BanimBg26 },
	{ Img_BanimBg27, Tsa_BanimBg27, Pal_BanimBg27 },
};
#endif

/*
 * One entry per background, indexed by gBanimBG - 1: the LZ77 chr image,
 * the LZ77 tilemap and the LZ77 palette, in the order PutBanimBG() loads
 * them.  The blobs are cut straight out of the base ROM by banim_bg_img.s.
 */
CONTENT_DATA struct BanimBgConf gBattleBGDataTable[] = {
	{ Img_BanimBgTown, Tsa_BanimBgVillage, Pal_BanimBgVillage },
	{ Img_BanimBgTown, Tsa_BanimBgIndoor, Pal_BanimBgIndoor },
	{ Img_BanimBgOutdoor, Tsa_BanimBgPlains, Pal_BanimBgPlains },
	{ Img_BanimBgOutdoor, Tsa_BanimBgRiver, Pal_BanimBgRiver },
	{ Img_BanimBgOutdoor, Tsa_BanimBgLake, Pal_BanimBgLake },
	{ Img_BanimBgOutdoor, Tsa_BanimBgMountain, Pal_BanimBgMountain },
	{ Img_BanimBgDungeon, Tsa_BanimBgSand, Pal_BanimBgSand },
	{ Img_BanimBgDungeon, Tsa_BanimBgDefault, Pal_BanimBgDefault },
	{ Img_BanimBgOutdoor, Tsa_BanimBgPeak, Pal_BanimBgPeak },
	{ Img_BanimBgDungeon, Tsa_BanimBgDefault2, Pal_BanimBgDefault2 },
	{ Img_BanimBgTown, Tsa_BanimBgGate, Pal_BanimBgGate },
	{ Img_BanimBgTown, Tsa_BanimBgForest, Pal_BanimBgForest },
	{ Img_BanimBgOutdoor, Tsa_BanimBgSea, Pal_BanimBgSea },
	{ Img_BanimBgTown, Tsa_BanimBgThrone, Pal_BanimBgThrone },
	{ Img_BanimBgDungeon, Tsa_BanimBgFloor, Pal_BanimBgFloor },
	{ Img_BanimBgDungeon, Tsa_BanimBgDefault3, Pal_BanimBgDefault3 },
	{ Img_BanimBgTown, Tsa_BanimBgVillage, Pal_BanimBgVillage2 },
	{ Img_BanimBgOutdoor, Tsa_BanimBgPlains, Pal_BanimBgPlains2 },
	{ Img_BanimBgOutdoor, Tsa_BanimBgRiver, Pal_BanimBgRiver2 },
	{ Img_BanimBgOutdoor, Tsa_BanimBgLake, Pal_BanimBgGlacier },
	{ Img_BanimBgOutdoor, Tsa_BanimBgMountain, Pal_BanimBgMountain2 },
	{ Img_BanimBgOutdoor, Tsa_BanimBgPeak, Pal_BanimBgPeak2 },
	{ Img_BanimBgTown, Tsa_BanimBgGate, Pal_BanimBgGate2 },
	{ Img_BanimBgTown, Tsa_BanimBgForest, Pal_BanimBgForest2 },
	{ Img_BanimBgTown, Tsa_BanimBgIndoor, Pal_BanimBgIndoor2 },
	{ Img_BanimBgTown, Tsa_BanimBgThrone, Pal_BanimBgThrone2 },
	{ Img_BanimBgTown, Tsa_BanimBgForest, Pal_BanimBgThicket },
};
