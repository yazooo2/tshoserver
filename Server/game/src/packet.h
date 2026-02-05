//source server/game/src/packet.h
#ifndef __INC_PACKET_H__
#define __INC_PACKET_H__

#ifdef USE_OFFLINESHOP_SEARCH_V2
#include <tuple>
#endif

enum
{
	HEADER_CG_LOGIN						= 1,
	HEADER_CG_ATTACK					= 2,
	HEADER_CG_CHAT						= 3,
	HEADER_CG_CHARACTER_CREATE			= 4,
	HEADER_CG_CHARACTER_DELETE			= 5,
	HEADER_CG_CHARACTER_SELECT			= 6,
	HEADER_CG_MOVE						= 7,
	HEADER_CG_SYNC_POSITION				= 8,
	//HEADER_CG_DIRECT_ENTER			= 9,
	HEADER_CG_ENTERGAME					= 10,

	HEADER_CG_ITEM_USE				= 11,
	HEADER_CG_ITEM_DROP				= 12,
	HEADER_CG_ITEM_MOVE				= 13,
	//HEADER_BLANK14				= 14,
	HEADER_CG_ITEM_PICKUP			= 15,
	HEADER_CG_QUICKSLOT_ADD			= 16,
	HEADER_CG_QUICKSLOT_DEL			= 17,
	HEADER_CG_QUICKSLOT_SWAP		= 18,
	HEADER_CG_WHISPER				= 19,
	HEADER_CG_ITEM_DROP2			= 20,

#ifdef ENABLE_DESTROY_DROP_SYSTEM
	HEADER_CG_ITEM_DESTROY			= 21,
#endif

	//HEADER_BLANK22				= 22,
	//HEADER_BLANK22				= 23,
	//HEADER_BLANK24				= 24,
	//HEADER_BLANK25				= 25,
	
	HEADER_CG_ON_CLICK				= 26,
	HEADER_CG_EXCHANGE				= 27,
	HEADER_CG_CHARACTER_POSITION	= 28,
	HEADER_CG_SCRIPT_ANSWER			= 29,
	HEADER_CG_QUEST_INPUT_STRING	= 30,
	HEADER_CG_QUEST_CONFIRM			= 31,
	
	//HEADER_BLANK32				= 32,
	//HEADER_BLANK33				= 33,
	//HEADER_BLANK34				= 34,
	//HEADER_BLANK35				= 35,
	//HEADER_BLANK36				= 36,
	//HEADER_BLANK37				= 37,
	//HEADER_BLANK38				= 38,
	//HEADER_BLANK39				= 39,
	//HEADER_BLANK40				= 40,
	//HEADER_CG_PVP					= 41,
	//HEADER_BLANK42				= 42,
	//HEADER_BLANK43				= 43,
	//HEADER_BLANK44				= 44,
	//HEADER_BLANK45				= 45,
	//HEADER_BLANK46				= 46,
	//HEADER_BLANK47				= 47,
	//HEADER_BLANK48				= 48,
	//HEADER_BLANK49				= 49,
	
	HEADER_CG_SHOP					= 50,
	HEADER_CG_FLY_TARGETING			= 51,
	HEADER_CG_USE_SKILL				= 52,
	HEADER_CG_ADD_FLY_TARGETING		= 53,
	HEADER_CG_SHOOT					= 54,
	HEADER_CG_MYSHOP				= 55,

#ifdef __SKILL_COLOR_SYSTEM__
	HEADER_CG_SKILL_COLOR			= 58,
#endif
	//HEADER_BLANK59				= 59,
	HEADER_CG_ITEM_USE_TO_ITEM		= 60,
	HEADER_CG_TARGET			 	= 61,
	
	//HEADER_BLANK62				= 62,
	//HEADER_BLANK63				= 63,
	HEADER_CG_TEXT					= 64,	// @ ·Î ½ÃÀÛµÇ¸é ÅØ½ºÆ®¸¦ ÆÄ½ÌÇÑ´Ù.
	
	HEADER_CG_WARP					= 65,
	HEADER_CG_SCRIPT_BUTTON			= 66,
	HEADER_CG_MESSENGER				= 67,
	
	//HEADER_BLANK68				= 68,
	
	HEADER_CG_MALL_CHECKOUT			= 69,
	HEADER_CG_SAFEBOX_CHECKIN		= 70,	// ¾ÆÀÌÅÛÀ» Ã¢°í¿¡ ³Ö†š´Â´Ù.
	HEADER_CG_SAFEBOX_CHECKOUT		= 71,	// ¾ÆÀÌÅÛÀ» Ã¢°í·Î ºÎÅÍ »©¿Â´Ù.

	HEADER_CG_PARTY_INVITE			= 72,
	HEADER_CG_PARTY_INVITE_ANSWER	= 73,
	HEADER_CG_PARTY_REMOVE			= 74,
	HEADER_CG_PARTY_SET_STATE		= 75,
	HEADER_CG_PARTY_USE_SKILL		= 76,
	HEADER_CG_SAFEBOX_ITEM_MOVE		= 77,
	HEADER_CG_PARTY_PARAMETER		= 78,
	
	//HEADER_BLANK68				= 79,
	
	HEADER_CG_GUILD					= 80,
	HEADER_CG_ANSWER_MAKE_GUILD		= 81,
	HEADER_CG_FISHING				= 82,
	HEADER_CG_ITEM_GIVE				= 83,

	//HEADER_BLANK84				= 84,
	//HEADER_BLANK85				= 85,
	//HEADER_BLANK86				= 86,
	//HEADER_BLANK87				= 87,
	//HEADER_BLANK88				= 88,
	//HEADER_BLANK89				= 89,
	
	HEADER_CG_EMPIRE				= 90,

	//HEADER_BLANK91				= 91,
	//HEADER_BLANK92				= 92,
	//HEADER_BLANK93				= 93,
	//HEADER_BLANK94				= 94,
	//HEADER_BLANK95				= 95,
	
	HEADER_CG_REFINE				= 96,

	//HEADER_BLANK97				= 97,
	//HEADER_BLANK98				= 98,
	//HEADER_BLANK99				= 99,
	
	HEADER_CG_MARK_LOGIN			= 100,
	HEADER_CG_MARK_CRCLIST			= 101,
	HEADER_CG_MARK_UPLOAD			= 102,
	HEADER_CG_MARK_IDXLIST			= 104,

	HEADER_CG_HACK					= 105,
	HEADER_CG_CHANGE_NAME			= 106,
    //HEADER_CG_SMS                 = 107,
    //HEADER_CG_CHINA_MATRIX_CARD   = 108,
	HEADER_CG_LOGIN2				= 109,
	HEADER_CG_DUNGEON				= 110,
	HEADER_CG_LOGIN3				= 111,

	HEADER_CG_GUILD_SYMBOL_UPLOAD	= 112,
	HEADER_CG_SYMBOL_CRC			= 113,

	// SCRIPT_SELECT_ITEM
	HEADER_CG_SCRIPT_SELECT_ITEM	= 114,
	// END_OF_SCRIPT_SELECT_ITEM
	
	//HEADER_CG_LOGIN4				= 115,
	HEADER_CG_OLD_OPENID			= 116,
	
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	HEADER_CG_CHANGE_LOOK			= 117,
#endif
	HEADER_CG_ACCE					= 118,
	HEADER_CG_PET					= 119,

#ifdef ENABLE_IKASHOP_RENEWAL
	HEADER_CG_NEW_OFFLINESHOP		= 120,
#endif

#ifdef __ATTR_SWITCH_SYSTEM__
	HEADER_CG_SWITCHBOT 			= 171,
#endif

	//HEADER_CG_ROULETTE				= 200,

	//HEADER_CG_RUNUP_MATRIX_ANSWER               = 201,
	
	//HEADER_CG_NEWCIBN_PASSPOD_ANSWER			= 202,

	//NOTE : ÀÌ·± °³XXX Á¤¸» ÀÌ°Å Packet¼³°èÇÑ »ç¶÷Àº ´©±¸³Ä. ÀÌ·¸°Ô ÄÚµùÇÏ°í ¹äÀÌ ³Ñ¾î°¡³ª.
	//enumÀ» º°µµ·Î ±¸º°À» ÇÏ´ø°¡. ¾Æ´Ô namepsace·Î ±¸º°À» ÇÏ´ø°¡..
	//Á¤¸» packet generator±îÁö´Â ¹Ù¶óÁöµµ ¾Ê´Â´Ù. ÀÌ·± ¾¾XX
	//ÀÌ·¯´Ù°¡ ¼ýÀÚ °ãÄ¡¸é ´©°¡ Ã¥ÀÓÁö´Âµ¥???
	//HEADER_CG_HS_ACK				= 203,
	//HEADER_CG_XTRAP_ACK				= 204,

	HEADER_CG_DRAGON_SOUL_REFINE			= 205,
	HEADER_CG_STATE_CHECKER					= 206,

	HEADER_CG_SET_PASTILLE					= 207,
	HEADER_CG_CHEAT_INJECTION				= 208,
	// HEADER_CG_UNUSED						= 208,
	// HEADER_CG_UNUSED						= 209,
	// HEADER_CG_UNUSED						= 210,
	// HEADER_CG_UNUSED						= 211,
	// HEADER_CG_UNUSED						= 212,
	// HEADER_CG_UNUSED						= 213,
	// HEADER_CG_UNUSED						= 214,
	// HEADER_CG_UNUSED						= 215,
	// HEADER_CG_UNUSED						= 216,
	// HEADER_CG_UNUSED						= 217,
	// HEADER_CG_UNUSED						= 218,
	// HEADER_CG_UNUSED						= 219,
#ifdef ENABLE_GAYA_SYSTEM
	HEADER_CG_GAYA_SYSTEM 				= 220,
#endif	
	// HEADER_CG_UNUSED						= 221,
	// HEADER_CG_UNUSED						= 222,
	// HEADER_CG_UNUSED						= 223,
	// HEADER_CG_UNUSED						= 224,
	// HEADER_CG_UNUSED						= 225,
	// HEADER_CG_UNUSED						= 226,
	// HEADER_CG_UNUSED						= 227,
	// HEADER_CG_UNUSED						= 228,
#ifdef ENABLE_CUBE_RENEWAL_WORLDARD
	HEADER_CG_CUBE_RENEWAL 						= 229,
#endif

#if defined(__BL_OFFICIAL_LOOT_FILTER__)
	HEADER_CG_LOOT_FILTER = 230,
#endif
	HEADER_CG_KEY_AGREEMENT			= 0xfb, // _IMPROVED_PACKET_ENCRYPTION_
	HEADER_CG_TIME_SYNC				= 0xfc,
	HEADER_CG_CLIENT_VERSION		= 0xfd,
	HEADER_CG_CLIENT_VERSION2		= 0xf1,

	HEADER_CG_MOUNT_UPGRADE_OPEN	= 242, // 242
	HEADER_CG_MOUNT_UPGRADE_FEED	= 243, // 243
	HEADER_CG_MOUNT_UPGRADE_LEVELUP	= 244, // 244

	HEADER_CG_PONG					= 0xfe,
	HEADER_CG_HANDSHAKE				= 0xff,

	/********************************************************/

	HEADER_GC_CHARACTER_ADD			= 1,
	HEADER_GC_CHARACTER_DEL			= 2,
	HEADER_GC_MOVE					= 3,
	HEADER_GC_CHAT					= 4,
	HEADER_GC_SYNC_POSITION			= 5,
	HEADER_GC_LOGIN_SUCCESS			= 6,
	HEADER_GC_LOGIN_FAILURE			= 7,
	HEADER_GC_CHARACTER_CREATE_SUCCESS		= 8,
	HEADER_GC_CHARACTER_CREATE_FAILURE		= 9,
	HEADER_GC_CHARACTER_DELETE_SUCCESS		= 10,
	HEADER_GC_CHARACTER_DELETE_WRONG_SOCIAL_ID	= 11,

	//HEADER_GC_ATTACK				= 12,
	HEADER_GC_STUN					= 13,
	HEADER_GC_DEAD					= 14,

	HEADER_GC_MAIN_CHARACTER_OLD		= 15,
	HEADER_GC_CHARACTER_POINTS			= 16,
	HEADER_GC_CHARACTER_POINT_CHANGE		= 17,
	HEADER_GC_CHANGE_SPEED			= 18,
	HEADER_GC_CHARACTER_UPDATE			= 19,

	HEADER_GC_ITEM_DEL				= 20,
	HEADER_GC_ITEM_SET				= 21,
	
	HEADER_GC_ITEM_USE				= 22,
	HEADER_GC_ITEM_DROP				= 23,
	//HEADER_GC_CHARACTER_UPDATE_NEW	= 24,
	HEADER_GC_ITEM_UPDATE			= 25,

	HEADER_GC_ITEM_GROUND_ADD			= 26,
	HEADER_GC_ITEM_GROUND_DEL			= 27,

	HEADER_GC_QUICKSLOT_ADD			= 28,
	HEADER_GC_QUICKSLOT_DEL			= 29,
	HEADER_GC_QUICKSLOT_SWAP			= 30,

	HEADER_GC_ITEM_OWNERSHIP			= 31,
	HEADER_GC_LOGIN_SUCCESS_NEWSLOT	= 32,
	//HEADER_GC_ITEM_UNBIND_TIME	= 33,
	HEADER_GC_WHISPER				= 34,
	//HEADER_GC_ALERT				= 35,
	
	HEADER_GC_MOTION				= 36,
	// HEADER_GC_UNUSED 			= 37,

	HEADER_GC_SHOP					= 38,
	HEADER_GC_SHOP_SIGN				= 39,

	HEADER_GC_DUEL_START			= 40,
	HEADER_GC_PVP					= 41,
	HEADER_GC_EXCHANGE				= 42,
	HEADER_GC_CHARACTER_POSITION	= 43,

	HEADER_GC_PING					= 44,
	
	HEADER_GC_SCRIPT				= 45,
	HEADER_GC_QUEST_CONFIRM			= 46,

#ifdef ENABLE_EVENT_MANAGER
	HEADER_GC_EVENT_MANAGER = 50,
#endif

#ifdef __BUFFI_SUPPORT__
	HEADER_GC_BUFFI_SKILL = 51,
#endif

#ifdef __SEND_TARGET_INFO__
	HEADER_GC_TARGET_INFO			= 58,
	HEADER_CG_TARGET_INFO_LOAD		= 59,
#endif

	HEADER_GC_MOUNT					= 61,
	HEADER_GC_OWNERSHIP				= 62,
	HEADER_GC_TARGET			 	= 63,
	HEADER_GC_WARP					= 65,
#ifdef ENABLE_NEW_DETAILS_GUI
	HEADER_GC_KILL_LOG				= 68,
#endif
	HEADER_GC_ADD_FLY_TARGETING		= 69,
	
	HEADER_GC_CREATE_FLY			= 70,
	HEADER_GC_FLY_TARGETING			= 71,
	HEADER_GC_SKILL_LEVEL_OLD		= 72,
	// HEADER_GC_UNUSED 			= 73,
	HEADER_GC_MESSENGER				= 74,
	HEADER_GC_GUILD					= 75,
	HEADER_GC_SKILL_LEVEL			= 76,

	HEADER_GC_PARTY_INVITE			= 77,
	HEADER_GC_PARTY_ADD				= 78,
	HEADER_GC_PARTY_UPDATE			= 79,
	HEADER_GC_PARTY_REMOVE			= 80,
	
	HEADER_GC_QUEST_INFO				= 81,
	HEADER_GC_REQUEST_MAKE_GUILD		= 82,
	HEADER_GC_PARTY_PARAMETER			= 83,
	// HEADER_GC_UNUSED					= 84,
	
	HEADER_GC_SAFEBOX_SET				= 85,
	HEADER_GC_SAFEBOX_DEL				= 86,
	HEADER_GC_SAFEBOX_WRONG_PASSWORD	= 87,
	HEADER_GC_SAFEBOX_SIZE				= 88,

	HEADER_GC_FISHING					= 89,

	HEADER_GC_EMPIRE					= 90,

	HEADER_GC_PARTY_LINK				= 91,
	HEADER_GC_PARTY_UNLINK				= 92,
#ifdef ENABLE_ITEMSHOP
	HEADER_GC_ITEMSHOP = 93,
#endif
	HEADER_GC_REFINE_INFORMATION_OLD	= 95,
	// HEADER_GC_OBSERVER_ADD			= 96,
	// HEADER_GC_OBSERVER_REMOVE		= 97,
	// HEADER_GC_OBSERVER_MOVE			= 98,
	HEADER_GC_VIEW_EQUIP				= 99,

	HEADER_GC_MARK_BLOCK				= 100,
	// HEADER_GC_MARK_DIFF_DATA			= 101,
	HEADER_GC_MARK_IDXLIST				= 102,
#ifdef ENABLE_MINIMAP_DUNGEONINFO
	HEADER_GC_MINIMAP_DUNGEONINFO		= 103,
#endif

	HEADER_GC_PRIVEMPIRE				= 104,
	// HEADER_GC_SLOW_TIMER				= 105,
	HEADER_GC_TIME						= 106,
	HEADER_GC_CHANGE_NAME				= 107,
	
	// HEADER_GC_UNUSED					= 108,
	// HEADER_GC_UNUSED					= 109,
	
	HEADER_GC_DUNGEON					= 110,

	HEADER_GC_WALK_MODE					= 111,
	HEADER_GC_SKILL_GROUP				= 112,
	HEADER_GC_MAIN_CHARACTER			= 113,

	HEADER_GC_SEPCIAL_EFFECT			= 114,
	HEADER_GC_NPC_POSITION				= 115,

	HEADER_GC_MATRIX_CARD				= 116,
	// HEADER_GC_UNUSED					= 117,
	HEADER_GC_LOGIN_KEY					= 118,
	
	HEADER_GC_REFINE_INFORMATION		= 119,
	// HEADER_GC_CHARACTER_ADD2 		= 120,
	HEADER_GC_CHANNEL					= 121,
	
	HEADER_GC_MALL_OPEN					= 122,
	
	// 122 HEADER_GC_MALL_OPEN
	HEADER_GC_TARGET_UPDATE				= 123,
	HEADER_GC_TARGET_DELETE				= 124,
	HEADER_GC_TARGET_CREATE				= 125,

	HEADER_GC_AFFECT_ADD				= 126,
	HEADER_GC_AFFECT_REMOVE				= 127,

	HEADER_GC_MALL_SET					= 128,
	HEADER_GC_MALL_DEL					= 129,

	HEADER_GC_LAND_LIST					= 130,
	HEADER_GC_LOVER_INFO				= 131,
	HEADER_GC_LOVE_POINT_UPDATE			= 132,

	HEADER_GC_SYMBOL_DATA				= 133,

	// MINING
	HEADER_GC_DIG_MOTION				= 134,
	// END_OF_MINING

	HEADER_GC_DAMAGE_INFO         	  	= 135,
	HEADER_GC_CHAR_ADDITIONAL_INFO		= 136,

	// SUPPORT_BGM
	HEADER_GC_MAIN_CHARACTER3_BGM		= 137,
	HEADER_GC_MAIN_CHARACTER4_BGM_VOL	= 138,
	// END_OF_SUPPORT_BGM

	// HEADER_GC_UNUSED					= 139,
	// HEADER_GC_UNUSED					= 140,
	// HEADER_GC_UNUSED					= 141,
	// HEADER_GC_UNUSED					= 142,
	// HEADER_GC_UNUSED					= 143,
	// HEADER_GC_UNUSED					= 144,
	// HEADER_GC_UNUSED					= 145,
	// HEADER_GC_UNUSED					= 146,
	// HEADER_GC_UNUSED					= 147,
	// HEADER_GC_UNUSED					= 148,
	// HEADER_GC_UNUSED					= 149,
	
	HEADER_GC_AUTH_SUCCESS				= 150,

	HEADER_GC_PANAMA_PACK				= 151,

	//HYBRID CRYPT
	HEADER_GC_HYBRIDCRYPT_KEYS			= 152,
	HEADER_GC_HYBRIDCRYPT_SDB			= 153, // SDB means Supplmentary Data Blocks
	//HYBRID CRYPT

	// HEADER_GC_AUTH_SUCCESS_OPENID	= 154,
	//HEADER_GC_OLD_OPENID 				= 154,
	
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	HEADER_GC_CHANGE_LOOK_OK			= 155,
#endif

	HEADER_GC_ACCE						= 157,
	HEADER_GC_PET						= 158,

	// HEADER_GC_UNUSED					= 159,
#ifdef __ATTR_SWITCH_SYSTEM__
	HEADER_GC_SWITCHBOT 				= 171,
#endif
HEADER_GC_HWID						= 190,
	// ROULETTE
	HEADER_GC_ROULETTE					= 200, 
	// END_ROULETTE			
	
	// HEADER_GC_RUNUP_MATRIX_QUIZ		= 201,
	//HEADER_GC_REQUEST_PASSPOD			= 202,
	//HEADER_GC_REQUEST_PASSPOD_FAILED	= 203,

	//HEADER_GC_HS_REQUEST				= 204,
	//HEADER_GC_XTRAP_CS1_REQUEST		= 205,
	// HEADER_GC_UNUSED					= 206,
	// HEADER_GC_UNUSED					= 207,

	HEADER_GC_SPECIFIC_EFFECT			= 208,

	HEADER_GC_DRAGON_SOUL_REFINE		= 209,
	HEADER_GC_RESPOND_CHANNELSTATUS		= 210,

#ifdef __RANKING_SYSTEM__
	HEADER_GC_RANKING_UPDATE			= 211, 
#endif

#ifdef ENABLE_DS_SET
	HEADER_GC_DS_TABLE					= 212,
#endif

	// HEADER_GC_WIKI						= 215, -> Déclarer dans ../../common/in_game_wiki.h

#ifdef ENABLE_SHOW_CHEST_DROP
	HEADER_GC_CHEST_DROP_INFO			= 219,
#endif

#ifdef ENABLE_IKASHOP_RENEWAL
	HEADER_GC_NEW_OFFLINESHOP			= 222,
#endif

#ifdef ENABLE_CUBE_RENEWAL_WORLDARD
	HEADER_GC_CUBE_RENEWAL 				= 229,
#endif
#if defined(__BL_OFFICIAL_LOOT_FILTER__)
	HEADER_GC_LOOT_FILTER = 240,
#endif
	HEADER_GC_WORLDBOSS_DMG				= 241,

	HEADER_GC_MOUNT_UPGRADE_INFO		= 0xf5,
	HEADER_GC_MOUNT_UPGRADE_RESULT		= 0xf6,

	HEADER_GC_KEY_AGREEMENT_COMPLETED 	= 0xfa, // _IMPROVED_PACKET_ENCRYPTION_
	HEADER_GC_KEY_AGREEMENT				= 0xfb, // _IMPROVED_PACKET_ENCRYPTION_
	HEADER_GC_TIME_SYNC					= 0xfc,
	HEADER_GC_PHASE						= 0xfd,
	HEADER_GC_BINDUDP					= 0xfe,
	HEADER_GC_HANDSHAKE					= 0xff,

	/////////////////////////////////////////////////////////////////////////////

	HEADER_GG_LOGIN							= 1,
	HEADER_GG_LOGOUT						= 2,
	HEADER_GG_RELAY							= 3,
	HEADER_GG_NOTICE						= 4,
	HEADER_GG_SHUTDOWN						= 5,
	HEADER_GG_GUILD							= 6,
	HEADER_GG_DISCONNECT					= 7,	// ´©±º°¡ÀÇ Á¢¼ÓÀ» °­Á¦·Î ²÷À» ¶§
	HEADER_GG_SHOUT							= 8,
	HEADER_GG_SETUP							= 9,
	HEADER_GG_MESSENGER_ADD    				= 10,
	HEADER_GG_MESSENGER_REMOVE              = 11,
	HEADER_GG_FIND_POSITION					= 12,
	HEADER_GG_WARP_CHARACTER				= 13,
	HEADER_GG_MESSENGER_MOBILE				= 14,
	HEADER_GG_GUILD_WAR_ZONE_MAP_INDEX		= 15,
	HEADER_GG_TRANSFER						= 16,
	HEADER_GG_XMAS_WARP_SANTA				= 17,
	HEADER_GG_XMAS_WARP_SANTA_REPLY			= 18,
	HEADER_GG_RELOAD_CRC_LIST				= 19,
	HEADER_GG_LOGIN_PING					= 20,
	HEADER_GG_CHECK_CLIENT_VERSION			= 21,
	HEADER_GG_BLOCK_CHAT					= 22,
	HEADER_GG_BLOCK_EXCEPTION				= 24,
	HEADER_GG_SIEGE							= 25,
	HEADER_GG_MONARCH_NOTICE				= 26,
	HEADER_GG_MONARCH_TRANSFER				= 27,
	HEADER_GG_CHECK_AWAKENESS				= 29,
#ifdef __ATTR_SWITCH_SYSTEM__
	HEADER_GG_SWITCHBOT 					= 35,
#endif

#ifdef ENABLE_REWARD_SYSTEM
	HEADER_GG_REWARD_INFO = 41,
#endif

	HEADER_GG_VOTE4BUFF = 45,
	HEADER_GG_GUILD_MISSION = 46,


};

#pragma pack(1)
typedef struct SPacketGGSetup
{
	BYTE	bHeader;
	WORD	wPort;
	BYTE	bChannel;
} TPacketGGSetup;

typedef struct SPacketGGLogin
{
	BYTE	bHeader;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
	DWORD	dwPID;
	BYTE	bEmpire;
	int	lMapIndex;
	BYTE	bChannel;
} TPacketGGLogin;

typedef struct SPacketGGLogout
{
	BYTE	bHeader;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
} TPacketGGLogout;

typedef struct SPacketGGRelay
{
	BYTE	bHeader;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
	int	lSize;
} TPacketGGRelay;

typedef struct SPacketGGNotice
{
	BYTE	bHeader;
	int	lSize;
} TPacketGGNotice;

typedef struct SPacketGGMonarchNotice
{
	BYTE	bHeader;
	BYTE	bEmpire;
	int	lSize;
} TPacketGGMonarchNotice;

//FORKED_ROAD
typedef struct SPacketGGForkedMapInfo
{
	BYTE	bHeader;
	BYTE	bPass;
	BYTE	bSungzi;
} TPacketGGForkedMapInfo;
//END_FORKED_ROAD
typedef struct SPacketGGShutdown
{
	BYTE	bHeader;
} TPacketGGShutdown;

typedef struct SPacketGGGuild
{
	BYTE	bHeader;
	BYTE	bSubHeader;
	DWORD	dwGuild;
} TPacketGGGuild;

enum
{
	GUILD_SUBHEADER_GG_CHAT,
	GUILD_SUBHEADER_GG_SET_MEMBER_COUNT_BONUS,
};

typedef struct SPacketGGGuildChat
{
	BYTE	bHeader;
	BYTE	bSubHeader;
	DWORD	dwGuild;
	char	szText[CHAT_MAX_LEN + 1];
} TPacketGGGuildChat;

typedef struct SPacketGGParty
{
	BYTE	header;
	BYTE	subheader;
	DWORD	pid;
	DWORD	leaderpid;
} TPacketGGParty;

enum
{
	PARTY_SUBHEADER_GG_CREATE,
	PARTY_SUBHEADER_GG_DESTROY,
	PARTY_SUBHEADER_GG_JOIN,
	PARTY_SUBHEADER_GG_QUIT,
};

typedef struct SPacketGGDisconnect
{
	BYTE	bHeader;
	char	szLogin[LOGIN_MAX_LEN + 1];
} TPacketGGDisconnect;

typedef struct SPacketGGShout
{
	BYTE	bHeader;
	BYTE	bEmpire;
	char	szText[CHAT_MAX_LEN + 1];
} TPacketGGShout;

typedef struct SPacketGGXmasWarpSanta
{
	BYTE	bHeader;
	BYTE	bChannel;
	int	lMapIndex;
} TPacketGGXmasWarpSanta;

typedef struct SPacketGGXmasWarpSantaReply
{
	BYTE	bHeader;
	BYTE	bChannel;
} TPacketGGXmasWarpSantaReply;

typedef struct SMessengerData
{
	char        szMobile[MOBILE_MAX_LEN + 1];
} TMessengerData;

typedef struct SPacketGGMessenger
{   
	BYTE        bHeader;
	char        szAccount[CHARACTER_NAME_MAX_LEN + 1];
	char        szCompanion[CHARACTER_NAME_MAX_LEN + 1];
} TPacketGGMessenger;

typedef struct SPacketGGMessengerMobile
{   
	BYTE        bHeader;
	char        szName[CHARACTER_NAME_MAX_LEN + 1];
	char        szMobile[MOBILE_MAX_LEN + 1];
} TPacketGGMessengerMobile;

typedef struct SPacketGGFindPosition
{
	BYTE header;
	DWORD dwFromPID; // Àú À§Ä¡·Î ¿öÇÁÇÏ·Á´Â »ç¶÷
	DWORD dwTargetPID; // Ã£´Â »ç¶÷
} TPacketGGFindPosition;

typedef struct SPacketGGWarpCharacter
{
	BYTE header;
	DWORD pid;
	int x;
	int y;
#ifdef __RENEWAL_WARP__
	DWORD mapIndex;
	WORD port;
#endif
} TPacketGGWarpCharacter;

//  HEADER_GG_GUILD_WAR_ZONE_MAP_INDEX	    = 15,

typedef struct SPacketGGGuildWarMapIndex
{
	BYTE bHeader;
	DWORD dwGuildID1;
	DWORD dwGuildID2;
	int lMapIndex;
} TPacketGGGuildWarMapIndex;

typedef struct SPacketGGTransfer
{
	BYTE	bHeader;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
	int	lX, lY;
#ifdef __RENEWAL_WARP__
	DWORD mapIndex;
	WORD port;
#endif
} TPacketGGTransfer;

typedef struct SPacketGGLoginPing
{
	BYTE	bHeader;
	char	szLogin[LOGIN_MAX_LEN + 1];
} TPacketGGLoginPing;

typedef struct SPacketGGBlockChat
{
	BYTE	bHeader;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
	int	lBlockDuration;
} TPacketGGBlockChat;

typedef struct SPacketGGGuildMission
{
	BYTE  header;      // HEADER_GG_GUILD_MISSION
	BYTE  action;      // GG_GUILD_MISSION_*

	DWORD guild_id;

	DWORD stamp;       // time(NULL) (monotonic par core suffit)
	BYTE  type;
	BYTE  diff;
	BYTE  tier;

	BYTE  active;
	BYTE  completed;
	BYTE  rewardClaimed;

	DWORD targetCount;
	DWORD progress;

	DWORD startTime;
	DWORD durationSec;
	DWORD endTime;

	DWORD rewardGuildCoin;

	DWORD lastResetDay;
	DWORD targetVnum;
} TPacketGGGuildMission;

enum
{
	GG_GUILD_MISSION_START  = 1,
	GG_GUILD_MISSION_UPDATE = 2,
	GG_GUILD_MISSION_CANCEL = 3,
	GG_GUILD_MISSION_RESET  = 4,
	GG_GUILD_MISSION_EXPIRE = 5,
	GG_GUILD_MISSION_CLAIM  = 6,
};
/* Å¬¶óÀÌ¾ðÆ® Ãø¿¡¼­ º¸³»´Â ÆÐÅ¶ */

typedef struct command_text
{
	BYTE	bHeader;
} TPacketCGText;

typedef struct command_mount_upgrade_open
{
	BYTE	bHeader;
} TPacketCGMountUpgradeOpen;

typedef struct command_mount_upgrade_feed
{
	BYTE	bHeader;
} TPacketCGMountUpgradeFeed;

typedef struct command_mount_upgrade_levelup
{
	BYTE	bHeader;
} TPacketCGMountUpgradeLevelUp;

typedef struct packet_mount_upgrade_info
{
	BYTE	bHeader;
	BYTE	bLevel;
	int		iExp;
	int		iExpNeed;
	int64_t	llYangReq;
	int		iFodderReq;
	int		iGayaReq;
	int64_t	llMyYang;
	int		iMyGaya;
} TPacketGCMountUpgradeInfo;

typedef struct packet_mount_upgrade_result
{
	BYTE	bHeader;
	BYTE	bSuccess;
} TPacketGCMountUpgradeResult;


/* ·Î±×ÀÎ (1) */
typedef struct command_handshake
{
	BYTE	bHeader;
	DWORD	dwHandshake;
	DWORD	dwTime;
	int	lDelta;
} TPacketCGHandshake;

typedef struct command_login
{
	BYTE	header;
	char	login[LOGIN_MAX_LEN + 1];
	char	passwd[PASSWD_MAX_LEN + 1];
} TPacketCGLogin;

typedef struct command_login2
{
	BYTE	header;
	char	login[LOGIN_MAX_LEN + 1];
	DWORD	dwLoginKey;
	DWORD	adwClientKey[4];
} TPacketCGLogin2;

typedef struct command_login3
{
	BYTE	header;
	char	login[LOGIN_MAX_LEN + 1];
	char	passwd[PASSWD_MAX_LEN + 1];
	DWORD	adwClientKey[4];
	char hwid[HWID_MAX_NUM + 1];
#ifdef __CLIENT_VERSION__
	DWORD version;
#endif
} TPacketCGLogin3;

typedef struct packet_login_key
{
	BYTE	bHeader;
	DWORD	dwLoginKey;
} TPacketGCLoginKey;

typedef struct command_player_select
{
	BYTE	header;
	BYTE	index;
} TPacketCGPlayerSelect;

typedef struct command_player_delete
{
	BYTE	header;
	BYTE	index;
	char	private_code[8];
} TPacketCGPlayerDelete;

typedef struct command_player_create
{
	BYTE        header;
	BYTE        index;
	char        name[CHARACTER_NAME_MAX_LEN + 1];
	WORD        job;
	BYTE	shape;
	BYTE	Con;
	BYTE	Int;
	BYTE	Str;
	BYTE	Dex;
} TPacketCGPlayerCreate;

typedef struct command_player_create_success
{
	BYTE		header;
	BYTE		bAccountCharacterIndex;
	TSimplePlayer	player;
} TPacketGCPlayerCreateSuccess;

// °ø°Ý
typedef struct command_attack
{
	BYTE	bHeader;
	BYTE	bType;
	DWORD	dwVID;
	BYTE	bCRCMagicCubeProcPiece;
	BYTE	bCRCMagicCubeFilePiece;
} TPacketCGAttack;

enum EMoveFuncType
{
	FUNC_WAIT,
	FUNC_MOVE,
	FUNC_ATTACK,
	FUNC_COMBO,
	FUNC_MOB_SKILL,
	_FUNC_SKILL,
	FUNC_MAX_NUM,
	FUNC_SKILL = 0x80,
};

// ÀÌµ¿
typedef struct command_move
{
	BYTE	bHeader;
	BYTE	bFunc;
	BYTE	bArg;
	BYTE	bRot;
	int	lX;
	int	lY;
	DWORD	dwTime;
} TPacketCGMove;

typedef struct command_sync_position_element
{
	DWORD	dwVID;
	int	lX;
	int	lY;
} TPacketCGSyncPositionElement;

// À§Ä¡ µ¿±âÈ­
typedef struct command_sync_position	// °¡º¯ ÆÐÅ¶
{
	BYTE	bHeader;
	WORD	wSize;
} TPacketCGSyncPosition;

/* Ã¤ÆÃ (3) */
typedef struct command_chat	// °¡º¯ ÆÐÅ¶
{
	BYTE	header;
	WORD	size;
	BYTE	type;
} TPacketCGChat;

/* ±Ó¼Ó¸» */
typedef struct command_whisper
{
	BYTE	bHeader;
	WORD	wSize;
	char 	szNameTo[CHARACTER_NAME_MAX_LEN + 1];
} TPacketCGWhisper;

typedef struct command_entergame
{
	BYTE	header;
} TPacketCGEnterGame;

typedef struct command_item_use
{
	BYTE 	header;
	TItemPos 	Cell;
} TPacketCGItemUse;

typedef struct command_item_use_to_item
{
	BYTE	header;
	TItemPos	Cell;
	TItemPos	TargetCell;
} TPacketCGItemUseToItem;

typedef struct command_item_drop
{
	BYTE 	header;
	TItemPos 	Cell;
	DWORD	gold;
} TPacketCGItemDrop;

typedef struct command_item_drop2
{
	BYTE 	header;
	TItemPos 	Cell;
	DWORD	gold;
	WORD	count;
} TPacketCGItemDrop2;

#ifdef ENABLE_DESTROY_DROP_SYSTEM
typedef struct command_item_destroy
{
	BYTE		header;
	TItemPos	Cell;
} TPacketCGItemDestroy;
#endif

typedef struct command_item_move
{
	BYTE 	header;
	TItemPos	Cell;
	TItemPos	CellTo;
	WORD	count;
} TPacketCGItemMove;

typedef struct command_item_pickup
{
	BYTE 	header;
	DWORD	vid;
} TPacketCGItemPickup;

typedef struct command_quickslot_add
{
	BYTE	header;
	BYTE	pos;
	TQuickslot	slot;
} TPacketCGQuickslotAdd;

typedef struct command_quickslot_del
{
	BYTE	header;
	BYTE	pos;
} TPacketCGQuickslotDel;

typedef struct command_quickslot_swap
{
	BYTE	header;
	BYTE	pos;
	BYTE	change_pos;
} TPacketCGQuickslotSwap;

#if defined(__BL_OFFICIAL_LOOT_FILTER__)
typedef struct SPacketCGLootFilter
{
	BYTE		header;
	BYTE		settings[ELootFilter::LOOT_FILTER_SETTINGS_MAX];
} TPacketCGLootFilter;

typedef struct SPacketGCLootFilter
{
	BYTE		header;
	bool		enable;
	DWORD		vid;
} TPacketGCLootFilter;
#endif

enum
{
	SHOP_SUBHEADER_CG_END,
	SHOP_SUBHEADER_CG_BUY,
	SHOP_SUBHEADER_CG_SELL,
	SHOP_SUBHEADER_CG_SELL2,
};

typedef struct command_shop_buy
{
	WORD	count;
} TPacketCGShopBuy;

typedef struct command_shop_sell
{
	BYTE	pos;
	WORD	count;
} TPacketCGShopSell;

typedef struct command_shop
{
	BYTE	header;
	BYTE	subheader;
} TPacketCGShop;

typedef struct command_on_click
{
	BYTE	header;
	DWORD	vid;
} TPacketCGOnClick;

enum
{
	EXCHANGE_SUBHEADER_CG_START,	/* arg1 == vid of target character */
	EXCHANGE_SUBHEADER_CG_ITEM_ADD,	/* arg1 == position of item */
	EXCHANGE_SUBHEADER_CG_ITEM_DEL,	/* arg1 == position of item */
	EXCHANGE_SUBHEADER_CG_ELK_ADD,	/* arg1 == amount of gold */
	EXCHANGE_SUBHEADER_CG_ACCEPT,	/* arg1 == not used */
	EXCHANGE_SUBHEADER_CG_CANCEL,	/* arg1 == not used */
};

typedef struct command_exchange
{
	BYTE	header;
	BYTE	sub_header;
	long long	arg1;
	BYTE	arg2;
	TItemPos	Pos;
} TPacketCGExchange;

typedef struct command_position
{
	BYTE	header;
	BYTE	position;
} TPacketCGPosition;

typedef struct command_script_answer
{
	BYTE	header;
	BYTE	answer;
	//char	file[32 + 1];
	//BYTE	answer[16 + 1];
} TPacketCGScriptAnswer;


typedef struct command_script_button
{
	BYTE        header;
	unsigned int	idx;
} TPacketCGScriptButton;

typedef struct command_quest_input_string
{
	BYTE header;
	char msg[64+1];
} TPacketCGQuestInputString;

typedef struct command_quest_confirm
{
	BYTE header;
	BYTE answer;
	DWORD requestPID;
} TPacketCGQuestConfirm;

/*
 * ¼­¹ö Ãø¿¡¼­ º¸³»´Â ÆÐÅ¶ 
 */
typedef struct packet_quest_confirm
{
	BYTE header;
	char msg[64+1]; 
	int timeout;
	DWORD requestPID;
} TPacketGCQuestConfirm;

typedef struct packet_handshake
{
	BYTE	bHeader;
	DWORD	dwHandshake;
	DWORD	dwTime;
	int	lDelta;
} TPacketGCHandshake;

enum EPhase
{
	PHASE_CLOSE,
	PHASE_HANDSHAKE,
	PHASE_LOGIN,
	PHASE_SELECT,
	PHASE_LOADING,
	PHASE_GAME,
	PHASE_DEAD,

	PHASE_CLIENT_CONNECTING,
	PHASE_DBCLIENT,
	PHASE_P2P,
	PHASE_AUTH,
};

typedef struct packet_phase
{
	BYTE	header;
	BYTE	phase;
} TPacketGCPhase;

typedef struct packet_bindudp
{
	BYTE	header;
	DWORD	addr;
	WORD	port;
} TPacketGCBindUDP;

enum
{
	LOGIN_FAILURE_ALREADY	= 1,
	LOGIN_FAILURE_ID_NOT_EXIST	= 2,
	LOGIN_FAILURE_WRONG_PASS	= 3,
	LOGIN_FAILURE_FALSE		= 4,
	LOGIN_FAILURE_NOT_TESTOR	= 5,
	LOGIN_FAILURE_NOT_TEST_TIME	= 6,
	LOGIN_FAILURE_FULL		= 7
};

typedef struct packet_login_success
{
	BYTE		bHeader;
	TSimplePlayer	players[PLAYER_PER_ACCOUNT];
	DWORD		guild_id[PLAYER_PER_ACCOUNT];
	char		guild_name[PLAYER_PER_ACCOUNT][GUILD_NAME_MAX_LEN+1];

	DWORD		handle;
	DWORD		random_key;
} TPacketGCLoginSuccess;

typedef struct packet_auth_success
{
	BYTE	bHeader;
	DWORD	dwLoginKey;
	BYTE	bResult;
} TPacketGCAuthSuccess;

typedef struct packet_login_failure
{
	BYTE	header;
	char	szStatus[ACCOUNT_STATUS_MAX_LEN + 1];
} TPacketGCLoginFailure;

typedef struct packet_create_failure
{
	BYTE	header;
	BYTE	bType;
} TPacketGCCreateFailure;

enum
{
	ADD_CHARACTER_STATE_DEAD		= (1 << 0),
	ADD_CHARACTER_STATE_SPAWN		= (1 << 1),
	ADD_CHARACTER_STATE_GUNGON		= (1 << 2),
	ADD_CHARACTER_STATE_KILLER		= (1 << 3),
	ADD_CHARACTER_STATE_PARTY		= (1 << 4),
};

enum ECharacterEquipmentPart
{
	CHR_EQUIPPART_ARMOR,
	CHR_EQUIPPART_WEAPON,
	CHR_EQUIPPART_HEAD,
	CHR_EQUIPPART_HAIR,
	CHR_EQUIPPART_ACCE,
	CHR_EQUIPPART_NUM,
};

#ifdef __ITEM_SHINING__
enum EShiningParts
{
	CHR_SHINING_WEAPON_1,
	CHR_SHINING_ARMOR_1,
	CHR_SHINING_SPECIAL,
	CHR_SHINING_NUM,
};
#endif

typedef struct packet_add_char
{
	BYTE	header;
	DWORD	dwVID;

	float	angle;
	int	x;
	int	y;
	int	z;

	BYTE	bType;
	WORD	wRaceNum;
	BYTE	bMovingSpeed;
	BYTE	bAttackSpeed;

	BYTE	bStateFlag;
	DWORD	dwAffectFlag[2];	// È¿°ú
	BYTE    bLevel;
	DWORD	dwScale;
} TPacketGCCharacterAdd;

typedef struct packet_char_additional_info
{
	BYTE    header;
	DWORD   dwVID;
	char    name[CHARACTER_NAME_MAX_LEN + 1];
	DWORD    adwPart[CHR_EQUIPPART_NUM];
#ifdef __ITEM_SHINING__
	DWORD	adwShining[CHR_SHINING_NUM];
#endif
	BYTE	bEmpire;
	DWORD   dwGuildID;
	short	sAlignment;
	BYTE	bPKMode;
	DWORD	dwMountVnum;
#ifdef __SKILL_COLOR_SYSTEM__
	DWORD	dwSkillColor[ESkillColorLength::MAX_SKILL_COUNT + ESkillColorLength::MAX_BUFF_COUNT][ESkillColorLength::MAX_EFFECT_COUNT];
#endif
} TPacketGCCharacterAdditionalInfo;

/*
   typedef struct packet_update_char_old
   {
   BYTE	header;
   DWORD	dwVID;

   WORD        awPart[CHR_EQUIPPART_NUM];
   BYTE	bMovingSpeed;
   BYTE	bAttackSpeed;

   BYTE	bStateFlag;
   DWORD	dwAffectFlag[2];

   DWORD	dwGuildID;
   short	sAlignment;
   BYTE	bPKMode;
   DWORD	dwMountVnum;
   } TPacketGCCharacterUpdateOld;
 */

typedef struct packet_update_char
{
	BYTE	header;
	DWORD	dwVID;

	DWORD       adwPart[CHR_EQUIPPART_NUM];
#ifdef __ITEM_SHINING__
	DWORD	adwShining[CHR_SHINING_NUM];
#endif
	BYTE	bMovingSpeed;
	BYTE	bAttackSpeed;

	BYTE	bStateFlag;
	DWORD	dwAffectFlag[2];

	DWORD	dwGuildID;
	short	sAlignment;
	DWORD	dwLevel;
	BYTE	bPKMode;
	DWORD	dwMountVnum;
#ifdef __SKILL_COLOR_SYSTEM__
	DWORD	dwSkillColor[ESkillColorLength::MAX_SKILL_COUNT + ESkillColorLength::MAX_BUFF_COUNT][ESkillColorLength::MAX_EFFECT_COUNT];
#endif
	//WORD	wRaceNum;
} TPacketGCCharacterUpdate;

typedef struct packet_del_char
{
	BYTE	header;
	DWORD	id;
} TPacketGCCharacterDelete;

typedef struct packet_chat	// °¡º¯ ÆÐÅ¶
{
	BYTE	header;
	WORD	size;
	BYTE	type;
	DWORD	id;
	BYTE	bEmpire;
} TPacketGCChat;

typedef struct packet_whisper	// °¡º¯ ÆÐÅ¶
{
	BYTE	bHeader;
	WORD	wSize;
	BYTE	bType;
	char	szNameFrom[CHARACTER_NAME_MAX_LEN + 1];
} TPacketGCWhisper;

typedef struct packet_main_character
{
	BYTE        header;
	DWORD	dwVID;
	WORD	wRaceNum;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
	int	lx, ly, lz;
	BYTE	empire;
	BYTE	skill_group;
} TPacketGCMainCharacter;

// SUPPORT_BGM
typedef struct packet_main_character3_bgm
{
	enum
	{
		MUSIC_NAME_LEN = 24,
	};

	BYTE    header;
	DWORD	dwVID;
	WORD	wRaceNum;
	char	szChrName[CHARACTER_NAME_MAX_LEN + 1];
	char	szBGMName[MUSIC_NAME_LEN + 1];
	int	lx, ly, lz;
	BYTE	empire;
	BYTE	skill_group;
} TPacketGCMainCharacter3_BGM;

typedef struct packet_main_character4_bgm_vol
{
	enum
	{
		MUSIC_NAME_LEN = 24,
	};

	BYTE    header;
	DWORD	dwVID;
	WORD	wRaceNum;
	char	szChrName[CHARACTER_NAME_MAX_LEN + 1];
	char	szBGMName[MUSIC_NAME_LEN + 1];
	float	fBGMVol;
	int	lx, ly, lz;
	BYTE	empire;
	BYTE	skill_group;
} TPacketGCMainCharacter4_BGM_VOL;
// END_OF_SUPPORT_BGM

typedef struct packet_points
{
	BYTE	header;
	long long	points[POINT_MAX_NUM];
} TPacketGCPoints;

typedef struct packet_skill_level
{
	BYTE		bHeader;
	TPlayerSkill	skills[SKILL_MAX_NUM];
} TPacketGCSkillLevel;

typedef struct packet_point_change
{
	int		header;
	DWORD	dwVID;
	BYTE	type;
	long long	amount;
	long long	value;
} TPacketGCPointChange;

typedef struct packet_stun
{
	BYTE	header;
	DWORD	vid;
} TPacketGCStun;

typedef struct packet_dead
{
	BYTE	header;
	DWORD	vid;
} TPacketGCDead;

struct TPacketGCItemDelDeprecated
{
	BYTE	header;
	TItemPos Cell;
	DWORD	vnum;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	DWORD	changeLookVnum;
#endif
	WORD	count;
	int	alSockets[ITEM_SOCKET_MAX_NUM];
	TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
	
	BYTE color;
};

typedef struct packet_item_set
{
	BYTE	header;
	TItemPos Cell;
	DWORD	vnum;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	DWORD	changeLookVnum;
#endif
	WORD	count;
	DWORD	flags;
	DWORD	anti_flags;
	bool	highlight;
	int	alSockets[ITEM_SOCKET_MAX_NUM];
	TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
	BYTE color;
} TPacketGCItemSet;

typedef struct packet_item_del
{
	BYTE	header;
	BYTE	pos;
} TPacketGCItemDel;

struct packet_item_use
{
	BYTE	header;
	TItemPos Cell;
	DWORD	ch_vid;
	DWORD	victim_vid;
	DWORD	vnum;
};

struct packet_item_move
{
	BYTE	header;
	TItemPos Cell;
	TItemPos CellTo;
};

typedef struct packet_item_update
{
	BYTE	header;
	TItemPos Cell;
	WORD	count;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	DWORD	changeLookVnum;
#endif
	int	alSockets[ITEM_SOCKET_MAX_NUM];
	TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
	BYTE color;
} TPacketGCItemUpdate;

typedef struct packet_item_ground_add
{
	BYTE	bHeader;
	int 	x, y, z;
	DWORD	dwVID;
	DWORD	dwVnum;
	DWORD	dwCount;
} TPacketGCItemGroundAdd;

typedef struct packet_item_ownership
{
	BYTE	bHeader;
	DWORD	dwVID;
	char	szName[CHARACTER_NAME_MAX_LEN + 1];
} TPacketGCItemOwnership;

typedef struct packet_item_ground_del
{
	BYTE	bHeader;
	DWORD	dwVID;
} TPacketGCItemGroundDel;

struct packet_quickslot_add
{
	BYTE	header;
	BYTE	pos;
	TQuickslot	slot;
};

struct packet_quickslot_del
{
	BYTE	header;
	BYTE	pos;
};

struct packet_quickslot_swap
{
	BYTE	header;
	BYTE	pos;
	BYTE	pos_to;
};

struct packet_motion
{
	BYTE	header;
	DWORD	vid;
	DWORD	victim_vid;
	WORD	motion;
};

enum EPacketShopSubHeaders
{
	SHOP_SUBHEADER_GC_START,
	SHOP_SUBHEADER_GC_END,
	SHOP_SUBHEADER_GC_UPDATE_ITEM,
	SHOP_SUBHEADER_GC_UPDATE_PRICE,
	SHOP_SUBHEADER_GC_OK,
	SHOP_SUBHEADER_GC_NOT_ENOUGH_MONEY,
	SHOP_SUBHEADER_GC_SOLDOUT,
	SHOP_SUBHEADER_GC_INVENTORY_FULL,
	SHOP_SUBHEADER_GC_INVALID_POS,
	SHOP_SUBHEADER_GC_SOLD_OUT,
	SHOP_SUBHEADER_GC_START_EX,
	SHOP_SUBHEADER_GC_NOT_ENOUGH_MONEY_EX,
#if defined(ENABLE_RENEWAL_SHOPEX)
	SHOP_SUBHEADER_GC_NOT_ENOUGH_ITEM,
	SHOP_SUBHEADER_GC_NOT_ENOUGH_EXP,
#endif
};

struct packet_shop_item
{
	DWORD		vnum;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	DWORD		changeLookVnum;
#endif
	long long	price;
	WORD		count;
	BYTE		display_pos;
	int	alSockets[ITEM_SOCKET_MAX_NUM];
	TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
#if defined(ENABLE_RENEWAL_SHOPEX)
	BYTE 	price_type;
	DWORD 	price_vnum;
	packet_shop_item() : price_type(SHOPEX_GOLD), price_vnum(0) {
		memset(&alSockets, 0, sizeof(alSockets));
		memset(&aAttr, 0, sizeof(aAttr));
	}
#endif
};

typedef struct packet_shop_start
{
	DWORD   owner_vid;
	struct packet_shop_item	items[SHOP_HOST_ITEM_MAX_NUM];
} TPacketGCShopStart;

typedef struct packet_shop_start_ex // ´ÙÀ½¿¡ TSubPacketShopTab* shop_tabs ÀÌ µû¶ó¿È.
{
	typedef struct sub_packet_shop_tab 
	{
		char name[SHOP_TAB_NAME_MAX];
		BYTE coin_type;
		packet_shop_item items[SHOP_HOST_ITEM_MAX_NUM];
	} TSubPacketShopTab;
	DWORD owner_vid;
	BYTE shop_tab_count;
} TPacketGCShopStartEx;

typedef struct packet_shop_update_item
{
	BYTE			pos;
	struct packet_shop_item	item;
} TPacketGCShopUpdateItem;

typedef struct packet_shop_update_price
{
	long long	iPrice;
} TPacketGCShopUpdatePrice;

typedef struct packet_shop	// °¡º¯ ÆÐÅ¶
{
	BYTE        header;
	WORD	size; 
	BYTE        subheader;
} TPacketGCShop;

struct packet_exchange
{
	BYTE	header;
	BYTE	sub_header;
	BYTE	is_me;
	long long	arg1;	// vnum
	TItemPos	arg2;	// cell
	DWORD	arg3;	// count
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	DWORD	arg4;
#endif
	int	alSockets[ITEM_SOCKET_MAX_NUM];
	TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
};

enum EPacketTradeSubHeaders
{
	EXCHANGE_SUBHEADER_GC_START,	/* arg1 == vid */
	EXCHANGE_SUBHEADER_GC_ITEM_ADD,	/* arg1 == vnum  arg2 == pos  arg3 == count */
	EXCHANGE_SUBHEADER_GC_ITEM_DEL,
	EXCHANGE_SUBHEADER_GC_GOLD_ADD,	/* arg1 == gold */
	EXCHANGE_SUBHEADER_GC_ACCEPT,	/* arg1 == accept */
	EXCHANGE_SUBHEADER_GC_END,		/* arg1 == not used */
	EXCHANGE_SUBHEADER_GC_ALREADY,	/* arg1 == not used */
	EXCHANGE_SUBHEADER_GC_LESS_GOLD,	/* arg1 == not used */
};

struct packet_position
{
	BYTE	header;
	DWORD	vid;
	BYTE	position;
};

typedef struct packet_ping
{
	BYTE	header;
} TPacketGCPing;

struct packet_script
{
	BYTE	header;
	WORD	size;
	BYTE	skin;
	WORD	src_size;
};

typedef struct packet_change_speed
{
	BYTE		header;
	DWORD		vid;
	WORD		moving_speed;
} TPacketGCChangeSpeed;

struct packet_mount
{
	BYTE	header;
	DWORD	vid;
	DWORD	mount_vid;
	BYTE	pos;
	DWORD	x, y;
};

typedef struct packet_move
{	
	BYTE		bHeader;
	BYTE		bFunc;
	BYTE		bArg;
	BYTE		bRot;
	DWORD		dwVID;
	int		lX;
	int		lY;
	DWORD		dwTime;
	DWORD		dwDuration;
} TPacketGCMove;

// ¼ÒÀ¯±Ç
typedef struct packet_ownership
{
	BYTE		bHeader;
	DWORD		dwOwnerVID;
	DWORD		dwVictimVID;
} TPacketGCOwnership;

// À§Ä¡ µ¿±âÈ­ ÆÐÅ¶ÀÇ bCount ¸¸Å­ ºÙ´Â ´ÜÀ§
typedef struct packet_sync_position_element
{
	DWORD	dwVID;
	int	lX;
	int	lY;
} TPacketGCSyncPositionElement;

// À§Ä¡ µ¿±âÈ­
typedef struct packet_sync_position	// °¡º¯ ÆÐÅ¶
{
	BYTE	bHeader;
	WORD	wSize;	// °³¼ö = (wSize - sizeof(TPacketGCSyncPosition)) / sizeof(TPacketGCSyncPositionElement) 
} TPacketGCSyncPosition;

typedef struct packet_fly
{
	BYTE	bHeader;
	BYTE	bType;
	DWORD	dwStartVID;
	DWORD	dwEndVID;
} TPacketGCCreateFly;

typedef struct command_fly_targeting
{
	BYTE		bHeader;
	DWORD		dwTargetVID;
	int		x, y;
} TPacketCGFlyTargeting;

typedef struct packet_fly_targeting
{
	BYTE		bHeader;
	DWORD		dwShooterVID;
	DWORD		dwTargetVID;
	int		x, y;
} TPacketGCFlyTargeting;

typedef struct packet_shoot
{
	BYTE		bHeader;
	BYTE		bType;
} TPacketCGShoot;

typedef struct packet_duel_start
{
	BYTE	header;
	WORD	wSize;	// DWORD°¡ ¸î°³? °³¼ö = (wSize - sizeof(TPacketGCPVPList)) / 4
} TPacketGCDuelStart;

enum EPVPModes
{
	PVP_MODE_NONE,
	PVP_MODE_AGREE,
	PVP_MODE_FIGHT,
	PVP_MODE_REVENGE
};

typedef struct packet_pvp
{
	BYTE        bHeader;
	DWORD       dwVIDSrc;
	DWORD       dwVIDDst;
	BYTE        bMode;	// 0 ÀÌ¸é ²û, 1ÀÌ¸é ÄÔ
} TPacketGCPVP;

typedef struct command_use_skill
{
	BYTE	bHeader;
	DWORD	dwVnum;
	DWORD	dwVID;
#if defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_USE_SKILLS_RENEWED)
	bool	bFromAutoHunt;
#endif
} TPacketCGUseSkill;

typedef struct command_target
{
	BYTE	header;
	DWORD	dwVID;
} TPacketCGTarget;

typedef struct packet_target
{
	BYTE	header;
	DWORD	dwVID;
	BYTE	bHPPercent;
#ifdef __VIEW_TARGET_DECIMAL_HP__
	int		iMinHP;
	int		iMaxHP;
#endif
	BYTE bElement[MOB_ATT_MAX_NUM];
} TPacketGCTarget;

#ifdef __SEND_TARGET_INFO__
typedef struct packet_target_info
{
	BYTE	header;
	DWORD	dwVID;
	DWORD	race;
	DWORD	dwVnum;
	WORD	count;
	DWORD	rarity;
} TPacketGCTargetInfo;

typedef struct packet_target_info_load
{
	BYTE header;
	DWORD dwVID;
} TPacketCGTargetInfoLoad;
#endif

typedef struct packet_warp
{
	BYTE	bHeader;
	int	lX;
	int	lY;
	int	lAddr;
	WORD	wPort;

} TPacketGCWarp;

typedef struct command_warp
{
	BYTE	bHeader;
} TPacketCGWarp;

struct packet_quest_info
{
	BYTE header;
#ifdef ENABLE_LARGE_DYNAMIC_PACKETS
	int size;
#else
	WORD size;
#endif
	WORD index;
#ifdef __QUEST_RENEWAL__
	WORD c_index;
#endif
	BYTE flag;
};

enum 
{
	MESSENGER_SUBHEADER_GC_LIST,
	MESSENGER_SUBHEADER_GC_LOGIN,
	MESSENGER_SUBHEADER_GC_LOGOUT,
	MESSENGER_SUBHEADER_GC_INVITE,
	MESSENGER_SUBHEADER_GC_MOBILE
};

typedef struct packet_messenger
{
	BYTE header;
	WORD size;
	BYTE subheader;
} TPacketGCMessenger;

typedef struct packet_messenger_guild_list
{
	BYTE connected;
	BYTE length;
	//char login[LOGIN_MAX_LEN+1];
} TPacketGCMessengerGuildList;

typedef struct packet_messenger_guild_login
{
	BYTE length;
	//char login[LOGIN_MAX_LEN+1];
} TPacketGCMessengerGuildLogin;

typedef struct packet_messenger_guild_logout
{
	BYTE length;

	//char login[LOGIN_MAX_LEN+1];
} TPacketGCMessengerGuildLogout;

typedef struct packet_messenger_list_offline
{
	BYTE connected; // always 0
	BYTE length;
} TPacketGCMessengerListOffline;

typedef struct packet_messenger_list_online
{
	BYTE connected; // always 1
	BYTE length;
} TPacketGCMessengerListOnline;

enum 
{
	MESSENGER_SUBHEADER_CG_ADD_BY_VID,
	MESSENGER_SUBHEADER_CG_ADD_BY_NAME,
	MESSENGER_SUBHEADER_CG_REMOVE,
	MESSENGER_SUBHEADER_CG_INVITE_ANSWER,
};

typedef struct command_messenger
{
	BYTE header;
	BYTE subheader;
} TPacketCGMessenger;

typedef struct command_messenger_add_by_vid
{
	DWORD vid;
} TPacketCGMessengerAddByVID;

typedef struct command_messenger_add_by_name
{
	BYTE length;
	//char login[LOGIN_MAX_LEN+1];
} TPacketCGMessengerAddByName;

typedef struct command_messenger_remove
{
	char login[LOGIN_MAX_LEN+1];
	//DWORD account;
} TPacketCGMessengerRemove;

typedef struct command_safebox_checkout
{
	BYTE	bHeader;
	BYTE	bSafePos;
	TItemPos	ItemPos;
} TPacketCGSafeboxCheckout;

typedef struct command_safebox_checkin
{
	BYTE	bHeader;
	BYTE	bSafePos;
	TItemPos	ItemPos;
} TPacketCGSafeboxCheckin;

#ifdef ENABLE_CHANGE_LOOK_SYSTEM
///////////////////////////////////////////////////////////////////////////////////
// CHANGE LOOK

enum {
	CHANGELOOK_SUBHEADER_CG_CHECKIN,
	CHANGELOOK_SUBHEADER_CG_CHECKOUT,
	CHANGELOOK_SUBHEADER_CG_CLEAR,
	CHANGELOOK_SUBHEADER_CG_ACCEPT,
	CHANGELOOK_SUBHEADER_CG_STATUS,
	CHANGELOOK_SUBHEADER_CG_FREE_PASS,
	CHANGELOOK_SUBHEADER_CG_FREE_PASS_CHECK_OUT,
};

typedef struct command_changelook
{
	BYTE header;
	BYTE subheader;
} TPacketCGChangeLook;

typedef struct command_send_change_look_checkin
{
	TItemPos srcItem;
	int dstSlot;
} TPacketCGChangeLookCheckIn;

typedef struct command_send_change_look_free_item
{
	TItemPos slot;
} TPacketCGChangeLookFreePass;

typedef struct command_send_change_look_checkout
{
	int dstSlot;
} TPacketCGChangeLookCheckOut;

typedef struct command_send_change_look_status
{
	bool isOpen;
} TPacketCGChangeLookStatus;

typedef struct command_send_change_look_ok
{
	BYTE bHeader;
} TPacketGCChangeLookOK;
#endif

///////////////////////////////////////////////////////////////////////////////////
// Party

typedef struct command_party_parameter
{
	BYTE	bHeader;
	BYTE	bDistributeMode;
} TPacketCGPartyParameter;

typedef struct paryt_parameter
{
	BYTE	bHeader;
	BYTE	bDistributeMode;
} TPacketGCPartyParameter;

typedef struct packet_party_add
{
	BYTE	header;
	DWORD	pid;
	char	name[CHARACTER_NAME_MAX_LEN+1];
} TPacketGCPartyAdd;

typedef struct command_party_invite
{
	BYTE	header;
	DWORD	vid;
} TPacketCGPartyInvite;

typedef struct packet_party_invite
{
	BYTE	header;
	DWORD	leader_vid;
} TPacketGCPartyInvite;

typedef struct command_party_invite_answer
{
	BYTE	header;
	DWORD	leader_vid;
	BYTE	accept;
} TPacketCGPartyInviteAnswer;

typedef struct packet_party_update
{
	BYTE	header;
	DWORD	pid;
	BYTE	role;
	BYTE	percent_hp;
	short	affects[7];
} TPacketGCPartyUpdate;

typedef struct packet_party_remove
{
	BYTE header;
	DWORD pid;
} TPacketGCPartyRemove;

typedef struct packet_party_link
{
	BYTE header;
	DWORD pid;
	DWORD vid;
} TPacketGCPartyLink;

typedef struct packet_party_unlink
{
	BYTE header;
	DWORD pid;
	DWORD vid;
} TPacketGCPartyUnlink;

typedef struct command_party_remove
{
	BYTE header;
	DWORD pid;
} TPacketCGPartyRemove;

typedef struct command_party_set_state
{
	BYTE header;
	DWORD pid;
	BYTE byRole;
	BYTE flag;
} TPacketCGPartySetState;

enum 
{
	PARTY_SKILL_HEAL = 1,
	PARTY_SKILL_WARP = 2
};

typedef struct command_party_use_skill
{
	BYTE header;
	BYTE bySkillIndex;
	DWORD vid;
} TPacketCGPartyUseSkill;

typedef struct packet_safebox_size
{
	BYTE bHeader;
	BYTE bSize;
} TPacketCGSafeboxSize;

typedef struct packet_safebox_wrong_password
{
	BYTE	bHeader;
} TPacketCGSafeboxWrongPassword;

typedef struct command_empire
{
	BYTE	bHeader;
	BYTE	bEmpire;
} TPacketCGEmpire;

typedef struct packet_empire
{
	BYTE	bHeader;
	BYTE	bEmpire;
} TPacketGCEmpire;

enum
{
	SAFEBOX_MONEY_STATE_SAVE,
	SAFEBOX_MONEY_STATE_WITHDRAW,
};

typedef struct command_safebox_money
{
	BYTE        bHeader;
	BYTE        bState;
	int	lMoney;
} TPacketCGSafeboxMoney;

typedef struct packet_safebox_money_change
{
	BYTE	bHeader;
	int	lMoney;
} TPacketGCSafeboxMoneyChange;

// Guild

enum
{
	GUILD_SUBHEADER_GC_LOGIN,
	GUILD_SUBHEADER_GC_LOGOUT,
	GUILD_SUBHEADER_GC_LIST,
	GUILD_SUBHEADER_GC_GRADE,
	GUILD_SUBHEADER_GC_ADD,
	GUILD_SUBHEADER_GC_REMOVE,
	GUILD_SUBHEADER_GC_GRADE_NAME,
	GUILD_SUBHEADER_GC_GRADE_AUTH,
	GUILD_SUBHEADER_GC_INFO,
	GUILD_SUBHEADER_GC_COMMENTS,
	GUILD_SUBHEADER_GC_CHANGE_EXP,
	GUILD_SUBHEADER_GC_CHANGE_MEMBER_GRADE,
	GUILD_SUBHEADER_GC_SKILL_INFO,
	GUILD_SUBHEADER_GC_CHANGE_MEMBER_GENERAL,
	GUILD_SUBHEADER_GC_GUILD_INVITE,
	GUILD_SUBHEADER_GC_WAR,
	GUILD_SUBHEADER_GC_GUILD_NAME,
	GUILD_SUBHEADER_GC_GUILD_WAR_LIST,
	GUILD_SUBHEADER_GC_GUILD_WAR_END_LIST,
	GUILD_SUBHEADER_GC_WAR_SCORE,
	GUILD_SUBHEADER_GC_MONEY_CHANGE,
	GUILD_SUBHEADER_GC_MISSION_INFO
};

enum GUILD_SUBHEADER_CG
{
	GUILD_SUBHEADER_CG_ADD_MEMBER,
	GUILD_SUBHEADER_CG_REMOVE_MEMBER,
	GUILD_SUBHEADER_CG_CHANGE_GRADE_NAME,
	GUILD_SUBHEADER_CG_CHANGE_GRADE_AUTHORITY,
	GUILD_SUBHEADER_CG_OFFER,
	GUILD_SUBHEADER_CG_POST_COMMENT,
	GUILD_SUBHEADER_CG_DELETE_COMMENT,    
	GUILD_SUBHEADER_CG_REFRESH_COMMENT,
	GUILD_SUBHEADER_CG_CHANGE_MEMBER_GRADE,
	GUILD_SUBHEADER_CG_USE_SKILL,
	GUILD_SUBHEADER_CG_CHANGE_MEMBER_GENERAL,
	GUILD_SUBHEADER_CG_GUILD_INVITE_ANSWER,
	GUILD_SUBHEADER_CG_CHARGE_GSP,
	GUILD_SUBHEADER_CG_DEPOSIT_MONEY,
	GUILD_SUBHEADER_CG_WITHDRAW_MONEY,
};

typedef struct packet_guild
{
	BYTE header;
	WORD size;
	BYTE subheader;
} TPacketGCGuild;

typedef struct packet_guild_name_t
{
	BYTE header;
	WORD size;
	BYTE subheader;
	DWORD	guildID;
	char	guildName[GUILD_NAME_MAX_LEN];
} TPacketGCGuildName;

typedef struct packet_guild_war
{
	DWORD	dwGuildSelf;
	DWORD	dwGuildOpp;
	BYTE	bType;
	BYTE 	bWarState;
} TPacketGCGuildWar;

typedef struct command_guild
{
	BYTE header;
	BYTE subheader;
} TPacketCGGuild;

typedef struct command_guild_answer_make_guild
{
	BYTE header;
	char guild_name[GUILD_NAME_MAX_LEN+1];
} TPacketCGAnswerMakeGuild;

typedef struct command_guild_use_skill
{
	DWORD	dwVnum;
	DWORD	dwPID;
} TPacketCGGuildUseSkill;

typedef struct packet_guild_mission_info
{
	BYTE  byType;       // mission type (metin/elite/boss/dungeon)
	BYTE  byDiff;       // easy/medium/hard
	BYTE  byTier;       // 0..3
	BYTE  bActive;      // 1/0
	BYTE  bCompleted;   // 1/0

	DWORD dwTarget;     // targetCount
	DWORD dwProgress;   // progress
	DWORD dwEndTime;    // epoch seconds (endTime)
	DWORD dwRewardCoin; // reward guild coin
	DWORD dwDailyResetTime; // epoch (secondes) du prochain reset global (00:00)
	
	BYTE  bRewardClaimed;        // 1 si déjà récupérée
	DWORD dwClaimedTypeBits;     // mask des types déjà claim aujourd'hui (bit 0..31)
	DWORD dwClaimedDayYYYYMMDD;  // jour associé au mask
} TPacketGCGuildMissionInfo;
// Guild Mark
typedef struct command_mark_login
{
	BYTE    header;
	DWORD   handle;
	DWORD   random_key;
} TPacketCGMarkLogin;

typedef struct command_mark_upload
{
	BYTE	header;
	DWORD	gid;
	BYTE	image[32*28*4];
} TPacketCGMarkUpload;

typedef struct command_mark_idxlist
{
	BYTE	header;
} TPacketCGMarkIDXList;

typedef struct command_mark_crclist
{
	BYTE	header;
	BYTE	imgIdx;
	DWORD	crclist[80];
} TPacketCGMarkCRCList;

typedef struct packet_mark_idxlist
{
	BYTE    header;
	DWORD	bufSize;
	WORD	count;
	//µÚ¿¡ size * (WORD + WORD)¸¸Å­ µ¥ÀÌÅÍ ºÙÀ½
} TPacketGCMarkIDXList;

typedef struct packet_mark_block
{
	BYTE	header;
	DWORD	bufSize;
	BYTE	imgIdx;
	DWORD	count;
	// µÚ¿¡ 64 x 48 x ÇÈ¼¿Å©±â(4¹ÙÀÌÆ®) = 12288¸¸Å­ µ¥ÀÌÅÍ ºÙÀ½
} TPacketGCMarkBlock;

typedef struct command_symbol_upload
{
	BYTE	header;
	WORD	size;
	DWORD	guild_id;
} TPacketCGGuildSymbolUpload;

typedef struct command_symbol_crc
{
	BYTE header;
	DWORD guild_id;
	DWORD crc;
	DWORD size;
} TPacketCGSymbolCRC;

typedef struct packet_symbol_data
{
	BYTE header;
	WORD size;
	DWORD guild_id;
} TPacketGCGuildSymbolData;

// Fishing

typedef struct command_fishing
{
	BYTE header;
	BYTE dir;
} TPacketCGFishing;

typedef struct packet_fishing
{
	BYTE header;
	BYTE subheader;
	DWORD info;
	BYTE dir;
} TPacketGCFishing;

enum
{
	FISHING_SUBHEADER_GC_START,
	FISHING_SUBHEADER_GC_STOP,
	FISHING_SUBHEADER_GC_REACT,
	FISHING_SUBHEADER_GC_SUCCESS,
	FISHING_SUBHEADER_GC_FAIL,
	FISHING_SUBHEADER_GC_FISH,
};

typedef struct command_give_item
{
	BYTE byHeader;
	DWORD dwTargetVID;
	TItemPos ItemPos;
	BYTE byItemCount;
} TPacketCGGiveItem;

typedef struct SPacketCGHack
{
	BYTE	bHeader;
	char	szBuf[255 + 1];
} TPacketCGHack;

// SubHeader - Dungeon
enum
{
	DUNGEON_SUBHEADER_GC_TIME_ATTACK_START = 0,
	DUNGEON_SUBHEADER_GC_DESTINATION_POSITION = 1,
};

typedef struct packet_dungeon
{
	BYTE bHeader;
	WORD size;
	BYTE subheader;
} TPacketGCDungeon;

typedef struct packet_dungeon_dest_position
{
	int x;
	int y;
} TPacketGCDungeonDestPosition;

typedef struct SPacketCGMyShop
{
	BYTE	bHeader;
	char	szSign[SHOP_SIGN_MAX_LEN + 1];
	BYTE	bCount;
} TPacketCGMyShop;

typedef struct SPacketGCTime
{
	BYTE	bHeader;
	time_t	time;
} TPacketGCTime;

enum
{
	WALKMODE_RUN,
	WALKMODE_WALK,
};

typedef struct SPacketGCWalkMode
{
	BYTE	header;
	DWORD	vid;
	BYTE	mode;
} TPacketGCWalkMode;

typedef struct SPacketGCChangeSkillGroup
{
	BYTE        header;
	BYTE        skill_group;
} TPacketGCChangeSkillGroup;

typedef struct SPacketCGRefine
{
	BYTE	header;
	WORD	pos;
	BYTE	type;
} TPacketCGRefine;

typedef struct SPacketCGRequestRefineInfo
{
	BYTE	header;
	WORD	pos;
} TPacketCGRequestRefineInfo;

typedef struct SPacketGCRefineInformaion
{
	BYTE	header;
	BYTE	type;
	WORD	pos;
	DWORD	src_vnum;
	DWORD	result_vnum;
	BYTE	material_count;
	int		cost; // ¼Ò¿ä ºñ¿ë
	int		prob; // È®·ü
	TRefineMaterial materials[REFINE_MATERIAL_MAX_NUM];
} TPacketGCRefineInformation;

struct TNPCPosition
{
	BYTE bType;
	DWORD dwVnum;
	int x;
	int y;
	DWORD regenTime;
};

typedef struct SPacketGCNPCPosition
{
	BYTE header;
	WORD size;
	WORD count;

	// array of TNPCPosition
} TPacketGCNPCPosition;

typedef struct SPacketGCSpecialEffect
{
	BYTE header;
	BYTE type;
	DWORD vid;
} TPacketGCSpecialEffect;

typedef struct SPacketCGChangeName
{
	BYTE header;
	BYTE index;
	char name[CHARACTER_NAME_MAX_LEN+1];
} TPacketCGChangeName;

typedef struct SPacketGCChangeName
{
	BYTE header;
	DWORD pid;
	char name[CHARACTER_NAME_MAX_LEN+1];
} TPacketGCChangeName;


typedef struct command_client_version
{
	BYTE header;
	char filename[32+1];
	char timestamp[32+1];
} TPacketCGClientVersion;

typedef struct command_client_version2
{
	BYTE header;
	char filename[32+1];
	char timestamp[32+1];
} TPacketCGClientVersion2;

typedef struct packet_channel
{
	BYTE header;
	BYTE channel;
} TPacketGCChannel;

typedef struct pakcet_view_equip
{
	BYTE  header;
	DWORD vid;
	struct {
		DWORD	vnum;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
		DWORD	changeLookVnum;
#endif
		WORD	count;
		int	alSockets[ITEM_SOCKET_MAX_NUM];
		TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
	} equips[WEAR_MAX_NUM];
} TPacketViewEquip;

typedef struct 
{
	DWORD	dwID;
	int	x, y;
	int	width, height;
	DWORD	dwGuildID;
} TLandPacketElement;

typedef struct packet_land_list
{
	BYTE	header;
	WORD	size;
} TPacketGCLandList;

typedef struct
{
	BYTE	bHeader;
	int	lID;
	char	szName[32+1];
	DWORD	dwVID;
	BYTE	bType;
} TPacketGCTargetCreate;

typedef struct
{
	BYTE	bHeader;
	int	lID;
	int	lX, lY;
} TPacketGCTargetUpdate;

typedef struct
{
	BYTE	bHeader;
	int	lID;
} TPacketGCTargetDelete;

typedef struct
{
	BYTE		bHeader;
	TPacketAffectElement elem;
} TPacketGCAffectAdd;

typedef struct
{
	BYTE	bHeader;
	DWORD	dwType;
	BYTE	bApplyOn;
} TPacketGCAffectRemove;

typedef struct packet_lover_info
{
	BYTE header;
	char name[CHARACTER_NAME_MAX_LEN + 1];
	BYTE love_point;
} TPacketGCLoverInfo;

typedef struct packet_love_point_update
{
	BYTE header;
	BYTE love_point;
} TPacketGCLovePointUpdate;

// MINING
typedef struct packet_dig_motion
{
	BYTE header;
	DWORD vid;
	DWORD target_vid;
	BYTE count;
} TPacketGCDigMotion;
// END_OF_MINING

// SCRIPT_SELECT_ITEM
typedef struct command_script_select_item
{
	BYTE header;
	DWORD selection;
} TPacketCGScriptSelectItem;
// END_OF_SCRIPT_SELECT_ITEM

typedef struct packet_damage_info
{
	BYTE header;
	DWORD dwVID;
	BYTE flag;
	int damage;
} TPacketGCDamageInfo;

typedef struct tag_GGSiege
{
	BYTE	bHeader;
	BYTE	bEmpire;
	BYTE	bTowerCount;
} TPacketGGSiege;

typedef struct SPacketGGMonarchTransfer
{
	BYTE	bHeader;
	DWORD	dwTargetPID;
	int	x;
	int	y;
} TPacketMonarchGGTransfer;

typedef struct SPacketGGCheckAwakeness
{
	BYTE bHeader;
} TPacketGGCheckAwakeness;

typedef struct SPacketGCPanamaPack
{
	BYTE	bHeader;
	char	szPackName[256];
	BYTE	abIV[32];
} TPacketGCPanamaPack;

//TODO :  ¾Æ¿ì Â¯³ª..°¡º¯ÆÐÅ¶ »çÀÌÁî ¹Þ¾ÆµéÀÏ¼ö ÀÖ°Ô ÆÐÅ¶ ÇÚµé·¯ Refactoring ÇÏÀÚ. 
typedef struct SPacketGCHybridCryptKeys
{
	SPacketGCHybridCryptKeys() : m_pStream(NULL) {}
	~SPacketGCHybridCryptKeys()
	{
		//GCC ¿¡¼± NULL delete ÇØµµ ±¦Âú³ª? ÀÏ´Ü ¾ÈÀüÇÏ°Ô NULL Ã¼Å© ÇÏÀÚ. ( ±Ùµ¥ ÀÌ°Å C++ Ç¥ÁØ¾Æ´Ï¾ú³ª --a )
		if( m_pStream )
		{
			delete[] m_pStream;
			m_pStream = NULL;
		}
	}
	
	DWORD GetStreamSize()
	{
		return sizeof(bHeader) + sizeof(WORD) + sizeof(int) + KeyStreamLen; 
	}

	BYTE* GetStreamData()
	{
		if( m_pStream )
			delete[] m_pStream;

		uDynamicPacketSize = (WORD)GetStreamSize();
		
		m_pStream = new BYTE[ uDynamicPacketSize ];

		memcpy( m_pStream, &bHeader, 1 );
		memcpy( m_pStream+1, &uDynamicPacketSize, 2 );
		memcpy( m_pStream+3, &KeyStreamLen, 4 );

		if( KeyStreamLen > 0 )
			memcpy( m_pStream+7, pDataKeyStream, KeyStreamLen );

		return m_pStream;
	}

	BYTE	bHeader;
	WORD    uDynamicPacketSize; // ºô¾î¸ÔÀ» Å¬¶ó  DynamicPacketHeader ±¸Á¶¶§¹®¿¡ ¸ÂÃçÁà¾ßÇÑ´Ù -_-;
	int		KeyStreamLen;
	BYTE*   pDataKeyStream;

private:
	BYTE* m_pStream;


} TPacketGCHybridCryptKeys;


typedef struct SPacketGCPackageSDB
{
	SPacketGCPackageSDB() : m_pDataSDBStream(NULL), m_pStream(NULL) {}
	~SPacketGCPackageSDB()
	{
		if( m_pStream )
		{
			delete[] m_pStream;
			m_pStream = NULL;
		}
	}
	
	DWORD GetStreamSize()
	{
		return sizeof(bHeader) + sizeof(WORD) + sizeof(int) + iStreamLen; 
	}

	BYTE* GetStreamData()
	{
		if( m_pStream )
			delete[] m_pStream;

		uDynamicPacketSize =  GetStreamSize();

		m_pStream = new BYTE[ uDynamicPacketSize ];

		memcpy( m_pStream, &bHeader, 1 );
		memcpy( m_pStream+1, &uDynamicPacketSize, 2 );
		memcpy( m_pStream+3, &iStreamLen, 4 );

		if( iStreamLen > 0 )
			memcpy( m_pStream+7, m_pDataSDBStream, iStreamLen );

		return m_pStream;
	}

	BYTE	bHeader;
	WORD    uDynamicPacketSize; // ºô¾î¸ÔÀ» Å¬¶ó  DynamicPacketHeader ±¸Á¶¶§¹®¿¡ ¸ÂÃçÁà¾ßÇÑ´Ù -_-;
	int		iStreamLen;
	BYTE*   m_pDataSDBStream;

private:
	BYTE* m_pStream;


} TPacketGCPackageSDB;

#ifdef _IMPROVED_PACKET_ENCRYPTION_
struct TPacketKeyAgreement
{
	static const int MAX_DATA_LEN = 256;
	BYTE bHeader;
	WORD wAgreedLength;
	WORD wDataLength;
	BYTE data[MAX_DATA_LEN];
};

struct TPacketKeyAgreementCompleted
{
	BYTE bHeader;
	BYTE data[3]; // dummy (not used)
};

#endif // _IMPROVED_PACKET_ENCRYPTION_

#define MAX_EFFECT_FILE_NAME 128
typedef struct SPacketGCSpecificEffect
{
	BYTE header;
	DWORD vid;
	char effect_file[MAX_EFFECT_FILE_NAME];
} TPacketGCSpecificEffect;

// ¿ëÈ¥¼®
enum EDragonSoulRefineWindowRefineType
{
	DragonSoulRefineWindow_UPGRADE,
	DragonSoulRefineWindow_IMPROVEMENT,
	DragonSoulRefineWindow_REFINE,
};

enum EPacketCGDragonSoulSubHeaderType
{
	DS_SUB_HEADER_OPEN,
	DS_SUB_HEADER_CLOSE,
	DS_SUB_HEADER_DO_REFINE_GRADE,
	DS_SUB_HEADER_DO_REFINE_STEP,
	DS_SUB_HEADER_DO_REFINE_STRENGTH,
	DS_SUB_HEADER_REFINE_FAIL,
	DS_SUB_HEADER_REFINE_FAIL_MAX_REFINE,
	DS_SUB_HEADER_REFINE_FAIL_INVALID_MATERIAL,
	DS_SUB_HEADER_REFINE_FAIL_NOT_ENOUGH_MONEY,
	DS_SUB_HEADER_REFINE_FAIL_NOT_ENOUGH_MATERIAL,
	DS_SUB_HEADER_REFINE_FAIL_TOO_MUCH_MATERIAL,
	DS_SUB_HEADER_REFINE_SUCCEED,
};
typedef struct SPacketCGDragonSoulRefine
{
	SPacketCGDragonSoulRefine() : header (HEADER_CG_DRAGON_SOUL_REFINE)
	{}
	BYTE header;
	BYTE bSubType;
	TItemPos ItemGrid[DRAGON_SOUL_REFINE_GRID_SIZE];
} TPacketCGDragonSoulRefine;

typedef struct SPacketGCDragonSoulRefine
{
	SPacketGCDragonSoulRefine() : header(HEADER_GC_DRAGON_SOUL_REFINE)
	{}
	BYTE header;
	BYTE bSubType;
	TItemPos Pos;
} TPacketGCDragonSoulRefine;

typedef struct SPacketCGStateCheck
{
	BYTE header;
	DWORD key;	
	DWORD index;
} TPacketCGStateCheck;

typedef struct SPacketGCStateCheck
{
	BYTE header;
	DWORD key;
	DWORD index;
	unsigned char state;
} TPacketGCStateCheck;

#ifdef ENABLE_DS_SET
typedef struct STPacketDSTable {
	BYTE	bHeader;
	int		iType, iApplyCount, iBasicApplyValue[255], iAditionalApplyValue[255];
	float	fWeight;
} TPacketDSTable;
#endif

#ifdef __SKILL_COLOR_SYSTEM__
typedef struct packet_skill_color
{
	BYTE		bheader;
	BYTE		skill;
	DWORD		col1;
	DWORD		col2;
	DWORD		col3;
	DWORD		col4;
	DWORD		col5;
} TPacketCGSkillColor;
#endif

#ifdef __ATTR_SWITCH_SYSTEM__
struct TPacketGGSwitchbot
{
	BYTE bHeader;
	WORD wPort;
	TSwitchbotTable table;

	TPacketGGSwitchbot() : bHeader(HEADER_GG_SWITCHBOT), wPort(0)
	{
		table = {};
	}
};

enum ECGSwitchbotSubheader
{
	SUBHEADER_CG_SWITCHBOT_START,
	SUBHEADER_CG_SWITCHBOT_STOP,
};

struct TPacketCGSwitchbot
{
	BYTE header;
	int size;
	BYTE subheader;
	BYTE slot;
	DWORD tryCount;
	bool bAllowReSwitch;
};

enum EGCSwitchbotSubheader
{
	SUBHEADER_GC_SWITCHBOT_UPDATE,
	SUBHEADER_GC_SWITCHBOT_UPDATE_ITEM,
	SUBHEADER_GC_SWITCHBOT_SEND_ATTRIBUTE_INFORMATION,
};

struct TPacketGCSwitchbot
{
	BYTE header;
	int size;
	BYTE subheader;
	BYTE slot;
};

struct TSwitchbotUpdateItem
{
	BYTE slot;
	BYTE vnum;
	WORD count;
	int alSockets[ITEM_SOCKET_MAX_NUM];
	TPlayerItemAttribute aAttr[ITEM_ATTRIBUTE_MAX_NUM];
};
#endif

#ifdef ENABLE_CUBE_RENEWAL_WORLDARD

enum
{
	CUBE_RENEWAL_SUB_HEADER_OPEN_RECEIVE,
	CUBE_RENEWAL_SUB_HEADER_CLEAR_DATES_RECEIVE,
	CUBE_RENEWAL_SUB_HEADER_DATES_RECEIVE,
	CUBE_RENEWAL_SUB_HEADER_DATES_LOADING,

	CUBE_RENEWAL_SUB_HEADER_MAKE_ITEM,
	CUBE_RENEWAL_SUB_HEADER_CLOSE,
};

typedef struct  packet_send_cube_renewal
{
	BYTE header;
	BYTE subheader;
	DWORD index_item;
	DWORD count_item;
	DWORD index_item_improve;
}TPacketCGCubeRenewalSend;


typedef struct dates_cube_renewal
{
	DWORD npc_vnum;
	DWORD index;

	DWORD	vnum_reward;
	int		count_reward;

	bool 	item_reward_stackable;

	DWORD	vnum_material_1;
	int		count_material_1;

	DWORD	vnum_material_2;
	int		count_material_2;

	DWORD	vnum_material_3;
	int		count_material_3;

	DWORD	vnum_material_4;
	int		count_material_4;

	DWORD	vnum_material_5;
	int		count_material_5;

	DWORD	vnum_material_6;
	int		count_material_6;

	DWORD	vnum_material_7;
	int		count_material_7;

	DWORD	vnum_material_8;
	int		count_material_8;

	DWORD	vnum_material_9;
	int		count_material_9;

	DWORD	vnum_material_10;
	int		count_material_10;

	int 	gold;
	int		gem;
	bool	allowCopy;
	int 	percent;

	char 	category[100];
}TInfoDateCubeRenewal;

typedef struct packet_receive_cube_renewal
{
	packet_receive_cube_renewal(): header(HEADER_GC_CUBE_RENEWAL)
	{}

	BYTE header;
	BYTE subheader;
	TInfoDateCubeRenewal	date_cube_renewal;
}TPacketGCCubeRenewalReceive;


#endif

#ifdef ENABLE_ITEMSHOP
typedef struct SPacketGCItemShop
{
	BYTE	header;
#ifdef ENABLE_LARGE_DYNAMIC_PACKETS
	int		size;
#else
	DWORD	size;
#endif
} TPacketGCItemShop;
#endif

#ifdef ENABLE_NEW_DETAILS_GUI
typedef struct SPacketGCKillLOG
{
	BYTE	header;
	long	kill_log[KILL_MAX_NUM];
} TPacketGCKillLOG;
#endif

#ifdef ENABLE_VOTE_SYSTEM
typedef struct packet_vote_url
{
    BYTE header;
    char url[256];
} TPacketGCVoteURL;
#endif

typedef struct SPacketGCHWID
{
	BYTE bHeader;
	BYTE bStatus;
	BYTE bVerifiedPIN[PLAYER_PER_ACCOUNT];
} TPacketGCHWID;

#ifdef ENABLE_REWARD_SYSTEM
#include <vector>
typedef struct reward_infos
{
	char lc_text[100];
	char playerName[CHARACTER_NAME_MAX_LEN+1];
	std::vector<std::pair<DWORD, DWORD>> m_rewardItems;
}TRewardInfo;
enum
{
	REWARD_60 = 1,
	REWARD_75 = 2,
	REWARD_90 = 3,
	REWARD_105 = 4,
	REWARD_120 = 5,
	REWARD_PET_81=6,
	REWARD_PET_105=7,
	REWARD_PET_120=8,
	REWARD_LEGENDARY_SKILL_SET=9,
	REWARD_WUKONG=10,
	REWARD_NEPHRITE=11,
	REWARD_TOWER=12,
	REWARD_ATLANTIS=13,
	REWARD_CRYSTAL_DRAGON=14,
	REWARD_BARONNE=15,
	REWARD_AZRAEL=16,
	REWARD_VIKING=17,
	REWARD_BERAN=18,
	REWARD_RAZADOR=19,
	REWARD_NEMERE=20,
	REWARD_JOTUN=21,
	REWARD_HYDRA=22,
	REWARD_MELEY=23,
	REWARD_BIOLO=24,
	REWARD_BATTLEPASS=25,
	REWARD_ACCE=26,
	REWARD_TITAN=27,
	REWARD_SOUL_CRYSTAL=28,
	REWARD_BELT_30=29,
	REWARD_BELT_50=30,
	REWARD_PENDANT=31,
	REWARD_AVERAGE=32,
	REWARD_SKILL=33,
	REWARD_BOSS=34,
	REWARD_METIN=35,
	REWARD_METIN_ELITE=36,
	REWARD_ENERGY_CRYSTAL=37,
	REWARD_AWAKE_30=38,
	REWARD_AWAKE_75=39,
	REWARD_TOURMALINE=40,
	REWARD_EGYPT_ALTAR=41,
	REWARD_MAX,
};
typedef struct SPacketGGRewardInfo
{
	BYTE	bHeader;
	BYTE	rewardIndex;
	char	playerName[CHARACTER_NAME_MAX_LEN+1];
} TPacketGGRewardInfo;
#endif

#ifdef __RANKING_SYSTEM__
typedef struct SPacketRank
{
	BYTE	header;
	DWORD	size;
} TPacketRank;
#endif

// typedef struct SPacketGGVote4Buff
// {
    // BYTE bHeader;
    // DWORD dwPID;
    // DWORD duration;
// } TPacketGGVote4Buff;


#ifdef ENABLE_SHOW_CHEST_DROP
typedef struct SChestDropInfoTable {
	BYTE	bPageIndex;
	WORD	bSlotIndex;
	DWORD	dwItemVnum;
	DWORD	bItemCount;
} TChestDropInfoTable;

typedef struct SPacketGCChestDropInfo {
	BYTE	bHeader;
	WORD	wSize;
	DWORD	dwChestVnum;
} TPacketGCChestDropInfo;
#endif

///////////////////////////////////////////////////////////////////////////////////
// ACCE
enum EPacketAcceSubHeaders {
	ACCE_SUBHEADER_CG_CHECK_IN,
	ACCE_SUBHEADER_CG_CHECK_OUT,
	ACCE_SUBHEADER_CG_CLOSE,
	ACCE_SUBHEADER_CG_ACCEPT,
	
	ACCE_SUBHEADER_GC_RESULT,
	ACCE_SUBHEADER_GC_DONE,
};

typedef struct command_acce
{
	BYTE header;
	BYTE subheader;
} TPacketCGAcce;

typedef struct command_send_acce_checkin
{
	TItemPos srcPos;
	BYTE dstPos;
	BYTE type;
} TPacketCGAcceCheckIn;

typedef struct command_send_acce_checkout
{
	BYTE pos;
} TPacketCGAcceCheckOut;

typedef struct command_send_acce_accept
{
	BYTE type;
} TPacketCGAcceAccept;

typedef struct SPacketGCAcce
{
	BYTE header;
	BYTE subheader;
} TPacketGCAcce;

typedef struct SPacketGCAcceResult
{
	TAcceResultItem result;
} TPacketGCAcceResult;

typedef struct SPacketGCShopSign
{
	BYTE	bHeader;
	DWORD	dwVID;
	char	szSign[SHOP_SIGN_MAX_LEN + 1];
} TPacketGCShopSign;

#ifdef ENABLE_GAYA_SYSTEM
enum
{
	GAYA_SYSTEM_SUB_HEADER_CRAFT,
	GAYA_SYSTEM_SUB_HEADER_MARKET,
	GAYA_SYSTEM_SUB_HEADER_REFRESH,
};

typedef struct packet_gaya_system
{
	BYTE header;
	BYTE subheader;
	int  pos;

} TPacketCGGayaSystem;
#endif

#ifdef ENABLE_EVENT_MANAGER
typedef struct SPacketGCEventManager
{
	BYTE	header;
	DWORD	size;
} TPacketGCEventManager;
#endif

#ifdef __BUFFI_SUPPORT__
typedef struct SPacketGCBuffiSkill
{
	BYTE	header;
	DWORD	dwSkillIdx;
	DWORD	dwVID;
	DWORD	dwTargetVID;
	DWORD	bLevel;
}TPacketGCBuffiSkill;
#endif


typedef struct SPacketCGPet
{
	BYTE header;
	BYTE subheader;
} TPacketCGPet;

enum {
	PET_SUBHEADER_CG_HATCH,
	PET_SUBHEADER_CG_FEED,
	PET_SUBHEADER_CG_LEARN_SKILL,
	PET_SUBHEADER_CG_UPGRADE_SKILL,
	PET_SUBHEADER_CG_DETERMINE,
	PET_SUBHEADER_CG_CHANGE_ATTR,
};

typedef struct SPacketCGPetHatch
{
	char petName[PET_NAME_MAX_LEN + 1];
	TItemPos petItemSlot;
} TPacketCGPetHatch;

typedef struct SPacketCGPetFeed
{
	BYTE feedIndex;
	int vnums[PET_FEED_SLOT_MAX];
	int counts[PET_FEED_SLOT_MAX];
} TPacketCGPetFeed;

typedef struct SPacketCGLearnSkill
{
	BYTE skillSlotIndex;
	DWORD inventoryBookIndex;
} TPacketCGPetLearnSkill;

enum {
	PET_SUBHEADER_GC_HATCH_RESULT,
	PET_SUBHEADER_GC_ITEM,
	PET_SUBHEADER_GC_EVOL_INFO,
	PET_SUBHEADER_GC_FLASH_EVENT,
	PET_SUBHEADER_GC_FEED_REUSLT,
	PET_SUBHEADER_GC_DETERMINE_RESULT,
	PET_SUBHEADER_GC_CHANGE_ATTR_RESULT,
};
typedef struct SPacketGCPet
{
	BYTE header;
	WORD size;
	BYTE subheader;
} TPacketGCPet;

typedef struct SPacketGCPetHatchResult
{
	BYTE command;
	TItemPos petItemSlot;
} TPacketGCPetHatchResult;

typedef struct SPacketGCPetEvolInfo
{
	DWORD dwEvolLevel[PET_GROWTH_EVOL_MAX];
} TPacketGCPetEvolInfo;

#ifdef ENABLE_MINIMAP_DUNGEONINFO
enum
{
	MINIMAP_DUNGEONINFO_SUBHEADER_STATUS,
	MINIMAP_DUNGEONINFO_SUBHEADER_STAGE,
	MINIMAP_DUNGEONINFO_SUBHEADER_GAUGE,
	MINIMAP_DUNGEONINFO_SUBHEADER_NOTICE,
};

typedef struct SPacketGCMiniMapDungeonInfo
{
	BYTE	bHeader;
	BYTE	bSubHeader;
	DWORD	dValue1;
	DWORD	dValue2;
	DWORD	dValue3;
	char	szNotice[256];
}TPacketGCMiniMapDungeonInfo;
#endif
typedef struct SPacketGCBlessingInfo
{
	BYTE byHeader;
	BYTE blessing_type;
	DWORD remaining_time;
} TPacketGCPrivEmpire;

typedef struct SPacketGGVote4Buff
{
	BYTE bHeader;
	DWORD dwPID;
	BYTE buffId;
	DWORD endTime;
} TPacketGGVote4Buff;

typedef struct SPacketCGSetPastille
{
	BYTE header;
	TItemPos pos;
	BYTE color;
} TPacketCGSetPastille;

typedef struct SPacketCGCheatInjection
{
	BYTE header;
	WORD size;
	char char_name[32];
	char module_name[128];
	char extra[64];
} TPacketCGCheatInjection;

#ifdef ENABLE_IKASHOP_RENEWAL
//ACTIONS PACKETS
struct TPacketGCNewIkarusShop
{
	BYTE header;
#ifdef ENABLE_LARGE_DYNAMIC_PACKETS
	int size;
#else
	WORD size;
#endif
	BYTE subheader;
};

struct TPacketCGNewIkarusShop {
	BYTE header;
	WORD size;
	BYTE subheader;
};

namespace ikashop
{
    //common
    struct TFilterInfo 
    {
#ifdef USE_OFFLINESHOP_SEARCH_V2
        int32_t type;
        int32_t subtype;
        char name[ITEM_NAME_MAX_LEN];
        bool exact;
        uint32_t vnum;
        bool player;
        uint32_t pid;
        uint32_t antiflags;
#else
        BYTE type;
        BYTE subtype;
        char name[ITEM_NAME_MAX_LEN];
#endif
        TPriceInfo pricestart;
        TPriceInfo pricend;
        int levelstart;
        int levelend;
        TPlayerItemAttribute attrs[ITEM_ATTRIBUTE_NORM_NUM];
        int sashGrade;
        int alchemyGrade;
    };

	struct TShopItemInfo 
	{
		TItemPos pos;
		TPriceInfo price;
	};

#ifdef EXTEND_IKASHOP_ULTIMATE
	struct TShopItemView : public ikashop::TShopItem
	{
		long long priceavg;
	};
#endif

#ifdef EXTEND_IKASHOP_ULTIMATE
	struct TSearchResultInfo : public ikashop::TShopItemView
#else
	struct TSearchResultInfo : public ikashop::TShopItem 
#endif
	{
		bool auction;
		char seller_name[OFFLINE_SHOP_NAME_MAX_LEN];
		int duration;
	};

	//AUCTION
	struct TAuctionListElement 
	{
		TAuctionInfo auction;
		TPriceInfo best;
		DWORD offercount;
#ifdef EXTEND_IKASHOP_ULTIMATE
		long long priceavg;
#endif
	};

	//ikashop-updated 03/08/19
	struct TOfferListElement : public TOfferInfo 
	{
		TShopItem item;
		char shopname[OFFLINE_SHOP_NAME_MAX_LEN];
		bool incoming;
#ifdef EXTEND_IKASHOP_ULTIMATE
		long long priceavg;
#endif
	};

	//GAME TO CLIENT
	enum eSubHeaderGC
	{
		SUBHEADER_GC_SHOP_OPEN,
		SUBHEADER_GC_SHOP_OPEN_OWNER,
		SUBHEADER_GC_SHOP_OPEN_OWNER_NO_SHOP,
		SUBHEADER_GC_SHOP_EXPIRED_GUESTING,
		SUBHEADER_GC_SHOP_REMOVE_ITEM_OWNER,
		SUBHEADER_GC_SHOP_REMOVE_ITEM_GUEST,
		SUBHEADER_GC_SHOP_EDIT_ITEM_OWNER,
		SUBHEADER_GC_SHOP_EDIT_ITEM_GUEST,

		SUBHEADER_GC_OFFER_LIST,

		SUBHEADER_GC_SHOP_FILTER_RESULT,
		SUBHEADER_GC_SHOP_SAFEBOX_REFRESH,
#ifdef USE_IKASHOP_UI_RENEWED
		SUBHEADER_GC_SHOP_SAFEBOX_REFRESH_VALUTES,
#endif
		SUBHEADER_GC_SHOP_SAFEBOX_REMOVE_ITEM,
		SUBHEADER_GC_SHOP_SAFEBOX_ADD_ITEM,

		//AUCTION
		SUBHEADER_GC_AUCTION_LIST,
		SUBHEADER_GC_OPEN_MY_AUCTION,
		SUBHEADER_GC_OPEN_MY_AUCTION_NO_AUCTION,
		SUBHEADER_GC_OPEN_AUCTION,

		// ERROR HANDLING
		SUBHEADER_GC_POPUP_MESSAGE,

#ifdef ENABLE_IKASHOP_ENTITIES
		SUBHEADER_GC_INSERT_SHOP_ENTITY,
		SUBHEADER_GC_REMOVE_SHOP_ENTITY,
#endif
		SUBHEADER_GC_BOARD_COUNTERS,
#ifdef EXTEND_IKASHOP_PRO
		SUBHEADER_GC_NOTIFICATION_LIST,
#endif
#ifdef EXTEND_IKASHOP_ULTIMATE
		SUBHEADER_GC_PRICE_AVERAGE_RESPONSE,
#endif
		SUBHEADER_GC_SEARCH_RESULT_DELETE,
#ifdef USE_OFFLINESHOP_SEARCH_V2
        SUBHEADER_GC_SHOP_SEARCH_RESULT,
#endif
	};

#ifdef USE_OFFLINESHOP_SEARCH_V2
    typedef struct SGCShopSearchPacket
    {
        int32_t     page;
        uint32_t      itemcount;
        uint32_t      pagecount;
    } TGCShopSearchPacket;
#endif

	struct TSubPacketGCShopOpen 
	{
		TShopInfo shop{};
	};

	struct TSubPacketGCShopOpenOwner
	{
		TShopInfo shop{};
#ifdef USE_IKASHOP_UI_RENEWED
		TValutesInfo valute;
#endif
	};

	struct TSubPacketGCShopExpiredGuesting 
	{
		DWORD ownerid;
	};

	struct TSubPacketGCShopRemoveItem
	{
		DWORD itemid;
	};

	struct TSubPacketGCShopEditItem
	{
		DWORD itemid;
		TPriceInfo price;
	};

	struct TSubPacketGCShopFilterResult 
	{
		DWORD count;
	};

	struct TSubPacketGCShopOfferList 
	{
		DWORD offercount;
	};

	struct TSubPacketGCShopSafeboxRefresh
	{
		TValutesInfo valute;
		DWORD itemcount;
	};

#ifdef USE_IKASHOP_UI_RENEWED
	struct TSubPacketGCShopSafeboxRefreshValutes
	{
		TValutesInfo valute;
	};
#endif

	struct TSubPacketGCShopSafeboxRemoveItem
	{
		DWORD itemid;
	};

	struct TSubPacketGCShoppingSafeboxAddItem
	{
		TShopPlayerItem item;
	};

	//AUCTION
	struct TSubPacketGCAuctionList 
	{
		DWORD count;
	};

	struct TSubPacketGCAuctionOpen 
	{
		TAuctionInfo auction;
		DWORD offercount;
#ifdef EXTEND_IKASHOP_ULTIMATE
		long long priceavg;
#endif
	};

	struct TSubPacketGCPopupMessage
	{
		static constexpr inline auto MESSAGE_LEN = 80;
		char localeString[MESSAGE_LEN];
	};

#ifdef ENABLE_IKASHOP_ENTITIES
	struct TSubPacketGCInsertShopEntity 
	{
		DWORD vid;
		char name[OFFLINE_SHOP_NAME_MAX_LEN];
		int type;
		int x;
		int y;
		int z;
	};

	struct TSubPacketGCRemoveShopEntity 
	{
		DWORD vid;
	};
#endif

	struct TSubPacketGCBoardCounters
	{
		int safebox;
		int offers;
		int auction;
#ifdef EXTEND_IKASHOP_PRO
		int notification;
#endif
	};

#ifdef EXTEND_IKASHOP_PRO
	struct TSubPacketGCNotificationList
	{
		DWORD count;
	};
#endif

	// CLIENT TO GAME
	enum eSubHeaderCG
	{
		SUBHEADER_CG_SHOP_CREATE_NEW,
		SUBHEADER_CG_SHOP_FORCE_CLOSE,
		SUBHEADER_CG_SHOP_REQUEST_SHOPLIST,
		SUBHEADER_CG_SHOP_OPEN,
		SUBHEADER_CG_SHOP_OPEN_OWNER,
		SUBHEADER_CG_SHOP_BUY_ITEM,

		SUBHEADER_CG_SHOP_ADD_ITEM,
		SUBHEADER_CG_SHOP_REMOVE_ITEM,
		SUBHEADER_CG_SHOP_EDIT_ITEM,

		SUBHEADER_CG_SHOP_FILTER_REQUEST,
		SUBHEADER_CG_SHOP_SEARCH_FILL_REQUEST,

		SUBHEADER_CG_SHOP_OFFER_CREATE,
		SUBHEADER_CG_SHOP_OFFER_ACCEPT,
		SUBHEADER_CG_SHOP_OFFER_CANCEL,
		SUBHEADER_CG_SHOP_REQUEST_OFFER_LIST,

		SUBHEADER_CG_SHOP_SAFEBOX_OPEN,
		SUBHEADER_CG_SHOP_SAFEBOX_GET_ITEM,
		SUBHEADER_CG_SHOP_SAFEBOX_GET_VALUTES,
		SUBHEADER_CG_SHOP_SAFEBOX_CLOSE,

		//AUCTION
		SUBHEADER_CG_AUCTION_LIST_REQUEST,
		SUBHEADER_CG_AUCTION_OPEN_REQUEST,
		SUBHEADER_CG_MY_AUCTION_OPEN_REQUEST,
		SUBHEADER_CG_MY_AUCTION_CLOSE,
		SUBHEADER_CG_MY_AUCTION_CANCEL,
		SUBHEADER_CG_CREATE_AUCTION,
		SUBHEADER_CG_AUCTION_ADD_OFFER,
		SUBHEADER_CG_EXIT_FROM_AUCTION,

		SUBHEADER_CG_CLOSE_MY_SHOP_BOARD,
		SUBHEADER_CG_CLOSE_OFFER_LIST,
		SUBHEADER_CG_CLOSE_SHOP_GUEST,
#ifdef ENABLE_IKASHOP_ENTITIES
		SUBHEADER_CG_CLICK_ENTITY,
#if defined(ENABLE_IKASHOP_ENTITIES) && !defined(USE_IKASHOP_UI_RENEWED)
		SUBHEADER_CG_MOVE_SHOP_ENTITY,
#endif
#ifdef USE_IKASHOP_UI_RENEWED
		SUBHEADER_CG_TELEPORT_TO_SHOP_ENTITY,
#endif
#endif
#ifdef EXTEND_IKASHOP_PRO
		SUBHEADER_CG_NOTIFICATION_LIST_REQUEST,
		SUBHEADER_CG_NOTIFICATION_LIST_CLOSE,
#endif
#ifdef EXTEND_IKASHOP_ULTIMATE
		SUBHEADER_CG_PRICE_AVERAGE_REQUEST,
		SUBHEADER_CG_SHOP_DECORATION_USE,
		SUBHEADER_CG_SHOP_MOVE_ITEM,
#endif
#ifdef USE_OFFLINESHOP_SEARCH_V2
        SUBHEADER_CG_SHOP_SEARCH_OPEN,
        SUBHEADER_CG_SHOP_SEARCH_CHANGE_PAGE,
        SUBHEADER_CG_SHOP_SEARCH_BUY_ITEM,
#endif
	};

#ifdef USE_OFFLINESHOP_SEARCH_V2
    typedef struct SCGShopSearchPacket
    {
        int32_t itemType;
        int32_t itemSubType;
    } TCGShopSearchPacket;
#endif

	struct TSubPacketCGShopOpen 
	{
		DWORD ownerid;
	};

	struct TSubPacketCGAddItem 
	{
		TItemPos pos;
		TPriceInfo price;
		int destpos;
	};

	struct TSubPacketCGRemoveItem 
	{
		DWORD itemid;
	};

	struct TSubPacketCGEditItem	
	{
		DWORD itemid;
		TPriceInfo price;
	};

	struct TSubPacketCGFilterRequest 
	{
		TFilterInfo filter;
	};

	struct TSubPacketCGOfferCreate 
	{
		TOfferInfo offer;
	};

	struct TSubPacketCGOfferAccept 
	{
		DWORD offerid;
	};

	struct TSubPacketCGOfferCancel 
	{
		DWORD offerid;
		DWORD ownerid;
	};

	struct TSubPacketCGShopSafeboxGetItem 
	{
		DWORD itemid;
	};

	struct TSubPacketCGShopBuyItem 
	{
		uint32_t ownerid;
		uint32_t itemid;
		uint8_t searching;
		int64_t seenprice;
	};

	//AUCTION
	struct TSubPacketCGAuctionOpenRequest 
	{
		DWORD ownerid;
	};

	struct TSubPacketCGAuctionCreate 
	{
		TItemPos pos;
		TPriceInfo startprice;
	};

	struct TSubPacketCGAuctionAddOffer 
	{
		DWORD ownerid;
		TPriceInfo price;
	};

	struct TSubPacketCGAuctionExitFrom 
	{
		DWORD ownerid;
	};

#ifdef ENABLE_IKASHOP_ENTITIES
	struct TSubPacketCGShopClickEntity 
	{
		DWORD vid;
	};
#endif

#ifdef EXTEND_IKASHOP_ULTIMATE
	struct TSubPacketCGPriceAverageRequest
	{
		DWORD vnum;
		DWORD count;
	};

	struct TSubPacketCGShopMoveItem
	{
		int srcPos;
		int destPos;
	};
#endif
}
#endif


typedef struct packet_gc_worldboss_dmg
{
    BYTE  header;
    DWORD boss_vid;
    DWORD boss_vnum;
    BYTE  top_count;        // <= 5
    uint64_t my_damage;

    struct SRow
    {
        char     name[25];  // CHAR_NAME_MAX_LEN+1 (souvent 25)
        uint64_t damage;
    } top[5];
} TPacketGCWorldBossDmg;

#pragma pack()
#endif
