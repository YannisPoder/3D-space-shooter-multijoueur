#include "pch.h"
#include "ServerApp.h"
#include <iostream>

#define BORDER_PLUS 50.f
#define BORDER_MINUS - BORDER_PLUS
#define BORDER_SIZE BORDER_PLUS + BORDER_PLUS

static void OnShipTransformCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnShipTransform(addr, msg);
}

static void OnMissileTransformCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnMissileTransform(addr, msg);
}

static void OnSpawnShipCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnSpawnShip(addr, msg);
}

static void OnSpawnMissileCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnSpawnMissile(addr, msg);
}

static void OnDeleteShipCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnDeleteShip(addr, msg);
}

static void OnDeleteMissileCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnDeleteMissile(addr, msg);
}

static void OnConnectRequestCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnConnectRequest(addr, msg);
}

static void OnDisconnectRequestCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnDisconnectRequest(addr, msg);
}

static void OnNameMessageCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnNameMessage(addr, msg);
}

static void OnStatMessageCallback(Network::Address addr, Network::Message* msg)
{
    App::GetInstance().OnStatMessage(addr, msg);
}

App::App()
{
    s_pApp = this;
    CPU_CALLBACK_START(OnStart);
    CPU_CALLBACK_UPDATE(OnUpdate);
    CPU_CALLBACK_EXIT(OnExit);
    CPU_CALLBACK_RENDER(OnRender);

    // Init random
    std::random_device rd;
    m_rng = std::mt19937(rd());
}

App::~App()
{
    m_players.clear();
    m_missiles.clear();
}

void App::OnStart()
{
    m_font.Create(12);

    m_meshShip.CreateSpaceship();

    // Register message types
    m_dispatcher.RegisterMessageType<ShipTransformMessage>(OnShipTransformCallback);
    m_dispatcher.RegisterMessageType<MissileTransformMessage>(OnMissileTransformCallback);
    m_dispatcher.RegisterMessageType<SpawnShipMessage>(OnSpawnShipCallback);
    m_dispatcher.RegisterMessageType<SpawnMissileMessage>(OnSpawnMissileCallback);
    m_dispatcher.RegisterMessageType<DeleteShipMessage>(OnDeleteShipCallback);
    m_dispatcher.RegisterMessageType<DeleteMissileMessage>(OnDeleteMissileCallback);
	m_dispatcher.RegisterMessageType<ConnectMessage>(OnConnectRequestCallback);
	m_dispatcher.RegisterMessageType<DisconnectMessage>(OnDisconnectRequestCallback);
    m_dispatcher.RegisterMessageType<NameMessage>(OnNameMessageCallback);
	m_dispatcher.RegisterMessageType<StatMessage>(OnStatMessageCallback);

    // Bind server
    Network::Address bindAddr("0.0.0.0", 1888);
    m_networkManager.Bind(bindAddr);

    // Setup spawn zone
    m_spawnZone = { BORDER_MINUS, BORDER_PLUS, BORDER_MINUS, BORDER_PLUS, BORDER_MINUS, BORDER_PLUS };

    m_message = "Server started on port 1888";
}

void App::OnUpdate()
{
    float dt = cpuTime.delta;
    m_networkManager.Update();

    std::pair<Network::Address, Network::Package> received;
    while (m_networkManager.Pull(received))
    {
        uint32_t playerId = received.second.Header().clientID;
		m_players[playerId].isAfkTime = 0.0f;

        if (m_players.find(playerId) == m_players.end())
        {
            m_players[playerId] = PlayerData();
            m_players[playerId].addr = received.first;
            m_message = "New player connected: " + std::to_string(playerId);
        }
        else
            m_players[playerId].addr = received.first;

        m_dispatcher.Dispatch(received);
    }

    for (auto & [id, data] : m_players)
    {
        if (!data.isConnected) 
            continue;
        
        data.isAfkTime += dt;
        if (data.isAfkTime >= 30.0f)
        {
            data.isConnected = false;
            data.isAlive = false;
            delete data.ship;
            data.ship = nullptr;
            m_message = "Player " + std::to_string(id) + " disconnected due to inactivity.";
            
			DisconnectMessage disconnectMsg;
			disconnectMsg.clientId = id;
			Network::Package disconnectPacket = m_dispatcher.CreatePackage(&disconnectMsg);
			m_networkManager.SendPackage(disconnectPacket, data.addr);
			BroadcastDeleteShip(id);
        }
	}

    UpdateMissiles(dt);
    CheckCollisions();
}

void App::OnExit()
{
    for (auto& [id, data] : m_players)
        delete data.ship;
}

void App::OnRender(int pass)
{
    if (pass == CPU_PASS_UI_END)
    {
        std::string info = "=== SERVEUR ===\n";
		int nb_online = 0;
        for (auto& [id, data] : m_players)
        {
            if (data.isConnected)
            {
                nb_online++;
            }
		}
        info += "Joueurs connectes: " + std::to_string(nb_online) + "\n";
        info += "Missiles actifs: " + std::to_string(m_missiles.size()) + "\n";
        info += "\n" + m_message;

        info += "\n\n--- Joueurs ---";
        for (auto& [id, data] : m_players)
        {
            if (!data.isConnected)
				continue;
            info += "\n[" + std::to_string(id) + "] ";
            info += data.isAlive ? "ALIVE" : "DEAD";
            if (data.ship != nullptr)
            {
                XMFLOAT3 pos = data.ship->GetPosition();
                info += " (" + std::to_string((int)pos.x) + ", " + 
                               std::to_string((int)pos.y) + ", " + 
                               std::to_string((int)pos.z) + ")";
            }
			info += " | " + data.name;
			info += " | Score: " + std::to_string(data.score);
			info += " | Deaths: " + std::to_string(data.deaths);
        }

        cpuDevice.DrawText(&m_font, info.c_str(), 10, 10, CPU_TEXT_LEFT);
    }
}

bool App::IsPlayerNear(float x, float y, float z, float range)
{
    for (auto& [id, data] : m_players)
    {
        if (data.ship == nullptr) 
            continue;

        XMFLOAT3 pos = data.ship->GetPosition();
        float distSq = (pos.x - x) * (pos.x - x) +
                       (pos.y - y) * (pos.y - y) +
                       (pos.z - z) * (pos.z - z);

        if (distSq <= range * range)
            return true;
    }
    return false;
}

XMFLOAT3 App::GetRandomSpawnPosition()
{
    std::uniform_real_distribution<float> distX(m_spawnZone.minX, m_spawnZone.maxX);
    std::uniform_real_distribution<float> distY(m_spawnZone.minY, m_spawnZone.maxY);
    std::uniform_real_distribution<float> distZ(m_spawnZone.minZ, m_spawnZone.maxZ);

    XMFLOAT3 pos;
    int maxAttempts = 10;
    do
    {
        pos.x = distX(m_rng);
        pos.y = distY(m_rng);
        pos.z = distZ(m_rng);
        maxAttempts--;
    } while (IsPlayerNear(pos.x, pos.y, pos.z, 5.0f) && maxAttempts > 0);

    return pos;
}

void App::UpdateMissiles(float dt)
{
    std::vector<uint32_t> toDelete;

    for (auto& [id, missile] : m_missiles)
    {
        missile.posX += missile.dirX * missile.speed * dt;
        missile.posY += missile.dirY * missile.speed * dt;
        missile.posZ += missile.dirZ * missile.speed * dt;

        if (missile.posX < BORDER_MINUS || missile.posX > BORDER_PLUS ||
            missile.posY < BORDER_MINUS || missile.posY > BORDER_PLUS ||
            missile.posZ < BORDER_MINUS || missile.posZ > BORDER_PLUS)
        {
            toDelete.push_back(id);
        }
        else
			BroadcastMissileTransform(id);
    }

    for (uint32_t id : toDelete)
    {
        m_missiles.erase(id);
        BroadcastDeleteMissile(id);
    }
}

void App::CheckCollisions()
{
    std::vector<uint32_t> missilesToDelete;
    std::vector<uint32_t> shipsToDelete;

    for (auto& [missileId, missile] : m_missiles)
    {
        for (auto& [playerId, playerData] : m_players)
        {
            if (playerId == missile.ownerId) 
                continue;

            if (playerData.ship == nullptr || !playerData.isAlive) 
                continue;

            cpu_entity* player = playerData.ship->GetEntity();
            XMFLOAT3 missilePos(missile.posX, missile.posY, missile.posZ);

            if (cpu::SphereSphere(player->sphere.center, player->sphere.radius, missilePos, m_missileHitRadius))
            {
                missilesToDelete.push_back(missileId);
                shipsToDelete.push_back(playerId);
                m_message = "Player " + std::to_string(playerId) + " was hit by missile from " + std::to_string(missile.ownerId);
            }
        }
    }

    for (auto it = m_players.begin(); it != m_players.end(); ++it)
    {
        if (it->second.isAlive == false || it->second.ship == nullptr)
            continue;

        XMFLOAT3 pos = it->second.ship->GetPosition();

        if (pos.x < BORDER_MINUS || pos.x > BORDER_PLUS ||
            pos.y < BORDER_MINUS || pos.y > BORDER_PLUS ||
            pos.z < BORDER_MINUS || pos.z > BORDER_PLUS)
        {
            shipsToDelete.push_back(it->first);
            continue;
        }

        for (auto yt = it; yt != m_players.end(); ++yt)
        {
            if (it == yt)
                continue;

            if (yt->second.isAlive == false || yt->second.ship == nullptr)
                continue;

            cpu_entity* firstEntity = it->second.ship->GetEntity();
            cpu_entity* secondEntity = yt->second.ship->GetEntity();

            if (cpu::SphereSphere(firstEntity->sphere.center, firstEntity->sphere.radius, secondEntity->sphere.center, secondEntity->sphere.radius))
            {
                shipsToDelete.push_back(it->first);
                shipsToDelete.push_back(yt->first);
                m_message = "Player " + std::to_string(it->first) + " was hit by Player " + std::to_string(yt->first);

				it->second.score += 1;
				yt->second.score += 1;
            }
        }
    }


    for (uint32_t id : missilesToDelete)
    {
        if (m_missiles.contains(id) == false)
            continue;

		m_players[m_missiles[id].ownerId].score += 1;
        m_missiles.erase(id);
        BroadcastDeleteMissile(id);
    }

    for (uint32_t id : shipsToDelete)
    {
        if (m_players[id].isAlive == false)
            continue;

        m_players[id].isAlive = false;
        delete m_players[id].ship;
        m_players[id].ship = nullptr;
		m_players[id].deaths += 1;

		BroadcastPlayerStat(id);
        BroadcastDeleteShip(id);
    }
}

void App::OnShipTransform(Network::Address addr, Network::Message* msg)
{
    ShipTransformMessage* transformMsg = static_cast<ShipTransformMessage*>(msg);
    uint32_t playerId = transformMsg->entityId;

    auto it = m_players.find(playerId);
    if (it == m_players.end() || it->second.ship == nullptr)
        return;

    it->second.ship->SetPosition(transformMsg->posX, transformMsg->posY, transformMsg->posZ);
    it->second.ship->SetRotation(transformMsg->quatX, transformMsg->quatY, 
                                 transformMsg->quatZ, transformMsg->quatW);

    BroadcastShipTransform(playerId);
}

void App::OnMissileTransform(Network::Address addr, Network::Message* msg)
{
}

void App::OnSpawnShip(Network::Address addr, Network::Message* msg)
{
    SpawnShipMessage* spawnMsg = static_cast<SpawnShipMessage*>(msg);
    uint32_t playerId = spawnMsg->entityId;

    if (m_players[playerId].ship != nullptr)
        delete m_players[playerId].ship;

    m_players[playerId].ship = new PlayerShip(playerId);
    m_players[playerId].ship->SetPosition(spawnMsg->posX, spawnMsg->posY, spawnMsg->posZ);
    m_players[playerId].ship->SetRotation(spawnMsg->quatX, spawnMsg->quatY, spawnMsg->quatZ, spawnMsg->quatW);
    m_players[playerId].isAlive = true;
    m_players[playerId].addr = addr;

    m_message = "Player " + std::to_string(playerId) + " spawned";

    BroadcastSpawnShip(playerId);
}

void App::OnSpawnMissile(Network::Address addr, Network::Message* msg)
{
    SpawnMissileMessage* spawnMsg = static_cast<SpawnMissileMessage*>(msg);

    uint32_t missileId = m_nextMissileId++;

    MissileData missile;
    missile.ownerId = spawnMsg->ownerId;
    missile.posX = spawnMsg->posX;
    missile.posY = spawnMsg->posY;
    missile.posZ = spawnMsg->posZ;
    missile.dirX = spawnMsg->dirX;
    missile.dirY = spawnMsg->dirY;
    missile.dirZ = spawnMsg->dirZ;
    missile.speed = spawnMsg->speed;

    m_missiles[missileId] = missile;

    BroadcastSpawnMissile(missileId);
}

void App::OnDeleteShip(Network::Address addr, Network::Message* msg)
{
    DeleteShipMessage* deleteMsg = static_cast<DeleteShipMessage*>(msg);
    uint32_t playerId = deleteMsg->entityId;

    auto it = m_players.find(playerId);
    if (it == m_players.end()) return;

    if (it->second.ship != nullptr)
    {
        delete it->second.ship;
        it->second.ship = nullptr;
    }
    it->second.isAlive = false;

    BroadcastDeleteShip(playerId);
}

void App::OnDeleteMissile(Network::Address addr, Network::Message* msg)
{
}

void App::OnConnectRequest(Network::Address addr, Network::Message* msg)
{
    ConnectMessage* connectMsg = static_cast<ConnectMessage*>(msg);
    uint32_t playerId = connectMsg->clientId;
    if (m_players.find(playerId) == m_players.end())
    {
        m_players[playerId] = PlayerData();
        m_players[playerId].addr = addr;
		m_players[playerId].isConnected = true;
		m_players[playerId].isAfkTime = 0.0f;
        m_message = "New player connected: " + std::to_string(playerId);
    }
    else
    {
        m_players[playerId].addr = addr;
	    m_players[playerId].isConnected = true;
		m_players[playerId].isAfkTime = 0.0f;
		m_message = "Player reconnected: " + std::to_string(playerId);
    }
	ConnectMessage responseMsg;
	responseMsg.clientId = playerId;
	Network::Package packet = m_dispatcher.CreatePackage(&responseMsg);
	m_networkManager.SendPackage(packet, addr);

	BroadcastStartGame(playerId);
}

void App::OnDisconnectRequest(Network::Address addr, Network::Message* msg)
{
    DisconnectMessage* disconnectMsg = static_cast<DisconnectMessage*>(msg);
    uint32_t playerId = disconnectMsg->clientId;
    auto it = m_players.find(playerId);
    if (it == m_players.end()) return;
    if (it->second.ship != nullptr)
    {
        delete it->second.ship;
        it->second.ship = nullptr;
    }
    it->second.isAlive = false;
	it->second.isConnected = false;
    m_message = "Player disconnected: " + std::to_string(playerId);
	DisconnectMessage responseMsg;
	responseMsg.clientId = playerId;
	Network::Package packet = m_dispatcher.CreatePackage(&responseMsg);
	m_networkManager.SendPackage(packet, addr);
    BroadcastDeleteShip(playerId);
}

void App::OnNameMessage(Network::Address addr, Network::Message* msg)
{
    NameMessage* nameMsg = static_cast<NameMessage*>(msg);
    uint32_t playerId = nameMsg->clientId;

    auto it = m_players.find(playerId);
    if (it == m_players.end()) return;

	std::string newName = nameMsg->name;

    if (newName == it->second.name)
		return;

    if ((newName == "" || newName.empty()) && !it->second.name.empty())
        newName = it->second.name;

    it->second.name = nameMsg->name;
    it->second.addr = addr;

    m_message = "Player " + std::to_string(playerId) + " set name: " + it->second.name;

    BroadcastPlayerName(playerId);

    for (auto& [id, data] : m_players)
    {
        if (id == playerId || !data.isConnected || data.name.empty()) continue;

        NameMessage existingName;
        existingName.clientId = id;
        existingName.name = data.name;

        Network::Package packet = m_dispatcher.CreatePackage(&existingName);
        m_networkManager.SendPackage(packet, addr);
    }
}

void App::OnStatMessage(Network::Address addr, Network::Message* msg)
{
    StatMessage* statMsg = static_cast<StatMessage*>(msg);
    uint32_t playerId = statMsg->clientId;
    auto it = m_players.find(playerId);
    if (it == m_players.end()) return;
    it->second.score = statMsg->score;
    it->second.deaths = statMsg->deaths;
	BroadcastPlayerStat(playerId);
}

void App::BroadcastPlayerName(uint32_t playerId)
{
    auto it = m_players.find(playerId);
    if (it == m_players.end()) return;

    NameMessage nameMsg;
    nameMsg.clientId = playerId;
    nameMsg.name = it->second.name;

    Network::Package packet = m_dispatcher.CreatePackage(&nameMsg);

    for (auto& [id, data] : m_players)
    {
        if (!data.isConnected) 
            continue;

        m_networkManager.SendPackage(packet, data.addr);
    }
}

void App::BroadcastShipTransform(uint32_t playerId)
{
    ShipTransformMessage msg;
    msg.entityId = playerId;
    msg.posX = m_players[playerId].ship->GetPosition().x;
    msg.posY = m_players[playerId].ship->GetPosition().y;
    msg.posZ = m_players[playerId].ship->GetPosition().z;
    XMFLOAT4 rot = m_players[playerId].ship->GetRotation();
    msg.quatX = rot.x; msg.quatY = rot.y;
    msg.quatZ = rot.z; msg.quatW = rot.w;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);

    for (auto& [id, data] : m_players)
    {
        if (id == playerId) 
            continue;

        if (!data.isConnected) 
			continue;

        m_networkManager.SendPackage(packet, data.addr);
    }
}

void App::BroadcastMissileTransform(uint32_t missileId)
{
    MissileTransformMessage msg;
    msg.entityId = missileId;
    msg.posX = m_missiles[missileId].posX;
    msg.posY = m_missiles[missileId].posY;
    msg.posZ = m_missiles[missileId].posZ;
    msg.dirX = m_missiles[missileId].dirX;
    msg.dirY = m_missiles[missileId].dirY;
    msg.dirZ = m_missiles[missileId].dirZ;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);

    for (auto& [id, data] : m_players)
    {
        if (!data.isConnected)
            continue;
    
        m_networkManager.SendPackage(packet, data.addr);
    }        
}

void App::BroadcastSpawnShip(uint32_t playerId)
{
    if (m_players[playerId].ship == nullptr)
		return;

    SpawnShipMessage msg;
    msg.entityId = playerId;
    msg.posX = m_players[playerId].ship->GetPosition().x;
    msg.posY = m_players[playerId].ship->GetPosition().y;
    msg.posZ = m_players[playerId].ship->GetPosition().z;
    XMFLOAT4 rot = m_players[playerId].ship->GetRotation();
    msg.quatX = rot.x; msg.quatY = rot.y;
    msg.quatZ = rot.z; msg.quatW = rot.w;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);

    for (auto& [id, data] : m_players)
    {
        if (id == playerId)
            continue;

        if (!data.isConnected)
			continue;

        m_networkManager.SendPackage(packet, data.addr);
    }
}

void App::BroadcastSpawnMissile(uint32_t missileId)
{
    SpawnMissileMessage msg;
    msg.entityId = missileId;
    msg.ownerId = m_missiles[missileId].ownerId;
    msg.posX = m_missiles[missileId].posX;
    msg.posY = m_missiles[missileId].posY;
    msg.posZ = m_missiles[missileId].posZ;
    msg.dirX = m_missiles[missileId].dirX;
    msg.dirY = m_missiles[missileId].dirY;
    msg.dirZ = m_missiles[missileId].dirZ;
    msg.speed = m_missiles[missileId].speed;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);

    for (auto& [id, data] : m_players)
    {
        if (!data.isConnected)
			continue;

        m_networkManager.SendPackage(packet, data.addr);
    }    
}

void App::BroadcastDeleteShip(uint32_t playerId)
{
    DeleteShipMessage msg;
    msg.entityId = playerId;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);

    for (auto& [id, data] : m_players)
    {
		if (!data.isConnected)
			continue;

        m_networkManager.SendPackage(packet, data.addr);
    }
}

void App::BroadcastDeleteMissile(uint32_t missileId)
{
    DeleteMissileMessage msg;
    msg.entityId = missileId;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);

    for (auto& [id, data] : m_players)
    {
		if (!data.isConnected)
			continue;

        m_networkManager.SendPackage(packet, data.addr);
    }
}

void App::BroadcastPlayerStat(uint32_t playerId)
{
    StatMessage msg;
    msg.clientId = playerId;
    msg.score = m_players[playerId].score;
    msg.deaths = m_players[playerId].deaths;
    Network::Package packet = m_dispatcher.CreatePackage(&msg);
    for (auto& [id, data] : m_players)
    {
        if (!data.isConnected)
			continue;

        m_networkManager.SendPackage(packet, data.addr);
    }
}

void App::BroadcastStartGame(uint32_t playerId)
{
    for (auto& [id, data] : m_players)
    {
        if (id == playerId)
            continue;

		if (!data.isConnected)  
            continue;
        if (data.isAlive && data.ship != nullptr)
        {
            SpawnShipMessage spawnMsg;
            spawnMsg.entityId = id;
            spawnMsg.posX = data.ship->GetPosition().x;
            spawnMsg.posY = data.ship->GetPosition().y;
            spawnMsg.posZ = data.ship->GetPosition().z;
            XMFLOAT4 rot = data.ship->GetRotation();
            spawnMsg.quatX = rot.x; spawnMsg.quatY = rot.y;
            spawnMsg.quatZ = rot.z; spawnMsg.quatW = rot.w;
            Network::Package packet = m_dispatcher.CreatePackage(&spawnMsg);
            m_networkManager.SendPackage(packet, m_players[playerId].addr);
		}
        if (data.isAlive)
        {
			StatMessage statMsg;
			statMsg.clientId = id;
			statMsg.score = data.score;
			statMsg.deaths = data.deaths;
			Network::Package packet = m_dispatcher.CreatePackage(&statMsg);
			m_networkManager.SendPackage(packet, m_players[playerId].addr);
        }

        NameMessage nameMsg;
        nameMsg.name = data.name;
        nameMsg.clientId = id;
        Network::Package packet = m_dispatcher.CreatePackage(&nameMsg);
        m_networkManager.SendPackage(packet, m_players[playerId].addr);
    }

    for (auto& [missileId, missile] : m_missiles)
    {
        SpawnMissileMessage spawnMsg;
        spawnMsg.entityId = missileId;
        spawnMsg.ownerId = missile.ownerId;
        spawnMsg.posX = missile.posX;
        spawnMsg.posY = missile.posY;
        spawnMsg.posZ = missile.posZ;
        spawnMsg.dirX = missile.dirX;
        spawnMsg.dirY = missile.dirY;
        spawnMsg.dirZ = missile.dirZ;
        spawnMsg.speed = missile.speed;
        Network::Package packet = m_dispatcher.CreatePackage(&spawnMsg);
        m_networkManager.SendPackage(packet, m_players[playerId].addr);
    }
}