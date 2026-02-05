#ifndef __INC_SERVICE_H__
#define __INC_SERVICE_H__

#define _IMPROVED_PACKET_ENCRYPTION_ // 패킷 암호화 개선
// #define ENABLE_PORT_SECURITY
#define ENABLE_CMD_WARP_IN_DUNGEON

#define __PET_SYSTEM__
#define __UDP_BLOCK__
#define __SEND_TARGET_INFO__
#define __VIEW_TARGET_PLAYER_HP__
#define __VIEW_TARGET_DECIMAL_HP__
#define ENABLE_CHANGE_LOOK_SYSTEM
#define ENABLE_MOUNT_COSTUME_SYSTEM
#define ENABLE_IGNORE_LOWER_BUFFS

#define __ITEM_SHINING__
#define ENABLE_OX_INVISIBILITY_SYSTEM
#define __SKILL_COLOR_SYSTEM__ // Skill color system
#define ENABLE_ANTI_EXP


/*** SHULIN WORK ***/
#define __QUEST_RENEWAL__ // Quest renewal with categories
#define ENABLE_DESTROY_DROP_SYSTEM
#define __HIDE_COSTUME_SYSTEM__ // Hide costume part
#define ENABLE_TALISMAN_ATTR // Ajouts & changement bonus sur talismans
#define __SPECIAL_INVENTORY_SYSTEM__ /// < Special inventory
/*** SHULIN WORK END ***/

//*** DRACARYS SYSTEM START***//
#define __BACK_DUNGEON__
#define ENABLE_ITEMSHOP
#define ENABLE_ITEMSHOP_TO_INVENTORY//buying item directly from inventory
#define __DUNGEON_INFO__
#define __PENDANT__
#define ENABLE_BIYOLOG
#define ENABLE_REWARD_SYSTEM
#define __RANKING_SYSTEM__
#define ENABLE_SHOW_CHEST_DROP
#define ENABLE_RENEWAL_ITEMS_PACKETS
#define __BUFFI_SUPPORT__
#ifdef __BUFFI_SUPPORT__
	#define __BUFFI_SHINING__
#endif
#define RENEWAL_PICKUP_AFFECT
#define METINSTONES_QUEUE
#define ENABLE_EVENT_MANAGER
#define __STAGE_EVENT__
#define __AUTO_SKILL_READER__
#define __SPIN_WHEEL__
#define __SKILL_TREE__
#define __RENEWAL_WARP__
//*** DRACARYS SYSTEM END***//

#define __ATTR_SWITCH_SYSTEM__ // Attribute switcher (switch bot)
#define ENABLE_DS_GRADE_MYTH
#define ENABLE_DS_SET							// When the wheel is complete you get additional bonuses
#define ENABLE_RENEWAL_SHOPEX
#define __SASH_SYSTEM__
#define ENABLE_NEW_PASSIVE_SKILL
#define __7AND8TH_SKILLS__
#define __GEM_SYSTEM__ // Gem (Gaya) System
#if defined(__GEM_SYSTEM__)
#	define __GEM_MARKET_SYSTEM__ // Gem (Gaya) Market System
#endif

////////////////////////////////////////////////////////////////////////////////
// Dungeon Related
#define __12ZI_NOTICE__ // 12ZI Mission Notice (w/o Dungeon)

#define /* @author: Owsap */ __GAME_OPTION_ESCAPE__ // Game Option (Escape)
#define /* @author: Owsap */ __AUTOMATIC_HUNTING_SYSTEM__ // Automatic Hunting
#define USE_AUTOMATIC_HUNTING_RENEWED
#define USE_PREMIUM_AFFECT
#define USE_DAY_CHANGE_MGR

#define ENABLE_CMD_WARP_IN_DUNGEON				// Warp in specific Dungeon
#define __CLIENT_VERSION__						// Check client version for players
#define ENABLE_CUBE_RENEWAL_WORLDARD			// Official Cube System
#define ENABLE_SKILL_SELECT_FEATURE

#define REMOVE_SHOP_EMPIRE_TAX
#define REMOVE_SHOP_CHECK
#define ENABLE_PERMA_ACCESSORY_SYSTEM

#define ENABLE_NEW_PET_SYSTEM_NAME_CHANGE
#define ENABLE_NEW_PET_SYSTEM
#define ENABLE_PET_ATTR_DETERMINE

#define ENABLE_MINIMAP_DUNGEONINFO

#define __BL_OFFICIAL_LOOT_FILTER__
// #if defined(__BL_OFFICIAL_LOOT_FILTER__)
// #	define __PREMIUM_LOOT_FILTER__ // Enable Premium Usage of the Loot Filter System
// #endif

#define __LEADERSHIP__BONUS__
#define __BATTLE_PASS__
#define ENABLE_DEFENSAWE_SHIP
#define ENABLE_MELEY_LAIR_DUNGEON
#define dracaryS_DUNGEON_LIB

#define __PARTY_PROFICY__ // Party Charisme Passive Skill
#define __PARTY_INSIGHT__ // Party Inspiration Passive Skill

//Offline shop
#define ENABLE_IKASHOP_RENEWAL
#ifdef ENABLE_IKASHOP_RENEWAL
#define USE_IKASHOP_UI_RENEWED
#endif
#define ENABLE_IKASHOP_ENTITIES
#define EXTEND_IKASHOP_PRO
#define EXTEND_IKASHOP_ULTIMATE
#define ENABLE_IKASHOP_LOGS
#define ENABLE_LARGE_DYNAMIC_PACKETS
#define ENABLE_DB_SQL_LOG
#define USE_OFFLINESHOP_SEARCH_V2
#define USE_OFFLINESHOP_FIXES

#endif
