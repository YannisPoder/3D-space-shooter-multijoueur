#include "pch.h"
#include "ClientApp.h"
#include <iostream>
#include <Windows.h>

#ifndef CPU_PI
#define CPU_PI 3.14159265358979323846f
#endif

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

void App::ShowConnectionConsole()
{
    AllocConsole();
    FILE* pFile = nullptr;
    freopen_s(&pFile, "CONIN$", "r", stdin);
    freopen_s(&pFile, "CONOUT$", "w", stdout);

    std::cout << "========================================" << std::endl;
    std::cout << "       Configuration de connexion       " << std::endl;
    std::cout << "           '-' Pour Defaut              " << std::endl;
    std::cout << "========================================" << std::endl;

    std::cout << "Adresse IP du serveur (defaut: 127.0.0.1): ";
    std::cin >> m_serverIp;
    if (m_serverIp.empty() || m_serverIp == "-")
    {
        m_serverIp = "127.0.0.1";
    }
    std::cout << "Port du serveur (defaut: 1888): ";
    std::cin >> m_serverPort;
    if (m_serverPort.empty() || m_serverPort == "-")
    {
        m_serverPort = "1888";
    }
    std::string playerName;
    std::cout << "Votre pseudo: ";
    std::cin >> playerName;
    if (playerName.empty() || playerName == "-")
    {
        playerName = "Player";
    }

    std::cout << std::endl;
    std::cout << "Connexion a " << m_serverIp << ":" << m_serverPort << std::endl;
    std::cout << "Pseudo: " << playerName << std::endl;
    std::cout << "========================================" << std::endl;
	fclose(stdin);
	fclose(stdout);
    FreeConsole();
    m_message = playerName;
}

void App::SpawnExplosion(XMFLOAT3 position)
{
    cpuEngine.GetParticleData()->Create(100000);
    cpuEngine.GetParticlePhysics()->gy = -0.5f;
    cpu_particle_emitter* pExplosion = cpuEngine.CreateParticleEmitter();
    pExplosion->pos = position;

    pExplosion->density = 50000.0f;

    pExplosion->colorMin = cpu::ToColor(255, 200, 0);
    pExplosion->colorMax = cpu::ToColor(255, 50, 0);

    //pExplosion->spread = CPU_PI;
    pExplosion->speedMin = 5.0f;
    pExplosion->speedMax = 15.0f;

    pExplosion->durationMin = 1.f;
    pExplosion->durationMax = 1.5f;

	Emitter* emitter = new Emitter();
	emitter->emitter = *pExplosion;
    emitter->lifetime = 0.0f;
	m_explosions.push_back(emitter);
}

bool App::IsIpAddress(const std::string& ip)
{
    int segments = 0;
    int chCount = 0;
    for (char c : ip)
    {
        if (c == '.')
        {
            if (chCount == 0) return false;
            segments++;
            chCount = 0;
        }
        else if (isdigit(c))
        {
            chCount++;
            if (chCount > 3) return false;
        }
        else
        {
            return false;
        }
    }
    if (chCount == 0) return false;
    segments++;
    return segments == 4;
}

bool App::IsPortNumber(const std::string& port)
{
    for (char c : port)
    {
        if (!isdigit(c))
            return false;
    }
    int portNum = std::stoi(port);
    return portNum > 0 && portNum <= 65535;
}

App::App()
{
    s_pApp = this;
    CPU_CALLBACK_START(OnStart);
    CPU_CALLBACK_UPDATE(OnUpdate);
    CPU_CALLBACK_EXIT(OnExit);
    CPU_CALLBACK_RENDER(OnRender);

    ShowCursor(false);
}

App::~App()
{
    m_missiles.clear();
	m_explosions.clear();
}

void App::OnStart()
{  
    m_dispatcher.RegisterMessageType<ConnectMessage>(OnConnectRequestCallback);
    m_dispatcher.RegisterMessageType<DisconnectMessage>(OnDisconnectRequestCallback);
    m_dispatcher.RegisterMessageType<NameMessage>(OnNameMessageCallback);
    m_dispatcher.RegisterMessageType<StatMessage>(OnStatMessageCallback);
    m_dispatcher.RegisterMessageType<ShipTransformMessage>(OnShipTransformCallback);
    m_dispatcher.RegisterMessageType<MissileTransformMessage>(OnMissileTransformCallback);
    m_dispatcher.RegisterMessageType<SpawnShipMessage>(OnSpawnShipCallback);
    m_dispatcher.RegisterMessageType<SpawnMissileMessage>(OnSpawnMissileCallback);
    m_dispatcher.RegisterMessageType<DeleteShipMessage>(OnDeleteShipCallback);
    m_dispatcher.RegisterMessageType<DeleteMissileMessage>(OnDeleteMissileCallback);

    m_font.Create(12);

    m_meshMissile.CreateSphere(0.2f, 10, 10);
    m_materialMissile.ps = MissileShader;

    m_meshShip.CreateSpaceship();

    cpuEngine.GetCamera()->transform.pos.z = -5.0f;

    SpawnZone zone = { -50.0f, 50.0f, 0.0f, 0.0f, -50.0f, 50.0f };
    m_playerManager.SetSpawnZone(zone);
    m_playerManager.SetLocalPlayerId(m_networkManager.GetId());

    ConnectMessage connectMsg;
    connectMsg.clientId = m_playerManager.GetLocalPlayerId();
    Network::Package connectPacket = m_dispatcher.CreatePackage(&connectMsg);

    std::string playerName;

    do {
        ShowConnectionConsole();

        if (!IsIpAddress(m_serverIp))
        {
            continue;
        }

        if (!IsPortNumber(m_serverPort))
        {
            continue;
		}

        playerName = m_message;
        m_message.clear();

        int port = std::stoi(m_serverPort);
        m_serverAddr = Network::Address(m_serverIp, static_cast<uint16_t>(port));

        if (!m_networkManager.SendPackage(connectPacket, m_serverAddr))
        {
            m_isConnected = false;
            m_message = "Failed to connect to server.";
            return;
        }

        float waitingTime = 0.0f;
        std::chrono::time_point<std::chrono::steady_clock> startingTime = std::chrono::high_resolution_clock::now();

        while (waitingTime < 5.0f)
        {
            m_networkManager.Update();
            std::chrono::time_point<std::chrono::steady_clock> currentTime = std::chrono::high_resolution_clock::now();
            std::chrono::duration<float> delta = currentTime - startingTime;
            startingTime = currentTime;
            waitingTime += delta.count();

            std::pair<Network::Address, Network::Package> pair;
            while (m_networkManager.Pull(pair))
            {
                m_dispatcher.Dispatch(pair);
            }

            if (m_isConnected)
                break;
        }

    } while (!m_isConnected);

    Player* localPlayer = m_playerManager.CreatePlayer(m_playerManager.GetLocalPlayerId());
    if (localPlayer)
    {
        localPlayer->SetName(playerName);
    }
}

void App::OnUpdate()
{
    if (!m_isConnected)
    {
        ConnectMessage connectMsg;
        connectMsg.clientId = m_playerManager.GetLocalPlayerId();
        Network::Package connectPacket = m_dispatcher.CreatePackage(&connectMsg);
        if (!m_networkManager.SendPackage(connectPacket, m_serverAddr))
        {
            m_isConnected = false;
            m_message = "Failed to connect to server.";
            return;
        }
    }

    for (auto it = m_missiles.begin(); it != m_missiles.end(); )
    {
        if (it->second->lifetime > .5f)
        {
            cpuEngine.Release(it->second);
            it = m_missiles.erase(it);			
        }
        else
        {
            ++it;
		}
	}

    float dt = cpuTime.delta;
    
    if (cpuInput.IsKeyDown(VK_LEFT) && m_playerManager.GetLocalShip() != nullptr)
    {
        SpawnExplosion(m_playerManager.GetLocalShip()->GetPosition());
    }

    auto it = m_explosions.begin();

    while (it != m_explosions.end())
    {
        Emitter* emitter = *it;

        emitter->lifetime += dt;

        if (emitter->lifetime > 1.0f)
        {
            emitter->emitter.pData->Destroy();
            delete emitter;
            it = m_explosions.erase(it);
        }
        else
        {
            ++it;
        }
    }

    m_networkManager.Update();

    Ship* localShip = m_playerManager.GetLocalShip();
    
    if (localShip != nullptr)
    {
        XMFLOAT2 mousePos;
        cpuEngine.GetCursor(mousePos);
        localShip->AddYPR(
            (mousePos.x - m_lastMousePos.x) * 0.01f,
            (mousePos.y - m_lastMousePos.y) * 0.01f,
            0.0f
        );

        if (cpuInput.IsKey(VK_UP)) 
            localShip->Forward(dt);
        if (cpuInput.IsKey(VK_DOWN)) 
            localShip->Backward(dt);        
        if (cpuInput.IsKeyDown(VK_LBUTTON))
            SendFireRequest();

        SendShipTransform();

        localShip->AnchorCamera();
    }
    else
    {
        if (cpuInput.IsKeyDown(VK_SPACE))
        {
            Player* localPlayer = m_playerManager.GetLocalPlayer();
            if (localPlayer != nullptr)
            {
                Ship* newShip = localPlayer->SpawnShip(m_playerManager.GetSpawnZone());
                if (newShip != nullptr)
                {
                    SpawnShipMessage spawnMsg;
                    spawnMsg.entityId = m_playerManager.GetLocalPlayerId();
                    spawnMsg.posX = newShip->GetPosition().x;
                    spawnMsg.posY = newShip->GetPosition().y;
                    spawnMsg.posZ = newShip->GetPosition().z;
                    XMFLOAT4 rot = newShip->GetRotation();
                    spawnMsg.quatX = rot.x; spawnMsg.quatY = rot.y;
                    spawnMsg.quatZ = rot.z; spawnMsg.quatW = rot.w;

                    Network::Package packet = m_dispatcher.CreatePackage(&spawnMsg);
                    m_networkManager.SendPackage(packet, m_serverAddr);
                }
            }
        }
    }

    if (cpuInput.IsKeyDown(VK_ESCAPE))
    {
		DisconnectMessage disconnectMsg;
		disconnectMsg.clientId = m_playerManager.GetLocalPlayerId();
        Network::Package disconnectPacket = m_dispatcher.CreatePackage(&disconnectMsg);
        m_networkManager.SendPackage(disconnectPacket, m_serverAddr);
    }

    SetCursorPos(cpuEngine.GetWindow()->GetWidth() / 2, cpuEngine.GetWindow()->GetHeight() / 2);
    cpuEngine.GetCursor(m_lastMousePos);

    std::pair<Network::Address, Network::Package> received;
    while (m_networkManager.Pull(received))
        m_dispatcher.Dispatch(received);
}

void App::OnExit()
{
    for (auto it = m_missiles.begin(); it != m_missiles.end(); ++it)
        cpuEngine.Release(it->second);
}

void App::OnRender(int pass)
{
    if (pass == CPU_PASS_UI_END)
    {
        Ship* localShip = m_playerManager.GetLocalShip();
        Player* localPlayer = m_playerManager.GetLocalPlayer();

        std::string info = CPU_STR(cpuTime.fps) + " fps | " + CPU_STR(m_missiles.size()) + " missiles ";
        info += m_isConnected ? "[ONLINE]" : "[OFFLINE]";

        if (localShip != nullptr)
        {
            info += "\nPosition: (" + CPU_STR(localShip->GetPosition().x) + ", " +
                CPU_STR(localShip->GetPosition().y) + ", " +
                CPU_STR(localShip->GetPosition().z) + ")";
        }
        else
        {
            info += "\n[DEAD] Press SPACE to respawn";
        }

        if (localPlayer != nullptr)
        {
            info += "\nScore: " + CPU_STR(localPlayer->GetScore()) + 
                    " | Deaths: " + CPU_STR(localPlayer->GetDeaths());
        }
        
        info = m_message + "\n\n" + info + "\n" + m_serverIp;
        cpuDevice.DrawText(&m_font, info.c_str(), cpuDevice.GetWidth() * 0.5, 10, CPU_TEXT_CENTER);

        XMFLOAT3 posCamera = cpuEngine.GetCamera()->transform.pos;
        std::unordered_map<uint32_t, Player*> map =  m_playerManager.GetAllPlayers();
        for (auto& [id, player] : map)
        {
            if (player->IsAlive() == false)
                continue;

            if (player->GetShip()->GetEntity()->visible == false)
                continue;

            std::string name = player->GetName();
            cpu_rectangle box = player->GetShip()->GetEntity()->box;
            XMFLOAT2 max = box.max;
            XMFLOAT2 min = box.min;
            XMFLOAT3 posPlayer = player->GetShip()->GetEntity()->transform.pos;
            float offset = 100.f * 1/(max.y - min.y);

            cpuDevice.DrawText(&m_font, name.c_str(), (max.x - min.x) / 2 + min.x, min.y - offset, CPU_TEXT_CENTER);
        }
    }
}

void App::SendShipTransform()
{
    if (!m_isConnected) return;

    Ship* localShip = m_playerManager.GetLocalShip();
    if (localShip == nullptr) return;

    ShipTransformMessage msg;
    msg.entityId = m_playerManager.GetLocalPlayerId();
    msg.posX = localShip->GetPosition().x;
    msg.posY = localShip->GetPosition().y;
    msg.posZ = localShip->GetPosition().z;
    XMFLOAT4 rot = localShip->GetRotation();
    msg.quatX = rot.x; msg.quatY = rot.y;
    msg.quatZ = rot.z; msg.quatW = rot.w;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);
    m_networkManager.SendPackage(packet, m_serverAddr);
}

void App::SendFireRequest()
{
    if (!m_isConnected)
    {
        m_message = "Failed to shoot : not connected";
        return;
    }

    Ship* localShip = m_playerManager.GetLocalShip();
    if (localShip == nullptr)
    {
        m_message = "Failed to shoot : you don't have a ship";
        return;
    }

    SpawnMissileMessage msg;
    msg.entityId = 0;
    msg.ownerId = m_playerManager.GetLocalPlayerId();
    msg.posX = localShip->GetPosition().x;
    msg.posY = localShip->GetPosition().y;
    msg.posZ = localShip->GetPosition().z;
    
    cpu_entity* entity = localShip->GetEntity();
    msg.dirX = entity->transform.dir.x;
    msg.dirY = entity->transform.dir.y;
    msg.dirZ = entity->transform.dir.z;
    msg.speed = 50.0f;

    Network::Package packet = m_dispatcher.CreatePackage(&msg);
    m_networkManager.SendPackage(packet, m_serverAddr);
}

void App::SendPlayerName()
{
    Player* localPlayer = m_playerManager.GetLocalPlayer();
    if (localPlayer == nullptr) return;

    NameMessage nameMsg;
    nameMsg.clientId = m_playerManager.GetLocalPlayerId();
    nameMsg.name = localPlayer->GetName();

    Network::Package packet = m_dispatcher.CreatePackage(&nameMsg);
    m_networkManager.SendPackage(packet, m_serverAddr);
}

void App::OnNameMessage(Network::Address addr, Network::Message* msg)
{
    NameMessage* nameMsg = static_cast<NameMessage*>(msg);
    uint32_t playerId = nameMsg->clientId;
    if (playerId == m_playerManager.GetLocalPlayerId())
        return;
    Player* player = m_playerManager.GetPlayer(playerId);
    if (player == nullptr)
    {
        player = m_playerManager.CreatePlayer(playerId);
    }

    if (player != nullptr)
    {
        player->SetName(nameMsg->name);
        m_message = "Joueur " + nameMsg->name + " a rejoint!";
    }
}

void App::OnStatMessage(Network::Address addr, Network::Message* msg)
{
    StatMessage* statMsg = static_cast<StatMessage*>(msg);
    uint32_t playerId = statMsg->clientId;
    Player* player = m_playerManager.GetPlayer(playerId);
    if (player == nullptr)
        return;
    player->SetDeaths(statMsg->deaths);
    player->SetScore(statMsg->score);
}

void App::OnShipTransform(Network::Address addr, Network::Message* msg)
{
    ShipTransformMessage* transformMsg = static_cast<ShipTransformMessage*>(msg);

    if (transformMsg->entityId == m_playerManager.GetLocalPlayerId())
        return;

    Player* player = m_playerManager.GetPlayer(transformMsg->entityId);
    if (player == nullptr) 
        return;

    Ship* ship = player->GetShip();
    if (ship == nullptr) 
        return;

    ship->SetPosition(transformMsg->posX, transformMsg->posY, transformMsg->posZ);
    ship->SetRotation(transformMsg->quatX, transformMsg->quatY, 
                      transformMsg->quatZ, transformMsg->quatW);
}

void App::OnMissileTransform(Network::Address addr, Network::Message* msg)
{
    MissileTransformMessage* transformMsg = static_cast<MissileTransformMessage*>(msg);

    if (m_missiles.contains(transformMsg->entityId) == false)
        return;

    m_missiles[transformMsg->entityId]->transform.pos.x = transformMsg->posX;
    m_missiles[transformMsg->entityId]->transform.pos.y = transformMsg->posY;
    m_missiles[transformMsg->entityId]->transform.pos.z = transformMsg->posZ;
    m_missiles[transformMsg->entityId]->transform.dir.x = transformMsg->dirX;
    m_missiles[transformMsg->entityId]->transform.dir.y = transformMsg->dirY;
    m_missiles[transformMsg->entityId]->transform.dir.z = transformMsg->dirZ;
    m_missiles[transformMsg->entityId]->lifetime = 0;
}

void App::OnSpawnShip(Network::Address addr, Network::Message* msg)
{
    SpawnShipMessage* spawnMsg = static_cast<SpawnShipMessage*>(msg);

    if (spawnMsg->entityId == m_playerManager.GetLocalPlayerId())
        return;

    m_playerManager.SpawnShipAt(
        spawnMsg->entityId,
        spawnMsg->posX, spawnMsg->posY, spawnMsg->posZ
    );

    m_message = "Player " + CPU_STR(spawnMsg->entityId) + " joined!";
}

void App::OnSpawnMissile(Network::Address addr, Network::Message* msg)
{
    SpawnMissileMessage* spawnMsg = static_cast<SpawnMissileMessage*>(msg);

    cpu_entity* missileEntity = cpuEngine.CreateEntity();
    missileEntity->pMesh = &m_meshMissile;
    missileEntity->pMaterial = &m_materialMissile;
    missileEntity->transform.pos.x = spawnMsg->posX;
    missileEntity->transform.pos.y = spawnMsg->posY;
    missileEntity->transform.pos.z = spawnMsg->posZ;
    missileEntity->transform.dir.x = spawnMsg->dirX;
    missileEntity->transform.dir.y = spawnMsg->dirY;
    missileEntity->transform.dir.z = spawnMsg->dirZ;

    m_missiles[spawnMsg->entityId] = missileEntity;
}

void App::OnDeleteShip(Network::Address addr, Network::Message* msg)
{
    DeleteShipMessage* deleteMsg = static_cast<DeleteShipMessage*>(msg);

    if (deleteMsg->entityId == m_playerManager.GetLocalPlayerId())
    {
        Player* localPlayer = m_playerManager.GetLocalPlayer();
        if (localPlayer != nullptr)
            localPlayer->DestroyShip();
    }
    else
        m_playerManager.DestroyShip(deleteMsg->entityId);
}

void App::OnDeleteMissile(Network::Address addr, Network::Message* msg)
{
    DeleteMissileMessage* deleteMsg = static_cast<DeleteMissileMessage*>(msg);

    if (m_missiles.contains(deleteMsg->entityId) == false)
        return;

    cpuEngine.Release(m_missiles[deleteMsg->entityId]);
    m_missiles.erase(deleteMsg->entityId);
}

void App::OnConnectRequest(Network::Address addr, Network::Message* msg)
{
	ConnectMessage* connectMsg = static_cast<ConnectMessage*>(msg);
    if (connectMsg->clientId != m_playerManager.GetLocalPlayerId())
		return;
    m_isConnected = true;
	m_message = "Connected to server.";
    SendPlayerName();
}

void App::OnDisconnectRequest(Network::Address addr, Network::Message* msg)
{
	DisconnectMessage* disconnectMsg = static_cast<DisconnectMessage*>(msg);
    if (disconnectMsg->clientId != m_playerManager.GetLocalPlayerId())
        return;
    m_isConnected = false;
	m_message = "Disconnected from server.";
	cpuEngine.Quit();
}

void App::MissileShader(cpu_ps_io& io) 
{ 
    io.color.x = io.p.color.x; 
}

void App::MyPixelShader(cpu_ps_io& io) 
{ 
    io.color = io.p.color; 
}