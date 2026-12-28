#include "stdafx.h"
#include "GameMain.h"
#include "GuardLink.h"
#include "JSProtocol.h"
#include "MiniDump.h"
#include "QueueTimer.h"
#include "ServerDisplayer.h"
#include "ServerInfo.h"
#include "PacketTrace.h"
#include "Path.h"
#include "SocketManager.h"
#include "SocketManagerUdp.h"
#include "Util.h"
#include "SkinSystem.h"
#include "Notice.h"
#include "User.h"

void CheckEditorReload()
{
	static DWORD lastCheck = 0;
	static time_t lastReloadSeconds = 0;
	static long lastReloadNanoseconds = -1;
	DWORD now = GetTickCount();
	if ((now - lastCheck) < 10000)
	{
		return;
	}
	lastCheck = now;

	const char* flagPath = gPath.GetFullPath("EditorReload.flag");
	struct stat flagInfo;
	if (stat(flagPath, &flagInfo) != 0)
	{
		return;
	}

	if (flagInfo.st_mtim.tv_sec == lastReloadSeconds && flagInfo.st_mtim.tv_nsec == lastReloadNanoseconds)
	{
		return;
	}

	FILE* file;
	if (fopen_s(&file, flagPath, "r") != 0)
	{
		return;
	}

	char data[512] = { 0 };
	size_t bytes = fread(data, 1, sizeof(data) - 1, file);
	fclose(file);

	if (bytes == 0)
	{
		return;
	}

	// Cada GameServer guarda sua propria marca de processamento. O arquivo nao
	// e apagado para que Low e Hard possam consumir o mesmo pedido do editor.
	lastReloadSeconds = flagInfo.st_mtim.tv_sec;
	lastReloadNanoseconds = flagInfo.st_mtim.tv_nsec;

	for (size_t i = 0; i < bytes; i++)
	{
		data[i] = (char)tolower((unsigned char)data[i]);
	}

	const char* delimiters = " ,;\t\r\n";
	char* token = strtok(data, delimiters);
	while (token != 0)
	{
		if (_stricmp(token, "all") == 0)
		{
			gServerInfo.ReloadAll();
			LogAdd(LOG_BLUE, "[ServerInfo] ReloadAll by editor flag");
		}
		else if (_stricmp(token, "common") == 0)
		{
			gServerInfo.ReadCommonInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Common reloaded by editor flag");
		}
		else if (_stricmp(token, "shop") == 0)
		{
			gServerInfo.ReadShopInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Shop reloaded by editor flag");
		}
		else if (_stricmp(token, "monster") == 0)
		{
			gServerInfo.ReloadMonsterInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Monster reloaded by editor flag");
		}
		else if (_stricmp(token, "spawns") == 0)
		{
			gServerInfo.ReloadSpawns();
		}
		else if (_stricmp(token, "move") == 0 || _stricmp(token, "gate") == 0)
		{
			gServerInfo.ReadMoveInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Move reloaded by editor flag");
		}
		else if (_stricmp(token, "quest") == 0)
		{
			gServerInfo.ReadQuestInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Quest reloaded by editor flag");
		}
		else if (_stricmp(token, "util") == 0)
		{
			gServerInfo.ReadUtilInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Util reloaded by editor flag");
		}
		else if (_stricmp(token, "item") == 0)
		{
			gServerInfo.ReadItemInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Item reloaded by editor flag");
		}
		else if (_stricmp(token, "skill") == 0)
		{
			gServerInfo.ReadSkillInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Skill reloaded by editor flag");
		}
		else if (_stricmp(token, "event") == 0)
		{
			gServerInfo.ReadEventInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Event reloaded by editor flag");
		}
		else if (_stricmp(token, "eventitembag") == 0)
		{
			gServerInfo.ReadEventItemBagInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] EventItemBag reloaded by editor flag");
		}
		else if (_stricmp(token, "chaosmix") == 0)
		{
			gServerInfo.ReadChaosMixInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] ChaosMix reloaded by editor flag");
		}
		else if (_stricmp(token, "command") == 0)
		{
			gServerInfo.ReadCommandInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Command reloaded by editor flag");
		}
		else if (_stricmp(token, "skins") == 0)
		{
			gSkinSystem.Load(gPath.GetFullPath(""));
			LogAdd(LOG_BLUE, "[ServerInfo] Skins reloaded by editor flag");
		}
		else if (_stricmp(token, "custom") == 0)
		{
			gServerInfo.ReadCustomInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Custom reloaded by editor flag");
		}
		else if (_stricmp(token, "character") == 0)
		{
			gServerInfo.ReadCharacterInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Character reloaded by editor flag");
		}
		else if (_stricmp(token, "map") == 0)
		{
			gServerInfo.ReadMapInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Map reloaded by editor flag");
		}
		else if (_stricmp(token, "mapmanager") == 0)
		{
			gServerInfo.ReadMapManagerInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] MapManager reloaded by editor flag");
		}
		else if (_stricmp(token, "hack") == 0)
		{
			gServerInfo.ReadHackInfo();
			LogAdd(LOG_BLUE, "[ServerInfo] Hack reloaded by editor flag");
		}

		token = strtok(0, delimiters);
	}
}


// Pedido do painel: deadline Unix compartilhado, confirmado separadamente por sala.
void CheckMapMaintenance()
{
    static time_t activeDeadline = 0;
    static int lastRemaining = -1;
    FILE* file = fopen(gPath.GetFullPath("MapMaintenance.flag"), "r");
    if (!file) return;
    long long value = 0;
    int parsed = fscanf(file, "%lld", &value);
    fclose(file);
    time_t now = time(nullptr);
    if (parsed != 1 || value <= 0 || value > (long long)now + 120) return;
    time_t deadline = (time_t)value;
    if (deadline != activeDeadline) {
        if (deadline <= now) return;
        activeDeadline = deadline;
        lastRemaining = -1;
    }
    int remaining = (int)(deadline - now);
    if (remaining == lastRemaining) return;
    if (remaining > 0 && (lastRemaining == -1 || remaining == 30 || remaining == 10 || remaining <= 5)) {
        gNotice.GCNoticeSendToAll(0, "[MuZeus] Troca de mapa: servidor reinicia em %d segundos. Abra o jogo novamente apos a atualizacao.", remaining);
        LogAdd(LOG_BLUE, "[MapMaintenance] Reinicio em %d segundos", remaining);
    }
    if (remaining <= 0 && lastRemaining > 0) {
        gNotice.GCNoticeSendToAll(0, "[MuZeus] Reiniciando para aplicar o mapa. Abra novamente pelo launcher ou recarregue o /play.");
        gObjAllLogOut();
        char name[80];
        snprintf(name, sizeof(name), "MapMaintenanceReady-%d.flag", (int)gServerInfo.m_ServerPort);
        FILE* ready = fopen(gPath.GetFullPath(name), "w");
        if (ready) { fprintf(ready, "%lld\n", value); fclose(ready); }
        LogAdd(LOG_BLUE, "[MapMaintenance] Jogadores desconectados para a troca de mapa");
    }
    lastRemaining = remaining;
}

int main()
{
	setlocale(LC_ALL, "C");

	CMiniDump::Start();

	SetLargeRand();

	gServerInfo.ReadStartupInfo("GameServerInfo", "./Data/GameServerInfo - StartUp.dat");

	gServerDisplayer.Init(nullptr);

	WSADATA wsa {};

	if (WSAStartup(MAKEWORD(2, 2), &wsa) == 0)
	{
		PacketTraceInit(gServerInfo.m_ServerPort);

		if (gSocketManager.Start((WORD)gServerInfo.m_ServerPort) == 0)
		{
			LogAdd(LOG_RED, "Could not start GameServer");
		}
		else
		{
			GameMainInit(nullptr);

#ifdef MU_GUARD
			// MU-Guard: latido con mu-guard (sólo si Data/Guard/Guard.toml lo activa).
			gGuardLink.Start(gPath.GetFullPath(""));
#endif

			JoinServerConnect();

			DataServerConnect();

			gSocketManagerUdp.Connect(gServerInfo.m_ConnectServerAddress, (WORD)gServerInfo.m_ConnectServerPort);

			gQueueTimer.CreateTimer(QUEUE_TIMER_MONSTER, 100, &QueueTimerCallback);
			gQueueTimer.CreateTimer(QUEUE_TIMER_MONSTER_MOVE, 100, &QueueTimerCallback);
			gQueueTimer.CreateTimer(QUEUE_TIMER_EVENT, 100, &QueueTimerCallback);
			gQueueTimer.CreateTimer(QUEUE_TIMER_VIEWPORT, 1000, &QueueTimerCallback);
			gQueueTimer.CreateTimer(QUEUE_TIMER_FIRST, 1000, &QueueTimerCallback);
			gQueueTimer.CreateTimer(QUEUE_TIMER_CLOSE, 1000, &QueueTimerCallback);
			gQueueTimer.CreateTimer(QUEUE_TIMER_ACCOUNT_LEVEL, 60000, &QueueTimerCallback);
		}
	}
	else
	{
		LogAdd(LOG_RED, "WSAStartup() failed with error: %d", WSAGetLastError());
	}

	auto nextFast = std::chrono::steady_clock::now();
	auto nextSlow = std::chrono::steady_clock::now();

	while (true)
	{
		auto now = std::chrono::steady_clock::now();
		if (now >= nextFast)
		{
			CheckMapMaintenance();
			GJServerUserInfoSend();
			ConnectServerInfoSend();
			nextFast = now + std::chrono::seconds(1);
		}

		if (now >= nextSlow)
		{
			JoinServerReconnect(nullptr);
			DataServerReconnect(nullptr);
			CheckEditorReload();
			nextSlow = now + std::chrono::seconds(10);
		}

		Sleep(1);
	}

	CMiniDump::Clean();

	return 0;
}
