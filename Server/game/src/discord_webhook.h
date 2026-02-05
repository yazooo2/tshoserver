#pragma once

enum EDiscordLogType
{
	DISCORD_LOG_CHEAT,
	DISCORD_LOG_BAN,
	DISCORD_LOG_SYSTEM
};

void SendDiscordWebhook(
	EDiscordLogType type,
	const char* systemName,
	const char* title,
	const char* playerName,
	int accountId,
	const char* ip,
	const char* reason,
	const char* details,
	const char* timeStr
);