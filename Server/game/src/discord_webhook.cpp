#include "stdafx.h"
#include "discord_webhook.h"

#include <curl/curl.h>
#include <map>
#include <ctime>
#include <string>

#define DISCORD_WEBHOOK_CHEAT  "https://discord.com/api/webhooks/1462618556113096868/CAMlw9BKGm3TPgap2Li7ZZluaRmrZRNpF87DebZ8BA6WsShV-4OxwSe8TC6bN8Q7eebi"
#define DISCORD_WEBHOOK_BAN    "https://discord.com/api/webhooks/1462618556113096868/CAMlw9BKGm3TPgap2Li7ZZluaRmrZRNpF87DebZ8BA6WsShV-4OxwSe8TC6bN8Q7eebi"
#define DISCORD_WEBHOOK_SYSTEM "https://discord.com/api/webhooks/1462618556113096868/CAMlw9BKGm3TPgap2Li7ZZluaRmrZRNpF87DebZ8BA6WsShV-4OxwSe8TC6bN8Q7eebi"

static std::map<int, time_t> g_LastWebhookTime;
static bool g_CurlInitialized = false;

static const char* GetWebhookURL(EDiscordLogType type)
{
	switch (type)
	{
		case DISCORD_LOG_CHEAT:  return DISCORD_WEBHOOK_CHEAT;
		case DISCORD_LOG_BAN:    return DISCORD_WEBHOOK_BAN;
		case DISCORD_LOG_SYSTEM: return DISCORD_WEBHOOK_SYSTEM;
	}
	return nullptr;
}

static size_t DiscordWriteCallback(void* contents, size_t size, size_t nmemb, void* userp)
{
	size_t total = size * nmemb;
	if (userp && total)
	{
		std::string* s = (std::string*)userp;
		s->append((const char*)contents, total);
	}
	return total;
}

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
)
{
	const char* webhookURL = GetWebhookURL(type);
	if (!webhookURL)
		return;

	if (!g_CurlInitialized)
	{
		curl_global_init(CURL_GLOBAL_DEFAULT);
		g_CurlInitialized = true;
	}

	time_t now = time(nullptr);

	// Anti-spam : 1 alerte / compte / 10 min
	auto it = g_LastWebhookTime.find(accountId);
	if (it != g_LastWebhookTime.end() && (now - it->second) < 600)
		return;

	g_LastWebhookTime[accountId] = now;

	CURL* curl = curl_easy_init();
	if (!curl)
	{
		// sys_log(0, "[DISCORD] curl_easy_init FAILED");
		return;
	}

	// JSON escape inline (pas de helpers externes)
	auto json_escape = [](const char* in) -> std::string
	{
		if (!in) return "";
		std::string out;
		out.reserve(256);

		const unsigned char* p = (const unsigned char*)in;
		while (*p)
		{
			unsigned char c = *p++;
			switch (c)
			{
				case '\\': out += "\\\\"; break;
				case '"':  out += "\\\""; break;
				case '\n': out += "\\n";  break;
				case '\r': out += "\\r";  break;
				case '\t': out += "\\t";  break;
				default:
				{
					// Control chars -> \u00XX
					if (c < 0x20)
					{
						char tmp[7];
						snprintf(tmp, sizeof(tmp), "\\u%04X", (unsigned int)c);
						out += tmp;
					}
					// Non-ASCII bytes -> \u00XX (evite invalid UTF-8)
					else if (c >= 0x80)
					{
						char tmp[7];
						snprintf(tmp, sizeof(tmp), "\\u00%02X", (unsigned int)c);
						out += tmp;
					}
					else
					{
						out.push_back((char)c);
					}
				}
				break;
			}
		}
		return out;
	};

	std::string eSystem  = json_escape(systemName);
	std::string eTitle   = json_escape(title);
	std::string ePlayer  = json_escape(playerName);
	std::string eIP      = json_escape(ip);
	std::string eReason  = json_escape(reason);
	std::string eDetails = json_escape(details);
	std::string eTime    = json_escape(timeStr);

	char json[8192];
	int n = snprintf(json, sizeof(json),
		"{"
			"\"username\":\"%s\","
			"\"embeds\":[{"
				"\"title\":\"%s\","
				"\"color\":16711680,"
				"\"fields\":["
					"{\"name\":\"Player\",\"value\":\"%s\",\"inline\":true},"
					"{\"name\":\"Account\",\"value\":\"%d\",\"inline\":true},"
					"{\"name\":\"IP\",\"value\":\"%s\",\"inline\":false},"
					"{\"name\":\"Reason\",\"value\":\"%s\",\"inline\":true},"
					"{\"name\":\"Details\",\"value\":\"%s\",\"inline\":false},"
					"{\"name\":\"Date\",\"value\":\"%s\",\"inline\":false}"
				"]"
			"}]"
		"}",
		eSystem.c_str(),
		eTitle.c_str(),
		ePlayer.c_str(),
		accountId,
		eIP.c_str(),
		eReason.c_str(),
		eDetails.c_str(),
		eTime.c_str()
	);

	if (n <= 0 || n >= (int)sizeof(json))
	{
		// sys_log(0, "[DISCORD] JSON build FAILED (len=%d)", n);
		curl_easy_cleanup(curl);
		return;
	}

	struct curl_slist* headers = nullptr;
	headers = curl_slist_append(headers, "Content-Type: application/json");
	headers = curl_slist_append(headers, "User-Agent: Metin2-AntiCheat");

	char errorBuffer[CURL_ERROR_SIZE] = {0};
	std::string responseBody;

	curl_easy_setopt(curl, CURLOPT_URL, webhookURL);
	curl_easy_setopt(curl, CURLOPT_POST, 1L);
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
	curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json);
	curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(json));
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 8L);
	curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorBuffer);

	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, DiscordWriteCallback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);

	// SSL
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
	curl_easy_setopt(curl, CURLOPT_CAINFO, "/usr/local/share/certs/ca-root-nss.crt");

	CURLcode res = curl_easy_perform(curl);

	long httpCode = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

	if (res != CURLE_OK)
	{
		// sys_log(0, "[DISCORD] Webhook FAILED: %s | %s",
			// curl_easy_strerror(res),
			// errorBuffer);
	}
	else if (!(httpCode == 200 || httpCode == 204))
	{
		// sys_log(0, "[DISCORD] Webhook HTTP ERROR code=%ld body=%s", httpCode, responseBody.c_str());
	}
	else
	{
		// sys_log(0, "[DISCORD] Webhook SENT OK (%s) http=%ld", ePlayer.c_str(), httpCode);
	}

	curl_slist_free_all(headers);
	curl_easy_cleanup(curl);
}
