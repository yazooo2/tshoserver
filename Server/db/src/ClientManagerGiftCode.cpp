// /usr/home/oldschool/src/Server/db/src/ClientManagerGiftCode.cpp

#include "stdafx.h"
#include "ClientManager.h"
#include "DBManager.h"
#include "Peer.h"
#include "Main.h"

#include <memory>
#include <cstring>
#include <cstdio>

void CClientManager::RedeemGiftCode(CPeer* peer, const char* data)
{
	if (!peer || !data)
		return;

	TPacketGDRedeemGiftCode p;
	memset(&p, 0, sizeof(p));
	memcpy(&p, data, sizeof(p));

	TPacketDGRedeemGiftCodeResult res;
	memset(&res, 0, sizeof(res));
	res.dwPID = p.dwPID;
	res.bResult = 0;
	strlcpy(res.szMsg, "Giftcode invalide.", sizeof(res.szMsg));

	// sanitize login/code
	char code[65], login[64];
	memset(code, 0, sizeof(code));
	memset(login, 0, sizeof(login));
	strlcpy(code, p.szCode, sizeof(code));
	strlcpy(login, p.szLogin, sizeof(login));

	// remove spaces inside code
	{
		char tmp[65];
		memset(tmp, 0, sizeof(tmp));
		int j = 0;
		for (int i = 0; code[i] && j < 64; ++i)
		{
			char c = code[i];
			if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
				continue;
			tmp[j++] = c;
		}
		tmp[64] = '\0';
		strlcpy(code, tmp, sizeof(code));
	}

	const int codeLen = (int)strlen(code);
	if (codeLen < 4 || codeLen > 64)
	{
		peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
		peer->Encode(&res, sizeof(res));
		return;
	}

	for (int i = 0; code[i]; ++i)
	{
		const char c = code[i];
		const bool ok =
			(c >= '0' && c <= '9') ||
			(c >= 'A' && c <= 'Z') ||
			(c >= 'a' && c <= 'z') ||
			(c == '-' || c == '_');

		if (!ok)
		{
			strlcpy(res.szMsg, "Format de code invalide.", sizeof(res.szMsg));
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}
	}

	if (!login[0] || !p.dwAID || !p.dwPID)
	{
		strlcpy(res.szMsg, "Login invalide.", sizeof(res.szMsg));
		peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
		peer->Encode(&res, sizeof(res));
		return;
	}

	sys_log(0, "*** GIFTCODE DB RECV pid=%u aid=%u login='%s' code='%s'",
		(unsigned)p.dwPID, (unsigned)p.dwAID, login, code);

	// escape
	char escCode[256], escLogin[256];
	memset(escCode, 0, sizeof(escCode));
	memset(escLogin, 0, sizeof(escLogin));
	CDBManager::instance().EscapeString(escCode, code, strlen(code));
	CDBManager::instance().EscapeString(escLogin, login, strlen(login));

	// 0) context: HWID + guild + empire (empire optional)
	char hwid[128];
	memset(hwid, 0, sizeof(hwid));

	int empire = 0;
	int guild_id = 0;

	{
		// HWID from account.hwid
		char q[512];
		snprintf(q, sizeof(q),
			"SELECT hwid FROM account.hwid WHERE account_id=%u LIMIT 1",
			(unsigned)p.dwAID);

		std::unique_ptr<SQLMsg> m(CDBManager::instance().DirectQuery(q));
		if (m && m->Get() && m->Get()->uiNumRows > 0)
		{
			MYSQL_ROW r = mysql_fetch_row(m->Get()->pSQLResult);
			if (r && r[0])
				strlcpy(hwid, r[0], sizeof(hwid));
		}

		// guild_id from player.guild_member
		snprintf(q, sizeof(q),
			"SELECT guild_id FROM player.guild_member WHERE pid=%u LIMIT 1",
			(unsigned)p.dwPID);

		std::unique_ptr<SQLMsg> g(CDBManager::instance().DirectQuery(q));
		if (g && g->Get() && g->Get()->uiNumRows > 0)
		{
			MYSQL_ROW r = mysql_fetch_row(g->Get()->pSQLResult);
			if (r && r[0])
				guild_id = atoi(r[0]);
		}

		// empire (si tu as player.player_index ou account.account)
		// On tente player.player_index d'abord (si absent, empire restera 0)
		snprintf(q, sizeof(q),
			"SELECT empire FROM player.player_index WHERE id=%u LIMIT 1",
			(unsigned)p.dwAID);

		std::unique_ptr<SQLMsg> e(CDBManager::instance().DirectQuery(q));
		if (e && e->Get() && e->Get()->uiNumRows > 0)
		{
			MYSQL_ROW r = mysql_fetch_row(e->Get()->pSQLResult);
			if (r && r[0])
				empire = atoi(r[0]);
		}

		sys_log(0, "*** GIFTCODE CTX pid=%u aid=%u login='%s' hwid='%s' empire=%d guild=%d",
			(unsigned)p.dwPID, (unsigned)p.dwAID, login, hwid, empire, guild_id);
	}

	// 1) load gift_code row
	int giftId = 0;
	int enabled = 0;
	int maxUses = 0;
	int usedCount = 0;

	int onePerLogin = 0;
	int onePerPid = 0;
	int onePerHwid = 0;
	int onePerEmpire = 0;
	int onePerEmpireHwid = 0;
	int onePerGuild = 0;
	int onePerGuildHwid = 0;

	// restriction "ciblage" (0 = tous)
	int codeEmpire = 0;
	int codeGuildId = 0;

	int okFrom = 1;
	int okTo = 1;

	{
		char query[2048];
		snprintf(query, sizeof(query),
			"SELECT id, enabled, max_uses, used_count, "
			"one_per_login, one_per_pid, one_per_hwid, one_per_empire, one_per_empire_hwid, one_per_guild, one_per_guild_hwid, "
			"empire, guild_id, "
			"IF(valid_from IS NULL, 1, (NOW() >= valid_from)) AS ok_from, "
			"IF(valid_to IS NULL, 1, (NOW() <= valid_to)) AS ok_to "
			"FROM gift_code WHERE code='%s' LIMIT 1",
			escCode);

		std::unique_ptr<SQLMsg> msg(CDBManager::instance().DirectQuery(query));
		if (!msg || !msg->Get() || msg->Get()->uiNumRows == 0)
		{
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}

		MYSQL_ROW row = mysql_fetch_row(msg->Get()->pSQLResult);
		if (!row)
		{
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}

		int c = 0;
		giftId    = row[c] ? atoi(row[c]) : 0; c++;
		enabled   = row[c] ? atoi(row[c]) : 0; c++;
		maxUses   = row[c] ? atoi(row[c]) : 0; c++;
		usedCount = row[c] ? atoi(row[c]) : 0; c++;

		onePerLogin      = row[c] ? atoi(row[c]) : 0; c++;
		onePerPid        = row[c] ? atoi(row[c]) : 0; c++;
		onePerHwid       = row[c] ? atoi(row[c]) : 0; c++;
		onePerEmpire     = row[c] ? atoi(row[c]) : 0; c++;
		onePerEmpireHwid = row[c] ? atoi(row[c]) : 0; c++;
		onePerGuild      = row[c] ? atoi(row[c]) : 0; c++;
		onePerGuildHwid  = row[c] ? atoi(row[c]) : 0; c++;

		codeEmpire  = row[c] ? atoi(row[c]) : 0; c++;
		codeGuildId = row[c] ? atoi(row[c]) : 0; c++;

		okFrom = row[c] ? atoi(row[c]) : 1; c++;
		okTo   = row[c] ? atoi(row[c]) : 1; c++;

		sys_log(0, "*** GIFTCODE DB ROW id=%d en=%d max=%d used=%d opl=%d opp=%d oph=%d ope=%d opeh=%d opg=%d opgh=%d codeEmp=%d codeGuild=%d okf=%d okt=%d",
			giftId, enabled, maxUses, usedCount,
			onePerLogin, onePerPid, onePerHwid,
			onePerEmpire, onePerEmpireHwid,
			onePerGuild, onePerGuildHwid,
			codeEmpire, codeGuildId,
			okFrom, okTo);
	}

	if (!giftId || !enabled || !okFrom || !okTo)
	{
		strlcpy(res.szMsg, "Giftcode expire ou desactive.", sizeof(res.szMsg));
		peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
		peer->Encode(&res, sizeof(res));
		return;
	}

	if (maxUses > 0 && usedCount >= maxUses)
	{
		strlcpy(res.szMsg, "Giftcode deja utilise.", sizeof(res.szMsg));
		peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
		peer->Encode(&res, sizeof(res));
		return;
	}

	// Restriction guilde: gift_code.guild_id = 0 => toutes guildes
	if (codeGuildId != 0)
	{
		if (guild_id <= 0)
		{
			strlcpy(res.szMsg, "Vous devez etre dans une guilde.", sizeof(res.szMsg));
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}

		if (guild_id != codeGuildId)
		{
			strlcpy(res.szMsg, "Ce giftcode n'est pas disponible pour votre guilde.", sizeof(res.szMsg));
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}
	}

	if (codeEmpire != 0 && empire != codeEmpire)
	{
		strlcpy(res.szMsg, "Ce giftcode n'est pas disponible pour votre empire.", sizeof(res.szMsg));
		peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
		peer->Encode(&res, sizeof(res));
		return;
	}

	// if per guild required but player has no guild
	if ((onePerGuild || onePerGuildHwid) && guild_id <= 0)
	{
		strlcpy(res.szMsg, "Vous devez etre dans une guilde.", sizeof(res.szMsg));
		peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
		peer->Encode(&res, sizeof(res));
		return;
	}

	// 2) restriction checks using gift_code_log
	{
		char query[1024];

		if (onePerLogin)
		{
			snprintf(query, sizeof(query),
				"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND login='%s' LIMIT 1",
				giftId, escLogin);
			std::unique_ptr<SQLMsg> chk(CDBManager::instance().DirectQuery(query));
			if (chk && chk->Get() && chk->Get()->uiNumRows > 0)
			{
				strlcpy(res.szMsg, "Deja reclame sur ce compte.", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}
		}

		if (onePerPid)
		{
			snprintf(query, sizeof(query),
				"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND pid=%u LIMIT 1",
				giftId, (unsigned)p.dwPID);
			std::unique_ptr<SQLMsg> chk(CDBManager::instance().DirectQuery(query));
			if (chk && chk->Get() && chk->Get()->uiNumRows > 0)
			{
				strlcpy(res.szMsg, "Deja reclame sur ce personnage.", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}
		}

		// global hwid OR guild_hwid
		if (onePerHwid || onePerGuildHwid)
		{
			if (!hwid[0])
			{
				strlcpy(res.szMsg, "HWID manquant (reconnecte).", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}

			char escHwid[256];
			memset(escHwid, 0, sizeof(escHwid));
			CDBManager::instance().EscapeString(escHwid, hwid, strlen(hwid));

			if (onePerGuildHwid)
			{
				snprintf(query, sizeof(query),
					"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND guild_id=%d AND hwid='%s' LIMIT 1",
					giftId, guild_id, escHwid);
			}
			else
			{
				snprintf(query, sizeof(query),
					"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND hwid='%s' LIMIT 1",
					giftId, escHwid);
			}

			std::unique_ptr<SQLMsg> chk(CDBManager::instance().DirectQuery(query));
			if (chk && chk->Get() && chk->Get()->uiNumRows > 0)
			{
				if (onePerGuildHwid)
					strlcpy(res.szMsg, "Deja reclame sur cet ordinateur (guilde).", sizeof(res.szMsg));
				else
					strlcpy(res.szMsg, "Deja reclame sur cet ordinateur.", sizeof(res.szMsg));

				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}
		}

		// once per empire total
		if (onePerEmpire)
		{
			snprintf(query, sizeof(query),
				"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND empire=%d LIMIT 1",
				giftId, empire);
			std::unique_ptr<SQLMsg> chk(CDBManager::instance().DirectQuery(query));
			if (chk && chk->Get() && chk->Get()->uiNumRows > 0)
			{
				strlcpy(res.szMsg, "Deja reclame pour cet empire.", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}
		}

		// once per empire + hwid
		if (onePerEmpireHwid)
		{
			if (!hwid[0])
			{
				strlcpy(res.szMsg, "HWID manquant (reconnecte).", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}

			char escHwid[256];
			memset(escHwid, 0, sizeof(escHwid));
			CDBManager::instance().EscapeString(escHwid, hwid, strlen(hwid));

			snprintf(query, sizeof(query),
				"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND empire=%d AND hwid='%s' LIMIT 1",
				giftId, empire, escHwid);

			std::unique_ptr<SQLMsg> chk(CDBManager::instance().DirectQuery(query));
			if (chk && chk->Get() && chk->Get()->uiNumRows > 0)
			{
				strlcpy(res.szMsg, "Deja reclame sur cet ordinateur (empire).", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}
		}

		// once per guild total
		if (onePerGuild)
		{
			snprintf(query, sizeof(query),
				"SELECT 1 FROM gift_code_log WHERE gift_code_id=%d AND guild_id=%d LIMIT 1",
				giftId, guild_id);
			std::unique_ptr<SQLMsg> chk(CDBManager::instance().DirectQuery(query));
			if (chk && chk->Get() && chk->Get()->uiNumRows > 0)
			{
				strlcpy(res.szMsg, "Deja reclame pour cette guilde.", sizeof(res.szMsg));
				peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
				peer->Encode(&res, sizeof(res));
				return;
			}
		}
	}

	// 3) load rewards
	{
		char query[512];
		snprintf(query, sizeof(query),
			"SELECT vnum, count, socket0, socket1, socket2 FROM gift_code_item WHERE gift_code_id=%d",
			giftId);

		std::unique_ptr<SQLMsg> msgItems(CDBManager::instance().DirectQuery(query));
		if (!msgItems || !msgItems->Get() || msgItems->Get()->uiNumRows == 0)
		{
			strlcpy(res.szMsg, "Giftcode sans recompense.", sizeof(res.szMsg));
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}

		// 4) atomic used_count++
		snprintf(query, sizeof(query),
			"UPDATE gift_code SET used_count=used_count+1 "
			"WHERE id=%d AND enabled=1 "
			"AND (valid_from IS NULL OR NOW() >= valid_from) "
			"AND (valid_to IS NULL OR NOW() <= valid_to) "
			"AND (max_uses=0 OR used_count < max_uses)",
			giftId);

		std::unique_ptr<SQLMsg> upd(CDBManager::instance().DirectQuery(query));
		if (!upd || !upd->Get() || upd->Get()->uiAffectedRows == 0)
		{
			strlcpy(res.szMsg, "Giftcode deja utilise.", sizeof(res.szMsg));
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}

		// 5) log redeem
		{
			char escIP[128];
			memset(escIP, 0, sizeof(escIP));
			const char* host = peer->GetHost();
			if (!host) host = "";
			CDBManager::instance().EscapeString(escIP, host, strlen(host));

			char escHwid[256];
			memset(escHwid, 0, sizeof(escHwid));
			if (hwid[0])
				CDBManager::instance().EscapeString(escHwid, hwid, strlen(hwid));

			snprintf(query, sizeof(query),
				"INSERT INTO gift_code_log(gift_code_id, login, pid, empire, guild_id, ip, hwid, created_at) "
				"VALUES(%d, '%s', %u, %d, %d, '%s', '%s', NOW())",
				giftId, escLogin, (unsigned)p.dwPID, empire, guild_id, escIP, escHwid);

			CDBManager::instance().DirectQuery(query);
		}

		// 6) insert item_award
		MYSQL_RES* r = msgItems->Get()->pSQLResult;
		mysql_data_seek(r, 0);

		int inserted = 0;
		while (MYSQL_ROW ir = mysql_fetch_row(r))
		{
			int col = 0;
			const int vnum    = ir[col] ? atoi(ir[col]) : 0; col++;
			const int count   = ir[col] ? atoi(ir[col]) : 1; col++;
			const int socket0 = ir[col] ? atoi(ir[col]) : 0; col++;
			const int socket1 = ir[col] ? atoi(ir[col]) : 0; col++;
			const int socket2 = ir[col] ? atoi(ir[col]) : 0; col++;

			if (vnum <= 0 || count <= 0)
				continue;

			char why[128];
			snprintf(why, sizeof(why), "GIFT %s", code);

			char escWhy[256];
			memset(escWhy, 0, sizeof(escWhy));
			CDBManager::instance().EscapeString(escWhy, why, strlen(why));

			snprintf(query, sizeof(query),
				"INSERT INTO item_award "
				"(pid, login, vnum, count, given_time, why, socket0, socket1, socket2, mall) "
				"VALUES "
				"(%u, '%s', %d, %d, NOW(), '%s', %d, %d, %d, %d)",
				(unsigned)p.dwPID, escLogin, vnum, count, escWhy,
				socket0, socket1, socket2, 1);

			CDBManager::instance().DirectQuery(query);
			++inserted;
		}

		if (inserted <= 0)
		{
			strlcpy(res.szMsg, "Aucune recompense inseree.", sizeof(res.szMsg));
			peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
			peer->Encode(&res, sizeof(res));
			return;
		}
	}

	res.bResult = 1;
	strlcpy(res.szMsg, "OK", sizeof(res.szMsg));

	sys_log(0, "*** GIFTCODE OK login=%s pid=%u code=%s",
		login, (unsigned)p.dwPID, code);

	peer->EncodeHeader(HEADER_DG_REDEEM_GIFTCODE_RESULT, 0, sizeof(res));
	peer->Encode(&res, sizeof(res));
}
