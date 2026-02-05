#include "stdafx.h"
#include "char.h"
#include "guild.h"

TJobInitialPoints JobInitialPoints[JOB_MAX_NUM] = 
/*
   {
   int st, ht, dx, iq;
   int max_hp, max_sp;
   int hp_per_ht, sp_per_iq;
   int hp_per_lv_begin, hp_per_lv_end;
   int sp_per_lv_begin, sp_per_lv_end;
   int max_stamina;
   int stamina_per_con;
   int stamina_per_lv_begin, stamina_per_lv_end;
   }
 */
{
	// str con dex int ???HP ???SP  CON/HP INT/SP  HP????/lv   MP????/lv  ???stam  stam/con stam/lv
	{   6,  4,  3,  3,  600,   200,     40,    20,    36, 44,     18, 22,     800,      5,      1, 3  }, // JOB_WARRIOR  16
	{   4,  3,  6,  3,  650,   200,     40,    20,    36, 44,     18, 22,     800,      5,      1, 3  }, // JOB_ASSASSIN 16
	{   5,  3,  3,  5,  650,   200,     40,    20,    36, 44,     18, 22,     800,      5,      1, 3  }, // JOB_SURA	 16
	{   3,  4,  3,  6,  700,   200,     40,    20,    36, 44,     18, 22,     800,      5,      1, 3  }  // JOB_SHAMANa  16
};

const TMobRankStat MobRankStats[MOB_RANK_MAX_NUM] =
/*
   {
   int         iGoldPercent;
   }
 */
{
	{  20,  }, // MOB_RANK_PAWN, 
	{  20,  }, // MOB_RANK_S_PAWN, 
	{  25,  }, // MOB_RANK_KNIGHT, 
	{  30,  }, // MOB_RANK_S_KNIGHT, 
	{  50,  }, // MOB_RANK_BOSS, 
	{ 100,  }  // MOB_RANK_KING,
};

TBattleTypeStat BattleTypeStats[BATTLE_TYPE_MAX_NUM] =
/*
   {
   int         AttGradeBias;
   int         DefGradeBias;
   int         MagicAttGradeBias;
   int         MagicDefGradeBias;
   }
 */
{
	{	  0,	  0,	  0,	-10	}, // BATTLE_TYPE_MELEE, 
	{	 10,	-20,	-10,	-15	}, // BATTLE_TYPE_RANGE,
	{	 -5,	 -5,	 10,	 10	}, // BATTLE_TYPE_MAGIC,  
	{	  0,	  0,	  0,	  0	}, // BATTLE_TYPE_SPECIAL,
	{	 10,	-10,	  0,	-15	}, // BATTLE_TYPE_POWER,  
	{	-10,	 10,	-10,	  0	}, // BATTLE_TYPE_TANKER,
	{	 20,	-20,	  0,	-10	}, // BATTLE_TYPE_SUPER_POWER,
	{	-20,	 20,	-10,	  0	}, // BATTLE_TYPE_SUPER_TANKER,
};

const DWORD * exp_table = NULL;

const DWORD * exppet_table = NULL;

const DWORD Pet_Skill_Table[18][23] =
		{
				//Level Like Index ->> Bonus Value --> typeSkill --> CoolDown -->> Percentage
				{ 78, 0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 11, 12 },
				{ 80, 0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 11, 12 },
				{ 79, 0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 11, 12 },
				{ 81, 0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 11, 12 },
				{ 93, 0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 11, 12 }, //5
				{ 53, 0, 0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 10 },
				{ 97, 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6, 7, 7, 8, 8, 9, 10, 10, 11, 11, 12 },
				{ 9, 0, 0, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 14, 14, 15, 15, 16, 16, 17, 17, 17 },
				{ 16, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 8, 9, 9 },
				{ 1, 1, 480, 17, 68, 153, 272, 425, 612, 833, 1088, 1377, 1700, 2057, 2448, 2873, 3332, 3825, 4352, 4913, 5508, 6137, 6800 }, //10
				{ 23, 0, 0, 1, 1, 1, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5 },
				{ 24, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 6, 6, 6 },
				{ 27, 0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 10, 10, 11, 11 },
				{ 28, 0, 0, 1, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7 },
				{ 44, 0, 0, 5, 10, 15, 20, 25, 31, 36, 41, 46, 51, 56, 61, 67, 72, 77, 82, 87, 92, 97, 103 }, //15
				{ 52, 0, 0, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 6, 6, 6, 6 },
				{ 11, 1, 600, 2, 4, 6, 7, 8, 9, 11, 12, 13, 15, 16, 17, 18, 20, 21, 22, 23, 25, 26, 27 },
				{ 6, 1, 480, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }
		};

const DWORD Pet_SKill_TablePerc[3][20] =
		{
				{ 2, 5, 8, 11, 13, 16, 19, 22, 24, 27, 30, 33, 35, 38, 41, 44, 46, 49, 52, 55 },
				{ 2, 5, 7, 10, 12, 15, 17, 20, 23, 25, 27, 30, 32, 35, 37, 40, 42, 45, 47, 50 },
				{ 2, 5, 8, 11, 13, 16, 19, 22, 25, 27, 30, 33, 36, 38, 41, 44, 47, 50, 52, 55 }
		};

DWORD exppet_table_common[PET_MAX_LEVEL + 1] =
		{
				0,135,360,675,1125,1935,3240,4950,7650,10800,14850,19350,26100,34200,45000,58500,76050,98550,127350,164250,212400,274500,317250,365850,421650,484650,556650,638100,730800,835650,954900,1089450,1242450,1415250,1611000,1832850,2084400,2337300,2572650,2818800,3076650,
				3420000,3723300,4045500,4388850,4752000,5134500,5544000,5971500,6428000,6903000,7591500,8532000,8991000,9639000,10318500,11038500,11790000,12582000,13410000,14751000,16227000,17851500,19638000,21600000,23760000,26136000,28750500,31626000,34789500,38268000,42093000,46305000,50940000,54450000,61650000,67815000,74565000,106645500,117292500,129051000,
				141921000,156136500,171756000,188896500,207792000,228618000,251433000,276588000,304258500,334408500,468549900,515404890,566945380,623640000,686004000,754604300,830064730,913071200,922500000,967500000,994500000,1012500000,1026000000,1039500000,1057500000,
		};

#ifdef __DUNGEON_INFO__
const std::map<DWORD, std::pair<std::pair<BYTE, BYTE>, std::string>> m_mapDungeonList = {
	//bossIdx, {{minLvl, maxLvl}, questName},
	{4624, {{30, 106}, "wukong"}},
	{15033, {{35, 106}, "nephrite_cave"}},
	{1093, {{40, 106}, "deviltower_zone"}},
	{4559, {{45, 106}, "atlantis_ruins"}},
	{15020, {{50, 106}, "crystal_dungeon"}},
	{2092, {{60, 106}, "baronne"}},
	{4625, {{60, 106}, "wukong"}},
	{2598, {{75, 106}, "devilcatacomb_zone"}},
	{4815, {{75, 106}, "viking_dungeon"}},
	{2493, {{75, 106}, "dragon_lair"}},
	{4786, {{90, 106}, "egypt_altar"}},
	{4626, {{90, 106}, "wukong"}},
	{6091, {{95, 116}, "purgatoires"}},
	{6191, {{95, 116}, "snow_dungeon"}},
	{6192, {{95, 121}, "erebus_dungeon"}},
	// {6001, {{100, 121}, "hydra"}},
	// {2692, {{100, 121}, "meley"}},
};
#endif

const DWORD exp_table_euckr[PLAYER_EXP_TABLE_MAX + 1] =	
{
	0,			// 0

	100,
	150,
	260,
	380,
	600,

	1300,
	3300,
	5700,
	8700,
	12800,		// 10
	18000,
	25000,
	36000,
	52000,
	73000,
	100000,
	125000,
	160000,
	220000,
	280000,		// 20
	370000,
	540000,
	670000,
	880000,
	1000000,

	1237000,
	1418000,
	1624000,
	1857000,
	2122000,	// 30
	2421000,
	2761000,
	3145000,
	3580000,
	4073000,
	4632000,
	5194000,
	5717000,
	6264000,
	6837000,	// 40
	7600000,
	8274000,
	8990000,
	9753000,
	10560000,
	11410000,
	12320000,
	13270000,
	14280000,
	15340000,	// 50
	16870000,
	18960000,
	19980000,
	21420000,
	22930000,
	24530000,
	26200000,
	27960000,
	29800000,
	32780000,	// 60
	36060000,
	39670000,
	43640000,
	48000000,
	52800000,
	58080000,
	63890000,
	70280000,
	77310000,
	85040000, 	// 70
	93540000,
	102900000,
	113200000,
	124500000,
	137000000,
	150700000,
	165700000,
	236990000,
	260650000,
	286780000,	// 80
	315380000,
	346970000,
	381680000,
	419770000,
	461760000,
	508040000,
	558740000,
	614640000,
	676130000,
	743730000,	// 90
	1041222000,
	1145344200,
	1259878620,
	1385866482,
	1524453130,
	1676898443,
	1844588288,
	2029047116,
	2100000000,	//	99		99?????? ?? ??????g (100?????? ??? ????)
	2100000000,	//	100
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,	//	105
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,	//	110
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,	//	115
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,		
	2100000000,	//	120
};

const DWORD exp_table_common[PLAYER_EXP_TABLE_MAX + 1] =
{
	0,	//	0
	300,		
	800,		
	1500,		
	2500,		
	4300,		
	7200,		
	11000,		
	17000,		
	24000,		
	33000,	//	10
	43000,		
	58000,		
	76000,		
	100000,		
	130000,		
	169000,		
	219000,		
	283000,		
	365000,		
	472000,	//	20
	610000,		
	705000,		
	813000,		
	937000,		
	1077000,		
	1237000,		
	1418000,		
	1624000,		
	1857000,		
	2122000,	//	30
	2421000,		
	2761000,		
	3145000,		
	3580000,		
	4073000,		
	4632000,		
	5194000,		
	5717000,		
	6264000,		
	6837000,	//	40
	7600000,		
	8274000,		
	8990000,		
	9753000,		
	10560000,		
	11410000,		
	12320000,		
	13270000,		
	14280000,		
	15340000,	//	50
	16870000,		
	18960000,		
	19980000,		
	21420000,		
	22930000,		
	24530000,		
	26200000,		
	27960000,		
	29800000,		
	32780000,	//	60
	36060000,		
	39670000,		
	43640000,		
	48000000,		
	52800000,		
	58080000,		
	63890000,		
	70280000,		
	77310000,		
	85040000,	//	70
	93540000,		
	102900000,		
	113200000,		
	124500000,		
	137000000,		
	150700000,		
	165700000,		
	236990000,		
	260650000,		
	286780000,	//	80
	315380000,		
	346970000,		
	381680000,		
	419770000,		
	461760000,		
	508040000,		
	558740000,		
	614640000,		
	676130000,		
	743730000,	//	90
	1041222000,		
	1145344200,		
	1259878620,		
	1385866482,		
	1524453130,		
	1676898443,		
	1844588288,		
	2029047116,		
	2029047116,	//	99???? ?? ?? ??????g (100?????? ??? ????)
	2029047116,	//	100
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	105
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	110
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	115
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	120
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	125
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	130
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	135
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	140
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	145
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	150
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	155
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	160
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	165
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	170
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	175
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	180
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	185
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	190
	2029047116,		
	2029047116,		
	2029047116,	
	2029047116,	
	2029047116,	//	195
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,		
	2029047116,	//	200
};

const DWORD exp_table_newcibn[PLAYER_EXP_TABLE_MAX + 1 ] =
{
	300,	// 0
	800,	// 1
	1500,
	2500,
	4300,
	7200,
	11400,
	17000,
	24000,
	33000,
	46000,	// 10
	62000,
	83000,
	111000,
	149000,
	200000,
	268000,
	360000,
	482000,
	647000,
	868000,	// 20
	996000,
	1143000,
	1312000, 
	1506000,
	1729000,
	1984000,
	2277000,
	2614000,
	3000000,
	3443000,	// 30
	3952000,
	4536000,
	5206000,
	5975000,
	6858000,
	7730000,
	8504000,
	9307000,
	10140000,
	11330000,	// 40
	12320000,
	13370000,
	14490000,
	15670000,
	16920000,
	18240000,
	19630000,
	21090000,
	22630000,
	24670000,	// 50
	26890000,
	29310000,
	31950000,
	34820000,
	37960000,
	41370000,
	45100000,
	49160000,
	53580000,
	58400000,	// 60
	63660000,
	69390000,
	75630000,
	82440000,
	89860000,
	97950000,
	106760000,
	136370000,
	151800000,
	168300000,	// 70
	250000000,
	340000000,
	450000000,
	570000000,
	690000000,
	810000000,
	912600000,
	1004000000,
	1094000000,
	1182000000,	// 80
	1269000000,
	1354000000,
	1438000000,
	1521000000,
	1603000000,
	1684000000,
	1764000000,
	1844000000,
	1922000000,
	2000000000,	// 90
	2000000000,
	2000000000,
	2000000000,
	2000000000,
	2000000000,
	2000000000,
	2000000000,
	2000000000,
	2000000000,	//	99		99?????? ?? ??????g (100?????? ??? ????).. ???? CIBN?? ???? ????? ??? ?? ???? ?u? ??????? ???? ??? ?????? ??? ???? ????
	2000000000,	//	100
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,	//	105
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,	//	110
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,	//	115
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,		
	2000000000,	//	120
};

const int * aiPercentByDeltaLev = NULL;
const int * aiPercentByDeltaLevForBoss = NULL;

// ???? ?????? ????????? ???? ??? ????? ?????
// MIN(MAX_EXP_DELTA_OF_LEV - 1, (???? + 15) - ????))
const int aiPercentByDeltaLevForBoss_euckr[MAX_EXP_DELTA_OF_LEV] =
{
	1,      // -15  0
	3,          // -14  1
	5,          // -13  2
	7,          // -12  3
	15,         // -11  4
	30,         // -10  5
	60,         // -9   6
	90,         // -8   7
	91,         // -7   8
	92,         // -6   9
	93,         // -5   10
	94,         // -4   11
	95,         // -3   12
	97,         // -2   13
	99,         // -1   14
	100,        // 0    15
	105,        // 1    16
	110,        // 2    17
	115,        // 3    18
	120,        // 4    19
	125,        // 5    20
	130,        // 6    21
	135,        // 7    22
	140,        // 8    23
	145,        // 9    24
	150,        // 10   25
	155,        // 11   26
	160,        // 12   27
	165,        // 13   28
	170,        // 14   29
	180         // 15   30
};



const int aiPercentByDeltaLev_euckr[MAX_EXP_DELTA_OF_LEV] =
{
	0,  //  -15 0
    100,  //  -14 1
    100, //  -13 2
    100, //  -12 3
    100, //  -11 4
    100, //  -10 5
    100, //  -9  6
    100, //  -8  7
    100, //  -7  8
    100, //  -6  9
    100, //  -5  10
    100, //  -4  11
    100, //  -3  12
    100, //  -2  13
    100,    //  -1  14
    100,    //  0   15
    105,    //  1   16
    100,    //  2   17
    100,    //  3   18
    100,    //  4   19
    100,    //  5   20
    100,    //  6   21
    100,    //  7   22
    100,    //  8   23
    100,    //  9   24
    100,    //  10  25
    100,    //  11  26
    100,    //  12  27
    100,    //  13  28
    100,    //  14  29
    100,    //  15  30
};

const DWORD party_exp_distribute_table[PLAYER_MAX_LEVEL_CONST + 1] = 
{
	0,
	10,		10,		10,		10,		15,		15,		20,		25,		30,		40,		// 1 - 10
	50,		60,		80,		100,	120,	140,	160,	184,	210,	240,	// 11 - 20
	270,	300,	330,	360,	390,	420,	450,	480,	510,	550,	// 21 - 30
	600,	640,	700,	760,	820,	880,	940,	1000,	1100,	1180,	// 31 - 40
	1260,	1320,	1380,	1440,	1500,	1560,	1620,	1680,	1740,	1800,	// 41 - 50
	1860,	1920,	2000,	2100,	2200,	2300,	2450,	2600,	2750,	2900,	// 51 - 60
	3050,	3200,	3350,	3500,	3650,	3800,	3950,	4100,	4250,	4400,	// 61 - 70
	4600,	4800,	5000,	5200,	5400,	5600,	5800,	6000,	6200,	6400,	// 71 - 80
	6600,	6900,	7100,	7300,	7600,	7800,	8000,	8300,	8500,	8800,	// 81 - 90
	9000,	9000,	9000,	9000,	9000,	9000,	9000,	9000,	9000,	9000,	// 91 - 100
	10000,	10000,	10000,	10000,	10000,	10000,	10000,	10000,	10000,	10000,	// 101 - 110
	12000,	12000,	12000,	12000,	12000,	12000,	12000,	12000,	12000,	12000,	// 111 - 120
};

Coord aArroundCoords[ARROUND_COORD_MAX_NUM] = 
{
	{	     0,	      0	    },
	{        0,      50     },
	{       35,     35      },
	{       50,     -0      },
	{       35,     -35     },
	{       0,      -50     },
	{       -35,    -35     },
	{       -50,    0       },
	{       -35,    35      },
	{       0,      100     },
	{       71,     71      },
	{       100,    -0      },
	{       71,     -71     },
	{       0,      -100    },
	{       -71,    -71     },
	{       -100,   0       },
	{       -71,    71      },
	{       0,      150     },
	{       106,    106     },
	{       150,    -0      },
	{       106,    -106    },
	{       0,      -150    },
	{       -106,   -106    },
	{       -150,   0       },
	{       -106,   106     },
	{       0,      200     },
	{       141,    141     },
	{       200,    -0      },
	{       141,    -141    },
	{       0,      -200    },
	{       -141,   -141    },
	{       -200,   0       },
	{       -141,   141     },
	{       0,      250     },
	{       177,    177     },
	{       250,    -0      },
	{       177,    -177    },
	{       0,      -250    },
	{       -177,   -177    },
	{       -250,   0       },
	{       -177,   177     },
	{       0,      300     },
	{       212,    212     },
	{       300,    -0      },
	{       212,    -212    },
	{       0,      -300    },
	{       -212,   -212    },
	{       -300,   0       },
	{       -212,   212     },
	{       0,      350     },
	{       247,    247     },
	{       350,    -0      },
	{       247,    -247    },
	{       0,      -350    },
	{       -247,   -247    },
	{       -350,   0       },
	{       -247,   247     },
	{       0,      400     },
	{       283,    283     },
	{       400,    -0      },
	{       283,    -283    },
	{       0,      -400    },
	{       -283,   -283    },
	{       -400,   0       },
	{       -283,   283     },
	{       0,      450     },
	{       318,    318     },
	{       450,    -0      },
	{       318,    -318    },
	{       0,      -450    },
	{       -318,   -318    },
	{       -450,   0       },
	{       -318,   318     },
	{       0,      500     },
	{       354,    354     },
	{       500,    -0      },
	{       354,    -354    },
	{       0,      -500    },
	{       -354,   -354    },
	{       -500,   0       },
	{       -354,   354     },
	{       0,      550     },
	{       389,    389     },
	{       550,    -0      },
	{       389,    -389    },
	{       0,      -550    },
	{       -389,   -389    },
	{       -550,   0       },
	{       -389,   389     },
	{       0,      600     },
	{       424,    424     },
	{       600,    -0      },
	{       424,    -424    },
	{       0,      -600    },
	{       -424,   -424    },
	{       -600,   0       },
	{       -424,   424     },
	{       0,      650     },
	{       460,    460     },
	{       650,    -0      },
	{       460,    -460    },
	{       0,      -650    },
	{       -460,   -460    },
	{       -650,   0       },
	{       -460,   460     },
	{       0,      700     },
	{       495,    495     },
	{       700,    -0      },
	{       495,    -495    },
	{       0,      -700    },
	{       -495,   -495    },
	{       -700,   0       },
	{       -495,   495     },
	{       0,      750     },
	{       530,    530     },
	{       750,    -0      },
	{       530,    -530    },
	{       0,      -750    },
	{       -530,   -530    },
	{       -750,   0       },
	{       -530,   530     },
	{       0,      800     },
	{       566,    566     },
	{       800,    -0      },
	{       566,    -566    },
	{       0,      -800    },
	{       -566,   -566    },
	{       -800,   0       },
	{       -566,   566     },
	{       0,      850     },
	{       601,    601     },
	{       850,    -0      },
	{       601,    -601    },
	{       0,      -850    },
	{       -601,   -601    },
	{       -850,   0       },
	{       -601,   601     },
	{       0,      900     },
	{       636,    636     },
	{       900,    -0      },
	{       636,    -636    },
	{       0,      -900    },
	{       -636,   -636    },
	{       -900,   0       },
	{       -636,   636     },
	{       0,      950     },
	{       672,    672     },
	{       950,    -0      },
	{       672,    -672    },
	{       0,      -950    },
	{       -672,   -672    },
	{       -950,   0       },
	{       -672,   672     },
	{       0,      1000    },
	{       707,    707     },
	{       1000,   -0      },
	{       707,    -707    },
	{       0,      -1000   },
	{       -707,   -707    },
	{       -1000,  0       },
	{       -707,   707     },
};

const DWORD guild_exp_table[GUILD_MAX_LEVEL+1] =
{
	0,
	15000UL,
	45000UL,
	90000UL,
	160000UL,
	235000UL,
	325000UL,
	430000UL,
	550000UL,
	685000UL,
	835000UL,
	1000000UL,
	1500000UL,
	2100000UL,
	2800000UL,
	3600000UL,
	4500000UL,
	6500000UL,
	8000000UL,
	10000000UL,
	42000000UL
};

// INTERNATIONAL_VERSION ??????g
const DWORD guild_exp_table2[GUILD_MAX_LEVEL+1] =
{
	0,	
	6000UL,
	18000UL,
	36000UL,
	64000UL,
	94000UL,
	130000UL,
	172000UL,
	220000UL,
	274000UL,
	334000UL,
	400000UL,
	600000UL,
	840000UL,
	1120000UL,
	1440000UL,
	1800000UL,
	2600000UL,
	3200000UL,
	4000000UL,
	16800000UL
};
// END_OF_INTERNATIONAL_VERSION ??????g

const int aiMobEnchantApplyIdx[MOB_ENCHANTS_MAX_NUM] =
{
	APPLY_CURSE_PCT,
	APPLY_SLOW_PCT,
	APPLY_POISON_PCT,
	APPLY_STUN_PCT,
	APPLY_CRITICAL_PCT,
	APPLY_PENETRATE_PCT,
};

const int aiMobResistsApplyIdx[MOB_RESISTS_MAX_NUM] =
{
	APPLY_NONE,
	APPLY_RESIST_SWORD,
	APPLY_RESIST_TWOHAND,
	APPLY_RESIST_DAGGER,
	APPLY_RESIST_BELL,
	APPLY_RESIST_FAN,
	APPLY_RESIST_BOW,
	APPLY_NONE,
	APPLY_RESIST_FIRE,
	APPLY_RESIST_ELEC,
	APPLY_RESIST_MAGIC,
	APPLY_RESIST_WIND,
	APPLY_POISON_REDUCE,
	APPLY_NONE,
	APPLY_NONE,
	APPLY_RESIST_ICE,
	APPLY_RESIST_EARTH,
};

const int aiSocketPercentByQty[5][4] =
{
	{  0,  0,  0,  0 },
	{  3,  0,  0,  0 },
	{ 10,  1,  0,  0 },
	{ 15, 10,  1,  0 },
	{ 20, 15, 10,  1 }
};

const int aiWeaponSocketQty[WEAPON_NUM_TYPES] =
{
	3, // WEAPON_SWORD,
	3, // WEAPON_DAGGER,
	3, // WEAPON_BOW,
	3, // WEAPON_TWO_HANDED,
	3, // WEAPON_BELL,
	3, // WEAPON_FAN,
	0, // WEAPON_ARROW,
	0, // WEAPON_MOUNT_SPEAR
};

const int aiArmorSocketQty[ARMOR_NUM_TYPES] =
{
	3, // ARMOR_BODY,
	1, // ARMOR_HEAD,
	1, // ARMOR_SHIELD,
	0, // ARMOR_WRIST,
	0, // ARMOR_FOOTS,
	0  // ARMOR_ACCESSORY
};

TItemAttrMap g_map_itemAttr;
TItemAttrMap g_map_itemRare;
TItemAttrMap g_map_itemCostume;

const TApplyInfo aApplyInfo[MAX_APPLY_NUM] =
/*
{
   DWORD dwPointType;
}
 */
{
	// Point Type
	{ POINT_NONE,			},   // APPLY_NONE,		0
	{ POINT_MAX_HP,		        },   // APPLY_MAX_HP,		1
	{ POINT_MAX_SP,		        },   // APPLY_MAX_SP,		2
	{ POINT_HT,			        },   // APPLY_CON,		3
	{ POINT_IQ,			        },   // APPLY_INT,		4
	{ POINT_ST,			        },   // APPLY_STR,		5
	{ POINT_DX,			        },   // APPLY_DEX,		6
	{ POINT_ATT_SPEED,		        },   // APPLY_ATT_SPEED,	7
	{ POINT_MOV_SPEED,		        },   // APPLY_MOV_SPEED,	8
	{ POINT_CASTING_SPEED,	        },   // APPLY_CAST_SPEED,	9
	{ POINT_HP_REGEN,			},   // APPLY_HP_REGEN,		10
	{ POINT_SP_REGEN,			},   // APPLY_SP_REGEN,		11
	{ POINT_POISON_PCT,		        },   // APPLY_POISON_PCT,	12
	{ POINT_STUN_PCT,		        },   // APPLY_STUN_PCT,		13
	{ POINT_SLOW_PCT,		        },   // APPLY_SLOW_PCT,		14
	{ POINT_CRITICAL_PCT,		},   // APPLY_CRITICAL_PCT,	15
	{ POINT_PENETRATE_PCT,	        },   // APPLY_PENETRATE_PCT,	16
	{ POINT_ATTBONUS_HUMAN,	        },   // APPLY_ATTBONUS_HUMAN,	17
	{ POINT_ATTBONUS_ANIMAL,	        },   // APPLY_ATTBONUS_ANIMAL,	18
	{ POINT_ATTBONUS_ORC,		},   // APPLY_ATTBONUS_ORC,	19
	{ POINT_ATTBONUS_MILGYO,	        },   // APPLY_ATTBONUS_MILGYO,	20
	{ POINT_ATTBONUS_UNDEAD,	        },   // APPLY_ATTBONUS_UNDEAD,	21
	{ POINT_ATTBONUS_DEVIL,	        },   // APPLY_ATTBONUS_DEVIL,	22
	{ POINT_STEAL_HP,		        },   // APPLY_STEAL_HP,		23
	{ POINT_STEAL_SP,		        },   // APPLY_STEAL_SP,		24
	{ POINT_MANA_BURN_PCT,	        },   // APPLY_MANA_BURN_PCT,	25
	{ POINT_DAMAGE_SP_RECOVER,	        },   // APPLY_DAMAGE_SP_RECOVER,26
	{ POINT_BLOCK,		        },   // APPLY_BLOCK,		27
	{ POINT_DODGE,		        },   // APPLY_DODGE,		28
	{ POINT_RESIST_SWORD,		},   // APPLY_RESIST_SWORD,	29
	{ POINT_RESIST_TWOHAND,	        },   // APPLY_RESIST_TWOHAND,	30
	{ POINT_RESIST_DAGGER,	        },   // APPLY_RESIST_DAGGER,	31
	{ POINT_RESIST_BELL,		},   // APPLY_RESIST_BELL,	32
	{ POINT_RESIST_FAN,		        },   // APPLY_RESIST_FAN,	33
	{ POINT_RESIST_BOW,		        },   // APPLY_RESIST_BOW,	34
	{ POINT_RESIST_FIRE,		},   // APPLY_RESIST_FIRE,	35
	{ POINT_RESIST_ELEC,		},   // APPLY_RESIST_ELEC,	36
	{ POINT_RESIST_MAGIC,		},   // APPLY_RESIST_MAGIC,	37
	{ POINT_RESIST_WIND,		},   // APPLY_RESIST_WIND,	38
	{ POINT_REFLECT_MELEE,	        },   // APPLY_REFLECT_MELEE,	39
	{ POINT_REFLECT_CURSE,	        },   // APPLY_REFLECT_CURSE,	40
	{ POINT_POISON_REDUCE,	        },   // APPLY_POISON_REDUCE,	41
	{ POINT_KILL_SP_RECOVER,	        },   // APPLY_KILL_SP_RECOVER,	42
	{ POINT_EXP_DOUBLE_BONUS,	        },   // APPLY_EXP_DOUBLE_BONUS,	43
	{ POINT_GOLD_DOUBLE_BONUS,	        },   // APPLY_GOLD_DOUBLE_BONUS,44
	{ POINT_ITEM_DROP_BONUS,	        },   // APPLY_ITEM_DROP_BONUS,	45
	{ POINT_POTION_BONUS,		},   // APPLY_POTION_BONUS,	46
	{ POINT_KILL_HP_RECOVERY,	        },   // APPLY_KILL_HP_RECOVER,	47
	{ POINT_IMMUNE_STUN,		},   // APPLY_IMMUNE_STUN,	48
	{ POINT_IMMUNE_SLOW,		},   // APPLY_IMMUNE_SLOW,	49
	{ POINT_IMMUNE_FALL,		},   // APPLY_IMMUNE_FALL,	50
	{ POINT_NONE,			},   // APPLY_SKILL,		51
	{ POINT_BOW_DISTANCE,		},   // APPLY_BOW_DISTANCE,	52
	{ POINT_ATT_GRADE_BONUS,	        },   // APPLY_ATT_GRADE,	53
	{ POINT_DEF_GRADE_BONUS,	        },   // APPLY_DEF_GRADE,	54
	{ POINT_MAGIC_ATT_GRADE_BONUS,      },   // APPLY_MAGIC_ATT_GRADE,	55
	{ POINT_MAGIC_DEF_GRADE_BONUS,      },   // APPLY_MAGIC_DEF_GRADE,	56
	{ POINT_CURSE_PCT,			},   // APPLY_CURSE_PCT,	57
	{ POINT_MAX_STAMINA			},   // APPLY_MAX_STAMINA	58
	{ POINT_ATTBONUS_WARRIOR		},   // APPLY_ATTBONUS_WARRIOR  59
	{ POINT_ATTBONUS_ASSASSIN		},   // APPLY_ATTBONUS_ASSASSIN 60
	{ POINT_ATTBONUS_SURA		},   // APPLY_ATTBONUS_SURA     61
	{ POINT_ATTBONUS_SHAMAN		},   // APPLY_ATTBONUS_SHAMAN   62
	{ POINT_ATTBONUS_MONSTER		},   //	APPLY_ATTBONUS_MONSTER  63
	{ POINT_ATT_BONUS		},   // 64 // APPLY_MALL_ATTBONUS
	{ POINT_MALL_DEFBONUS		},   // 65
	{ POINT_MALL_EXPBONUS		},   // 66 APPLY_MALL_EXPBONUS
	{ POINT_MALL_ITEMBONUS		},   // 67
	{ POINT_MALL_GOLDBONUS		},   // 68
	{ POINT_MAX_HP_PCT			},		// 69
	{ POINT_MAX_SP_PCT			},		// 70
	{ POINT_SKILL_DAMAGE_BONUS		},	// 71
	{ POINT_NORMAL_HIT_DAMAGE_BONUS	},	// 72

	// DEFEND_BONUS_ATTRIBUTES
	{ POINT_SKILL_DEFEND_BONUS		},	// 73
	{ POINT_NORMAL_HIT_DEFEND_BONUS	},	// 74
	// END_OF_DEFEND_BONUS_ATTRIBUTES

	// PC_BANG_ITEM_ADD
	{ POINT_PC_BANG_EXP_BONUS	},		// 75
	{ POINT_PC_BANG_DROP_BONUS	},		// 76
	// END_PC_BANG_ITEM_ADD

	{ POINT_NONE,		},				// 77 ???? HP ??? APPLY_EXTRACT_HP_PCT

	{ POINT_RESIST_WARRIOR,		},		// 78 ?????? ???? APPLY_RESIST_WARRIOR
	{ POINT_RESIST_ASSASSIN,	},		// 79 ??????? ???? APPLY_RESIST_ASSASSIN
	{ POINT_RESIST_SURA,		},		// 80 ?????? ???? APPLY_RESIST_SURA
	{ POINT_RESIST_SHAMAN,		},		// 81 ?????? ???? APPLY_RESIST_SHAMAN
	{ POINT_ENERGY				},		// 82 ??? 
	{ POINT_DEF_GRADE			},		// 83 ????. DEF_GRADE_BONUS?? U???? ???? ???????? ????? ????(...)?? ???.
	{ POINT_COSTUME_ATTR_BONUS	},		// 84 ?????? ???? ????? ??????? ??????? ??? ???
	{ POINT_MAGIC_ATT_BONUS_PER },			// 85 ???? ????? +x%
	{ POINT_MELEE_MAGIC_ATT_BONUS_PER		},			// 86 APPLY_MELEE_MAGIC_ATTBONUS_PER
	
	{ POINT_RESIST_ICE,			},   // APPLY_RESIST_ICE,	87
	{ POINT_RESIST_EARTH,		},   // APPLY_RESIST_EARTH,	88
	{ POINT_RESIST_DARK,		},   // APPLY_RESIST_DARK,	89

	{ POINT_RESIST_CRITICAL,		},   // APPLY_ANTI_CRITICAL_PCT,	90
	{ POINT_RESIST_PENETRATE,		},   // APPLY_ANTI_PENETRATE_PCT,	91
	
	{ POINT_ATTBONUS_METIN,},		// APPLY_ATTBONUS_METIN,	92
	{ POINT_ATTBONUS_BOSS,},		// APPLY_ATTBONUS_BOSS, 	93

	{ POINT_RESIST_MONSTER, },			// APPLY_RESIST_MONSTER	94
	{ POINT_RESIST_BOSS, },			// APPLY_RESIST_BOSS,	95
	{ POINT_NONE,		},			// APPLY_MOUNT,	96
	{ POINT_RESIST_HUMAN, },		// APPLY_RESIST_HUMAN,	97
	{ POINT_CRITICAL_POWER, },		// APPLY_CRITICAL_POWER,	98
	{ POINT_POISON_POWER, },		// APPLY_POISON_POWER,	99
	{ POINT_NONE, },				// APPLY_ACCEDRAIN_RATE,	100

	{ POINT_ENCHANT_ELECT, },	// APPLY_ENCHANT_ELECT,
	{ POINT_ENCHANT_FIRE, },	// APPLY_ENCHANT_FIRE,
	{ POINT_ENCHANT_ICE, },		// APPLY_ENCHANT_ICE,
	{ POINT_ENCHANT_WIND, },	// APPLY_ENCHANT_WIND,
	{ POINT_ENCHANT_EARTH, },	// APPLY_ENCHANT_EARTH,
	{ POINT_ENCHANT_DARK, },	// APPLY_ENCHANT_DARK,

	{ POINT_ATTBONUS_ALL_RACE, },	// APPLY_ATTBONUS_ALL_RACE,
	{ POINT_ENCHANT_ALL_ELEMENTS, },	// APPLY_ENCHANT_ALL_ELEMENTS,
	{ POINT_RESIST_ALL_ELEMENTS, },	// APPLY_RESIST_ALL_ELEMENTS,

	{ POINT_ATTBONUS_DUNGEON, },	// APPLY_ATTBONUS_DUNGEON,

	{ POINT_SKILL_DURATION },	// APPLY_SKILL_DURATION,
	{ POINT_ATT_GRADE_MONSTER }, // APPLY_ATT_GRADE_MONSTER
	
	{ POINT_MAGNIFY }, // APPLY_MAGNIFY
};

const int aiItemMagicAttributePercentHigh[ITEM_ATTRIBUTE_MAX_LEVEL] =
{
	//25, 25, 40, 8, 2,
	30, 40, 20, 8, 2
};

const int aiItemMagicAttributePercentLow[ITEM_ATTRIBUTE_MAX_LEVEL] =
{
	//45, 25, 20, 10, 0,
	50, 40, 10, 0, 0
};

// ADD_ITEM_ATTRIBUTE
const int aiItemAttributeAddPercent[ITEM_ATTRIBUTE_MAX_NUM] =
{
	100, 80, 60, 50, 35, 0, 0, 
};
// END_OF_ADD_ITEM_ATTRIBUTE

// START_OF_ADD_ITTEM_ATTRIBUTE_RARE
const int aiRareAttributePctLow[ITEM_ATTRIBUTE_MAX_LEVEL] =
{
	30, 30, 25, 8, 7,
};

const int aiRareAttributePctMedium[ITEM_ATTRIBUTE_MAX_LEVEL] =
{
	15, 25, 40, 13, 7,
};

const int aiRareAttributePctHigh[ITEM_ATTRIBUTE_MAX_LEVEL] =
{
	7, 13, 40, 25, 15,
};
// END_OF_ADD_ITTEM_ATTRIBUTE_RARE

const int aiExpLossPercents[PLAYER_EXP_TABLE_MAX + 1] =
{
	0,
	5, 5, 5, 5, 5, 5, 5, 5, 5, 4, // 1 - 10
	4, 4, 4, 4, 4, 4, 4, 4, 4, 4, // 11 - 20
	4, 4, 4, 4, 4, 4, 4, 3, 3, 3, // 21 - 30
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, // 31 - 40
	3, 3, 3, 3, 2, 2, 2, 2, 2, 2, // 41 - 50
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, // 51 - 60
	2, 2, 1, 1, 1, 1, 1, 1, 1, 1, // 61 - 70
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 71 - 80
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 81 - 90
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 91 - 100
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 101 - 110
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 111 - 120
};

const int aiSkillBookCountForLevelUp[10] =
{
	3, 3, 3, 3, 3, 4, 4, 5, 5, 6
};

// ADD_GRANDMASTER_SKILL
const int aiGrandMasterSkillBookCountForLevelUp[10] =
{
	3, 3, 5, 5, 7, 7, 10, 10, 10, 20, 
};

const int aiGrandMasterSkillBookMinCount[10] = 
{
//	1, 1, 3, 5, 10, 15, 20, 30, 40, 50, 
//	3, 3, 5, 5, 10, 10, 15, 15, 20, 30
	1, 1, 1, 2,  2,  3,  3,  4,  5,  6
};

const int aiGrandMasterSkillBookMaxCount[10] = 
{
//	6, 15, 30, 45, 60, 80, 100, 120, 160, 200,
//	6, 10, 15, 20, 30, 40, 50, 60, 70, 80
	5,  7,  9, 11, 13, 15, 20, 25, 30, 35
};
// END_OF_ADD_GRANDMASTER_SKILL

const int CHN_aiPartyBonusExpPercentByMemberCount[9] =
{
	0, 0, 12, 18, 26, 40, 53, 70, 100
};


// UPGRADE_PARTY_BONUS
const int KOR_aiPartyBonusExpPercentByMemberCount[9] =
{
	0, 
	0, 
	30, // 66% * 2 - 100  
	60, // 53% * 3 - 100 
	75, // 44% * 4 - 100
	90, // 38% * 5 - 100
	105, // 34% * 6 - 100
	110, // 30% * 7 - 100
	140, // 30% * 8 - 100
};

const int KOR_aiUniqueItemPartyBonusExpPercentByMemberCount[9] =
{
	0, 
	0, 
	15*2, 
	14*3, 
	13*4, 
	12*5, 
	11*6, 
	10*7, 
	10*8,
};
// END_OF_UPGRADE_PARTY_BONUS

const int * aiChainLightningCountBySkillLevel = NULL;

const int aiChainLightningCountBySkillLevel_euckr[SKILL_MAX_LEVEL+1] =
{
	0,	// 0
	2,	// 1
	2,	// 2
	2,	// 3
	2,	// 4
	2,	// 5
	2,	// 6
	2,	// 7
	2,	// 8
	3,	// 9
	3,	// 10
	3,	// 11
	3,	// 12
	3,	// 13
	3,	// 14
	3,	// 15
	3,	// 16
	3,	// 17
	3,	// 18
	4,	// 19
	4,	// 20
	4,	// 21
	4,	// 22
	4,	// 23
	5,	// 24
	5,	// 25
	5,	// 26
	5,	// 27
	5,	// 28
	5,	// 29
	5,	// 30
	5,	// 31
	5,	// 32
	5,	// 33
	5,	// 34
	5,	// 35
	5,	// 36
	5,	// 37
	5,	// 38
	5,	// 39
	5,	// 40
};

const SStoneDropInfo aStoneDrop[STONE_INFO_MAX_NUM] =
{
	//  mob		pct	{+0	+1	+2	+3	+4}
	{8005,	60,	{30,	30,	30,	9,	1}	},
	{8006,	60,	{28,	29,	31,	11,	1}	},
	{8007,	60,	{24,	29,	32,	13,	2}	},
	{8008,	60,	{22,	28,	33,	15,	2}	},
	{8009,	60,	{21,	27,	33,	17,	2}	},
	{8010,	60,	{18,	26,	34,	20,	2}	},
	{8011,	60,	{14,	26,	35,	22,	3}	},
	{8012,	60,	{10,	26,	37,	24,	3}	},
	{8013,	60,	{2,	26,	40,	29,	3}	},
	{8014,	60,	{0,	26,	41,	30,	3}	},
};

const char * c_apszEmpireNames[EMPIRE_MAX_NUM] =
{
	"ÀüÁ¦±¹",
	"½Å¼ö±¹",
	"ÃµÁ¶±¹",
	"Áø³ë±¹"
};

const char * c_apszPrivNames[MAX_PRIV_NUM] =
{
	"",
	"¾ÆÀÌÅÛÀÌ ³ª¿Ã È®·ü",
	"µ·ÀÌ ³ª¿Ã È®·ü",
	"µ· ´ë¹ÚÀÌ ³ª¿Ã È®·ü",
	"°æÇèÄ¡ ¹èÀ²",
	"quota donjon",
	"quota metin",
	"quota boss",
};

const int aiPolymorphPowerByLevel[SKILL_MAX_LEVEL + 1] =
{
	10,   // 1
	11,   // 2
	11,   // 3
	12,   // 4
	13,   // 5
	13,   // 6
	14,   // 7
	15,   // 8
	16,   // 9
	17,   // 10
	18,   // 11
	19,   // 12
	20,   // 13
	22,   // 14
	23,   // 15
	24,   // 16
	26,   // 17
	27,   // 18
	29,   // 19
	31,   // 20
	33,   // 21
	35,   // 22
	37,   // 23
	39,   // 24
	41,   // 25
	44,   // 26
	46,   // 27
	49,   // 28
	52,   // 29
	55,   // 30
	59,   // 31
	62,   // 32
	66,   // 33
	70,   // 34
	74,   // 35
	79,   // 36
	84,   // 37
	89,   // 38
	94,   // 39
	100,  // 40
};

#if defined(__PARTY_PROFICY__)
const int aiProficiencyPowerByLevel[SKILL_MAX_LEVEL + 1] = {
	0, 1, 2, 3, 4, 5, 6, 7,8, 9,
	10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
	20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
	30, 32, 34, 36, 38, 40, 42, 44, 46, 48,
	50,
};
#endif

const int aiPrecisionPowerByLevel[SKILL_MAX_LEVEL + 1] =
{
	0,	// 0
	0,	// 1
	0,	// 2
	1,	// 3
	1,	// 4
	1,	// 5
	2,	// 6
	2,	// 7
	2,	// 8
	3,	// 9
	3,	// 10
	3,	// 11
	4,	// 12
	4,	// 13
	4,	// 14
	5,	// 15
	5,	// 16
	5,	// 17
	6,	// 18
	6,	// 19
	8,	// 20
	8,	// 21
	8,	// 22
	9,	// 23
	9,	// 24
	9,	// 25
	10,	// 26
	10,	// 27
	11,	// 28
	11,	// 29
	13,	// 30
	13,	// 31
	14,	// 32
	14,	// 33
	15,	// 34
	16,	// 35
	16,	// 36
	17,	// 37
	18,	// 38
	18,	// 39
	20,	// 40
};

TGuildWarInfo KOR_aGuildWarInfo[GUILD_WAR_TYPE_MAX_NUM] =
/*
   {
   long lMapIndex;
   int iWarPrice;
   int iWinnerPotionRewardPctToWinner;
   int iLoserPotionRewardPctToWinner;
   int iInitialScore;
   int iEndScore;
   };
 */
{
	{ 0,        0,      0,      0,      0,      0       },
	{ 110,      0,      100,    50,     0,      100     },
	{ 111,      0,      100,    50,     0,      10      },
};

//
// ??????? ????? ??g??
//

// ???????? ?????? ????? ?? ???
const int aiAccessorySocketAddPct[ITEM_ACCESSORY_SOCKET_MAX_NUM] =
{
	50, 50, 50
};

// ??????? ??g ???? ??%??u?? ?????? ????????
const int aiAccessorySocketEffectivePct[ITEM_ACCESSORY_SOCKET_MAX_NUM + 1] = 
{
	0, 10, 20, 40
};

// ???? ????ð? 24, 12, 6
const int aiAccessorySocketDegradeTime[ITEM_ACCESSORY_SOCKET_MAX_NUM + 1] =
{
	0, 3600 * 24, 3600 * 12, 3600 * 6
};

// ???? ???? ??????
const int aiAccessorySocketPutPct[ITEM_ACCESSORY_SOCKET_MAX_NUM + 1] =
{
	90, 80, 70, 0
};
// END_OF_ACCESSORY_REFINE

#include "../../common/length.h"
// from import_item_proto.c
typedef struct SValueName
{
    const char *	c_pszName;
    long		lValue;
} TValueName;

TValueName c_aApplyTypeNames[] =
{
    { "STR",		APPLY_STR		},
    { "DEX",		APPLY_DEX		},
    { "CON",		APPLY_CON		},
    { "INT",		APPLY_INT		},
    { "MAX_HP",		APPLY_MAX_HP		},
    { "MAX_SP",		APPLY_MAX_SP		},
    { "MAX_STAMINA",	APPLY_MAX_STAMINA	},
    { "POISON_REDUCE",	APPLY_POISON_REDUCE	},
    { "EXP_DOUBLE_BONUS", APPLY_EXP_DOUBLE_BONUS },
    { "GOLD_DOUBLE_BONUS", APPLY_GOLD_DOUBLE_BONUS },
    { "ITEM_DROP_BONUS", APPLY_ITEM_DROP_BONUS	},
    { "HP_REGEN",	APPLY_HP_REGEN		},
    { "SP_REGEN",	APPLY_SP_REGEN		},
    { "ATTACK_SPEED",	APPLY_ATT_SPEED		},
    { "MOVE_SPEED",	APPLY_MOV_SPEED		},
    { "CAST_SPEED",	APPLY_CAST_SPEED	},
    { "ATT_BONUS",	APPLY_ATT_GRADE_BONUS	},
    { "DEF_BONUS",	APPLY_DEF_GRADE_BONUS	},
    { "MAGIC_ATT_GRADE",APPLY_MAGIC_ATT_GRADE	},
    { "MAGIC_DEF_GRADE",APPLY_MAGIC_DEF_GRADE	},
    { "SKILL",		APPLY_SKILL		},
    { "ATTBONUS_ANIMAL",APPLY_ATTBONUS_ANIMAL	},
    { "ATTBONUS_UNDEAD",APPLY_ATTBONUS_UNDEAD	},
    { "ATTBONUS_DEVIL", APPLY_ATTBONUS_DEVIL	},
    { "ATTBONUS_HUMAN", APPLY_ATTBONUS_HUMAN	},
    { "ADD_BOW_DISTANCE",APPLY_BOW_DISTANCE	},
    { "DODGE",		APPLY_DODGE		},
    { "BLOCK",		APPLY_BLOCK		},
    { "RESIST_SWORD",	APPLY_RESIST_SWORD	},
    { "RESIST_TWOHAND",	APPLY_RESIST_TWOHAND	},
    { "RESIST_DAGGER",	APPLY_RESIST_DAGGER    },
    { "RESIST_BELL",	APPLY_RESIST_BELL	},
    { "RESIST_FAN",	APPLY_RESIST_FAN	},
    { "RESIST_BOW",	APPLY_RESIST_BOW	},
    { "RESIST_FIRE",	APPLY_RESIST_FIRE	},
    { "RESIST_ELEC",	APPLY_RESIST_ELEC	},
    { "RESIST_MAGIC",	APPLY_RESIST_MAGIC	},
    { "RESIST_WIND",	APPLY_RESIST_WIND	},
	{ "REFLECT_MELEE",	APPLY_REFLECT_MELEE },
	{ "REFLECT_CURSE",	APPLY_REFLECT_CURSE },
    { "RESIST_ICE",		APPLY_RESIST_ICE	},
    { "RESIST_EARTH",	APPLY_RESIST_EARTH	},
    { "RESIST_DARK",	APPLY_RESIST_DARK	},
    { "RESIST_CRITICAL",	APPLY_ANTI_CRITICAL_PCT	},
    { "RESIST_PENETRATE",	APPLY_ANTI_PENETRATE_PCT	},
    { "POISON",		APPLY_POISON_PCT	},
    { "SLOW",		APPLY_SLOW_PCT		},
    { "STUN",		APPLY_STUN_PCT		},
    { "STEAL_HP",	APPLY_STEAL_HP		},
    { "STEAL_SP",	APPLY_STEAL_SP		},
    { "MANA_BURN_PCT",	APPLY_MANA_BURN_PCT	},
    { "CRITICAL",	APPLY_CRITICAL_PCT	},
    { "PENETRATE",	APPLY_PENETRATE_PCT	},
    { "KILL_SP_RECOVER",APPLY_KILL_SP_RECOVER	},
    { "KILL_HP_RECOVER",APPLY_KILL_HP_RECOVER	},
    { "PENETRATE_PCT",	APPLY_PENETRATE_PCT	},
    { "CRITICAL_PCT",	APPLY_CRITICAL_PCT	},
    { "POISON_PCT",	APPLY_POISON_PCT	},
    { "STUN_PCT",	APPLY_STUN_PCT		},
    { "ATT_BONUS_TO_WARRIOR",	APPLY_ATTBONUS_WARRIOR  },
    { "ATT_BONUS_TO_ASSASSIN",	APPLY_ATTBONUS_ASSASSIN },
    { "ATT_BONUS_TO_SURA",	APPLY_ATTBONUS_SURA	    },
    { "ATT_BONUS_TO_SHAMAN",	APPLY_ATTBONUS_SHAMAN   },
    { "ATT_BONUS_TO_MONSTER",	APPLY_ATTBONUS_MONSTER  },
    { "ATT_BONUS_TO_MOB",	APPLY_ATTBONUS_MONSTER  },
    { "MALL_ATTBONUS",	APPLY_MALL_ATTBONUS	},
    { "MALL_EXPBONUS",	APPLY_MALL_EXPBONUS	},
    { "MALL_DEFBONUS",	APPLY_MALL_DEFBONUS	},  
    { "MALL_ITEMBONUS",	APPLY_MALL_ITEMBONUS	},
    { "MALL_GOLDBONUS", APPLY_MALL_GOLDBONUS	},
    { "MAX_HP_PCT",	APPLY_MAX_HP_PCT	},
    { "MAX_SP_PCT",	APPLY_MAX_SP_PCT	},
    { "SKILL_DAMAGE_BONUS",	APPLY_SKILL_DAMAGE_BONUS	},
    { "NORMAL_HIT_DAMAGE_BONUS",APPLY_NORMAL_HIT_DAMAGE_BONUS	},
    { "SKILL_DEFEND_BONUS",	APPLY_SKILL_DEFEND_BONUS	},
    { "NORMAL_HIT_DEFEND_BONUS",APPLY_NORMAL_HIT_DEFEND_BONUS	},

    { "RESIST_WARRIOR",	APPLY_RESIST_WARRIOR},
    { "RESIST_ASSASSIN",	APPLY_RESIST_ASSASSIN},
    { "RESIST_SURA",		APPLY_RESIST_SURA},
    { "RESIST_SHAMAN",	APPLY_RESIST_SHAMAN},
    // by mhh game/affect.h ??????????. INFINITE_AFFECT_DURATION = 0x1FFFFFFF
    { "INFINITE_AFFECT_DURATION", 0x1FFFFFFF	},
	{ "ENERGY", APPLY_ENERGY },		//	???
	{ "COSTUME_ATTR_BONUS", APPLY_COSTUME_ATTR_BONUS },		//	???
	{ "MAGIC_ATTBONUS_PER",	APPLY_MAGIC_ATTBONUS_PER	},
    { "MELEE_MAGIC_ATTBONUS_PER",	APPLY_MELEE_MAGIC_ATTBONUS_PER	},
	{ "ATTBONUS_METIN", APPLY_ATTBONUS_METIN },
	{ "ATTBONUS_BOSS", APPLY_ATTBONUS_BOSS },

	{ "RESIST_MONSTER", APPLY_RESIST_MONSTER },
	{ "RESIST_BOSS", APPLY_RESIST_BOSS },
	{ "RESIST_HUMAN", APPLY_RESIST_HUMAN},
	{ "CRITICAL_POWER", APPLY_CRITICAL_POWER},
	{ "POISON_POWER", APPLY_POISON_POWER},

	{ "ENCHANT_ELECT", APPLY_ENCHANT_ELECT },
	{ "ENCHANT_FIRE", APPLY_ENCHANT_FIRE },
	{ "ENCHANT_ICE", APPLY_ENCHANT_ICE },
	{ "ENCHANT_WIND", APPLY_ENCHANT_WIND },
	{ "ENCHANT_EARTH", APPLY_ENCHANT_EARTH },
	{ "ENCHANT_DARK", APPLY_ENCHANT_DARK },

	{ "ATTBONUS_ALL_RACE", APPLY_ATTBONUS_ALL_RACE },
	{ "ENCHANT_ALL_ELEMENTS", APPLY_ENCHANT_ALL_ELEMENTS },
	{ "RESIST_ALL_ELEMENTS", APPLY_RESIST_ALL_ELEMENTS },
	{ "ATTBONUS_DUNGEON", APPLY_ATTBONUS_DUNGEON },

	{"SKILL_DURATION", APPLY_SKILL_DURATION},
	
	{"MAGNIFY", APPLY_MAGNIFY},

	{ NULL,		0			}
};
// from import_item_proto.c

long FN_get_apply_type(const char *apply_type_string)
{
	TValueName	*value_name;
	for (value_name = c_aApplyTypeNames; value_name->c_pszName; ++value_name)
	{
		if (0==strcasecmp(value_name->c_pszName, apply_type_string))
			return value_name->lValue;
	}
	return 0;
}

#ifdef ENABLE_BIYOLOG
const BYTE bio_max = 11;
BYTE pointToApply(BYTE p)
{
	switch (p)
	{
		case POINT_MOV_SPEED:
			return APPLY_MOV_SPEED;
		case POINT_ATT_SPEED:
			return APPLY_ATT_SPEED;
		case POINT_DEF_GRADE_BONUS:
			return APPLY_DEF_GRADE_BONUS;
		case POINT_ATT_GRADE_BONUS:
			return APPLY_ATT_GRADE_BONUS;
		case POINT_RESIST_WARRIOR:
			return APPLY_RESIST_WARRIOR;
		case POINT_RESIST_ASSASSIN:
			return APPLY_RESIST_ASSASSIN;
		case POINT_RESIST_SURA:
			return APPLY_RESIST_SURA;
		case POINT_RESIST_SHAMAN:
			return APPLY_RESIST_SHAMAN;
		case POINT_ATTBONUS_WARRIOR:
			return APPLY_ATTBONUS_WARRIOR;
		case POINT_ATTBONUS_ASSASSIN:
			return APPLY_ATTBONUS_ASSASSIN;
		case POINT_ATTBONUS_SURA:
			return APPLY_ATTBONUS_SURA;
		case POINT_ATTBONUS_SHAMAN:
			return APPLY_ATTBONUS_SHAMAN;
		case POINT_MAX_HP:
			return APPLY_MAX_HP;
		case POINT_ATTBONUS_METIN:
			return APPLY_ATTBONUS_METIN;
		case POINT_ATTBONUS_BOSS:
			return APPLY_ATTBONUS_BOSS;
		case POINT_ATTBONUS_MONSTER:
			return APPLY_ATTBONUS_MONSTER;
		case POINT_RESIST_MONSTER:
			return APPLY_RESIST_MONSTER;
		case POINT_RESIST_BOSS:
			return APPLY_RESIST_BOSS;
		case POINT_ATTBONUS_HUMAN:
			return APPLY_ATTBONUS_HUMAN;
		case POINT_ATTBONUS_UNDEAD:
			return APPLY_ATTBONUS_UNDEAD;
		case POINT_ATTBONUS_MILGYO:
			return APPLY_ATTBONUS_MILGYO;
		case POINT_ATTBONUS_ANIMAL:
			return APPLY_ATTBONUS_ANIMAL;
		case POINT_ATTBONUS_DEVIL:
			return APPLY_ATTBONUS_DEVIL;
		case POINT_ATTBONUS_ORC:
			return APPLY_ATTBONUS_ORC;
		case POINT_ENCHANT_ALL_ELEMENTS:
			return APPLY_ENCHANT_ALL_ELEMENTS;
		case POINT_RESIST_ALL_ELEMENTS:
			return APPLY_RESIST_ALL_ELEMENTS;
		case POINT_MALL_DEFBONUS:
			return APPLY_MALL_DEFBONUS;
		case POINT_ATT_BONUS:
			return APPLY_MALL_ATTBONUS;
	}
	return APPLY_NONE;
}

const DWORD bio_data[][17] = {
	// level, item, count, time, lucky, stone, afftype1, affvalue1, afftype2, affvalue2, afftype3, affvalue3 , afftype4, affvalue4, isChoose
		{ 0, 0, 0, 0, 0, 0, 0, 0,0,0,0,0,0,0,0,0,0},//empty
		{ 30, 30006, 10, 300, 60, 30220, POINT_MOV_SPEED, 10,0,0,0,0,0,0,0, 97003, 97005},//Ork disi
		{ 40, 30047, 15, 300, 60, 30221, POINT_ATT_SPEED, 5,0,0,0,0,0,0,0, 97003, 97005},//Seytan hatirasi
		{ 50, 30015, 15, 600, 60, 30222, POINT_DEF_GRADE_BONUS, 60,0,0,0,0,0,0,0, 97003, 97005},//Lanet kitabi
		{ 60, 30050, 20, 900, 60, 30223, POINT_ATT_GRADE_BONUS, 50,0,0,0,0,0,0,0, 97003, 97005},//Buz topu
		{ 70, 30165, 25, 1200, 60, 30224, POINT_MOV_SPEED, 11,POINT_MALL_DEFBONUS,10,0,0,0,0,0, 97003, 97005},//Zelkova
		{ 80, 30166, 30, 1800, 60, 30225, POINT_ATT_SPEED, 6,POINT_ATT_BONUS,10,0,0,0,0,0, 97003, 97005},//Tugyis
		{ 85, 30167, 40, 2700, 60, 30226, POINT_RESIST_WARRIOR, 10,POINT_RESIST_ASSASSIN,10,POINT_RESIST_SURA,10,POINT_RESIST_SHAMAN,10,0, 97003, 97005},//K?rm?z? hayalet dal
		{ 90, 30168, 50, 3600, 60, 30227, POINT_ATTBONUS_WARRIOR, 8,POINT_ATTBONUS_ASSASSIN,8,POINT_ATTBONUS_SURA,8,POINT_ATTBONUS_SHAMAN,8,0, 97003, 97005},//K?rm?z? hayalet dal
		{ 92, 30251, 10, 5400, 60, 0, POINT_MAX_HP, 1000,POINT_DEF_GRADE_BONUS,120,POINT_ATT_GRADE_BONUS,51,0,0,1, 97003, 97005},//92 gorevi
		{ 94, 30252, 20, 5400, 60, 30228, POINT_MAX_HP, 1100,POINT_DEF_GRADE_BONUS,140,POINT_ATT_GRADE_BONUS,60,0,0,1, 97003, 97005},//92 gorevi
};
#endif

const std::vector<std::map<DWORD, DWORD>> aiPetEvolRequiredItems = {
		{
				{55003, 10}, // livre jeune familier x10
				{30022, 20}, // queue de serpent x20
				{30086, 10}, // souvenir de demon+ x10
				{30058, 5}, // poche d'oeuf d'araignée x5
				{30080, 5}, // livre maudit+ x5
				{30041, 10}, // shuriken x10
				{30074, 5}, // uniforme noir usé+ x5
		},
		{
				{55004, 10}, // livre familier sauvage x10
				{30089, 10}, // fourrure de yeti+ x10
				{30019, 20}, // criniere feu x20
				{30085, 5}, // morceau de tissu+ x5
				{30197, 10}, // graine magique x10
				{27994, 2}, // perle de sang x2
		},
		{
				{55005, 10}, // livre familier vaillant x10
				{91118, 5}, // Coeur d'altar + x5
				{27992, 2}, // perle blanche x2
				{27993, 2}, // perle bleue x2
				{30090, 10}, // Orbe de glace+ x10
				{30088, 10}, // Morceau de glace+ x10
				{91119, 20}, // Essence bleue x20
		},
};

const std::map<DWORD, TPetHatchInfo> aiPetHatchInfo = {
		{55701, {2, 2, 5, 30}},
		{55702, {2, 2, 5, 30}},
		{55703, {3, 3, 5, 30}},
		{55704, {3, 3, 5, 30}},
		{55705, {3, 3, 5, 30}},
		{55706, {3, 3, 5, 30}},
		{55707, {3, 3, 5, 30}},
		{55708, {2, 2, 5, 30}},
		{55709, {3, 3, 5, 30}},
		{55710, {3, 3, 5, 30}},
		{55711, {3, 3, 5, 30}},
		{55712, {3, 3, 5, 30}},
		{55713, {3, 3, 5, 30}},
};

const std::vector<DWORD> aiPetSkillbookVnums = {
		0,
		55010,
		55011,
		55012,
		55013,
		55014,
		55015,
		55016,
		55017,
		55018,
		55019,
		55020,
		55021,
		55022,
		55023,
		55024,
		55025,
		55026,
		55027,
		55034,
		55035,
		55036,
		55037,
		55038,
};

const std::vector<TPlayerItemAttribute> aVecVoteBuffBonus[VOTE_BUFF_MAX_NUM] = {
	{ {APPLY_MALL_EXPBONUS, 15}, {APPLY_ATTBONUS_HUMAN, 5} },
	{ {APPLY_MALL_ITEMBONUS, 10}, {APPLY_ATTBONUS_HUMAN, 5} },
	{ {APPLY_ATTBONUS_MONSTER, 10}, {APPLY_ATTBONUS_HUMAN, 5} },
};

#ifdef __SKILL_TREE__
std::map<BYTE, TSkillTree> m_mapSkillTree{
	
	{
		0, //skillIdx
		TSkillTree(
			POINT_MAX_HP, //pointIdx
			{250, 500, 1000, 1500, 2000}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			-1) //<- don't touch!
	},

	{
		1, //skillIdx
		TSkillTree(
			POINT_MELEE_MAGIC_ATT_BONUS_PER, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			0) //<- don't touch!
	},
	{
		2, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_WARRIOR, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		3, //skillIdx
		TSkillTree(
			POINT_RESIST_WARRIOR, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		4, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_SURA, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		5, //skillIdx
		TSkillTree(
			POINT_RESIST_SURA, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		6, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_ASSASSIN, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		7, //skillIdx
		TSkillTree(
			POINT_RESIST_ASSASSIN, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		8, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_SHAMAN, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		9, //skillIdx
		TSkillTree(
			POINT_RESIST_SHAMAN, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			1) //<- don't touch!
	},
	{
		10, //skillIdx
		TSkillTree(
			POINT_GOLD_DOUBLE_BONUS, //pointIdx
			{2, 4, 8, 10, 15}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			0) //<- don't touch!
	},
	{
		11, //skillIdx
		TSkillTree(
			POINT_HT, //pointIdx
			{4, 6, 8, 10, 12}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			10) //<- don't touch!
	},
	{
		12, //skillIdx
		TSkillTree(
			POINT_DX, //pointIdx
			{4, 6, 8, 10, 12}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			11) //<- don't touch!
	},
	{
		13, //skillIdx
		TSkillTree(
			POINT_ST, //pointIdx
			{4, 6, 8, 10, 12}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			11) //<- don't touch!
	},
	{
		14, //skillIdx
		TSkillTree(
			POINT_ITEM_DROP_BONUS, //pointIdx
			{2, 4, 8, 10, 15}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			13) //<- don't touch!
	},
	{
		15, //skillIdx
		TSkillTree(
			POINT_POISON_POWER, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			14) //<- don't touch!
	},
	{
		16, //skillIdx
		TSkillTree(
			POINT_IQ, //pointIdx
			{4, 6, 8, 10, 12}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			11) //<- don't touch!
	},
	{
		17, //skillIdx
		TSkillTree(
			POINT_CRITICAL_POWER, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			16) //<- don't touch!
	},
	{
		18, //skillIdx
		TSkillTree(
			POINT_RESIST_ICE, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			17) //<- don't touch!
	},
	{
		19, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_DEVIL, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			0) //<- don't touch!
	},
	{
		20, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_ORC, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			19) //<- don't touch!
	},
	{
		21, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_UNDEAD, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			19) //<- don't touch!
	},
	{
		22, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_MONSTER, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			21) //<- don't touch!
	},
	{
		23, //skillIdx
		TSkillTree(
			POINT_CRITICAL_PCT, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			19) //<- don't touch!
	},
	{
		24, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_MILGYO, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			19) //<- don't touch!
	},
	{
		25, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_BOSS, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			24) //<- don't touch!
	},
	{
		26, //skillIdx
		TSkillTree(
			POINT_PENETRATE_PCT, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			24) //<- don't touch!
	},
	{
		27, //skillIdx
		TSkillTree(
			POINT_ATTBONUS_METIN, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			26) //<- don't touch!
	},
	{
		28, //skillIdx
		TSkillTree(
			POINT_RESIST_EARTH, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			24) //<- don't touch!
	},
	{
		29, //skillIdx
		TSkillTree(
			POINT_RESIST_DARK, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			28) //<- don't touch!
	},
	{
		30, //skillIdx
		TSkillTree(
			POINT_RESIST_FIRE, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			29) //<- don't touch!
	},
	{
		31, //skillIdx
		TSkillTree(
			POINT_RESIST_ELEC, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			28) //<- don't touch!
	},
	{
		31, //skillIdx
		TSkillTree(
			POINT_RESIST_WIND, //pointIdx
			{2, 4, 6, 8, 10}, //pointValue
			{0, 1, 2, 3, 4}, //refineList
			31) //<- don't touch!
	},
};
std::map<BYTE, std::vector<std::pair<DWORD, long>>> skillTreeRefineList
{
	// gold is 1 u should put itemVnum 1 and gold is itemcount!
	{
		0,//refineIdx
		{
			//refineItems
			{1, 1000000}, {91016, 10},{91017, 10},{91121, 5},{30618, 2},
		}
	},
	{
		1,//refineIdx
		{
			//refineItems
			{1, 5000000}, {91016, 15},{91017, 15},{91121, 10},{30618, 3},
		}
	},
	{
		2,//refineIdx
		{
			//refineItems
			{1, 10000000}, {91016, 20},{91017, 20},{91121, 15},{30618, 5},
		}
	},
	{
		3,//refineIdx
		{
			//refineItems
			{1, 20000000}, {91016, 25},{91017, 25},{91121, 20},{30618, 7},
		},
	},
	{
		4,//refineIdx
		{
			//refineItems
			{1, 50000000}, {91016, 30},{91017, 30},{91121, 25},{30618, 10},
		},
	},
};
#endif

// ----------------------------------------------------------------------
// Mount Upgrade System (Horse level 1~30)
// ----------------------------------------------------------------------
const int g_mount_upgrade_max_level = 30;
const DWORD g_mount_upgrade_fodder_vnum = 50048; // Avoine (fodder)
const DWORD g_mount_upgrade_medal_vnum  = 50050; // Médaille équestre

int GetMountUpgradeFodderExp()
{
	return number(200, 300);
}

int GetMountUpgradeExpNeed(int level)
{
	if (level < 1 || level >= g_mount_upgrade_max_level)
		return 0;

	const int base = 2000;
	const int step = 550;
	const int need = base + (level - 1) * step;

	if (level >= 25)
		return need + (level - 24) * 900;

	return need;
}

int64_t GetMountUpgradeYangNeed(int level)
{
	if (level < 1 || level >= g_mount_upgrade_max_level)
		return 0;

	const int64_t base = 100000;
	const int64_t step = 150000;
	int64_t need = base + (int64_t)(level - 1) * step;

	if (level >= 25)
		need += (int64_t)(level - 24) * 250000;

	return need;
}

int GetMountUpgradeGayaNeed(int level)
{
	if (level < 1 || level >= g_mount_upgrade_max_level)
		return 0;

	if (level <= 5)  return 0;
	if (level <= 10) return 2;
	if (level <= 15) return 4;
	if (level <= 20) return 6;
	if (level <= 25) return 10;
	return 12 + (level - 26) * 2;
}

int GetMountUpgradeFodderNeed(int level)
{
	(void)level;
	return 0;
}
// ------------------------------------------------------------
// PALIERS (objectifs/durée/récompense) - local à guild.cpp
// durationSec = secondes, targetCount = objectif, rewardGuildCoin = 1..3
// ------------------------------------------------------------

// static const TGuildMissionTier s_metin_tiers[3][4] =
// {
	// EASY
	// {
		// { 15 * 60,   500, 1 },
		// { 30 * 60,  1000, 1 },
		// { 45 * 60,  1500, 1 },
		// { 60 * 60,  2000, 1 },
	// },
	// MEDIUM
	// {
		// { 30 * 60,  1750, 2 },
		// { 45 * 60,  2500, 2 },
		// { 60 * 60,  3250, 2 },
		// { 90 * 60,  5000, 2 },
	// },
	// HARD
	// {
		// { 45 * 60,  5000, 3 },
		// { 60 * 60,  6500, 3 },
		// { 90 * 60, 10000, 3 },
		// {120 * 60, 15000, 3 },
	// },
// };

// static const TGuildMissionTier s_elite_metin_tiers[3][4] =
// {
	// EASY
	// {
		// { 15 * 60,  15, 1 },
		// { 30 * 60,  30, 1 },
		// { 45 * 60,  45, 1 },
		// { 60 * 60,  60, 1 },
	// },
	// MEDIUM
	// {
		// { 30 * 60,  45, 2 },
		// { 45 * 60,  60, 2 },
		// { 60 * 60,  75, 2 },
		// { 90 * 60,  90, 2 },
	// },
	// HARD
	// {
		// { 45 * 60,  75, 3 },
		// { 60 * 60, 100, 3 },
		// { 90 * 60, 125, 3 },
		// {120 * 60, 150, 3 },
	// },
// };

// static const TGuildMissionTier s_boss_tiers[3][4] =
// {
	// EASY
	// {
		// { 15 * 60,  20, 1 },
		// { 30 * 60,  40, 1 },
		// { 45 * 60,  60, 1 },
		// { 60 * 60,  80, 1 },
	// },
	// MEDIUM
	// {
		// { 30 * 60,  60, 2 },
		// { 45 * 60,  80, 2 },
		// { 60 * 60, 100, 2 },
		// { 90 * 60, 125, 2 },
	// },
	// HARD
	// {
		// { 45 * 60, 100, 3 },
		// { 60 * 60, 150, 3 },
		// { 90 * 60, 200, 3 },
		// {120 * 60, 250, 3 },
	// },
// };

// static const TGuildMissionTier s_dungeon_tiers[3][4] =
// {
	// EASY
	// {
		// { 15 * 60,  5, 1 },
		// { 30 * 60, 10, 1 },
		// { 45 * 60, 15, 1 },
		// { 60 * 60, 20, 1 },
	// },
	// MEDIUM
	// {
		// { 30 * 60, 15, 2 },
		// { 45 * 60, 20, 2 },
		// { 60 * 60, 30, 2 },
		// { 90 * 60, 40, 2 },
	// },
	// HARD
	// {
		// { 45 * 60, 30, 3 },
		// { 60 * 60, 45, 3 },
		// { 90 * 60, 60, 3 },
		// {120 * 60, 75, 3 },
	// },
// };
