#include "pch.h"
#include "ClientApp.h"
#include <iostream>
#include <Windows.h>

void App::ShowConnectionConsole()
{
    AllocConsole();
    FILE* pFile = nullptr;
    freopen_s(&pFile, "CONIN$", "r", stdin);
    freopen_s(&pFile, "CONOUT$", "w", stdout);

    std::cout << "========================================" << std::endl;
    std::cout << "        Connection configuration        " << std::endl;
    std::cout << "           '-' For default              " << std::endl;
    std::cout << "========================================" << std::endl;

    std::cout << "Server IP address (default: 127.0.0.1): ";
    std::cin >> m_serverIp;
    if (m_serverIp.empty() || m_serverIp == "-")
    {
        m_serverIp = "127.0.0.1";
    }
    std::cout << "Server port (default: 1888): ";
    std::cin >> m_serverPort;
    if (m_serverPort.empty() || m_serverPort == "-")
    {
        m_serverPort = "1888";
    }
    std::string playerName;
    std::cout << "Your pseudo: ";
    std::cin >> playerName;
    if (playerName.empty() || playerName == "-")
    {
        playerName = "Player";
    }

    std::cout << std::endl;
    std::cout << "Connexion at " << m_serverIp << ":" << m_serverPort << std::endl;
    std::cout << "Pseudo: " << playerName << std::endl;
    std::cout << "========================================" << std::endl;
	fclose(stdin);
	fclose(stdout);
    FreeConsole();
    m_message = playerName;
}

void App::Connection()
{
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
    localPlayer->SetName(playerName);
}

void App::SpawnExplosion(XMFLOAT3 position)
{
    cpu_particle_emitter* pExplosion = cpuEngine.CreateParticleEmitter();
    pExplosion->pos = position;

    pExplosion->density = 500.0f;

    pExplosion->colorMin = cpu::ToColor(255, 200, 0);
    pExplosion->colorMax = cpu::ToColor(255, 50, 0);

    pExplosion->spread = CPU_PI;
    pExplosion->speedMin = 5.0f;
    pExplosion->speedMax = 15.0f;

    pExplosion->durationMin = 1.f;
    pExplosion->durationMax = 1.5f;

    Emitter emitter;
	emitter.emitter = pExplosion;
	emitter.lifetime = 0.0f;	
	m_explosions.push_back(emitter);
}

void App::SpawnEarth(SpawnZone zone)
{
    Planet earth;
    earth.name = "Earth";
    m_planets.push_back(earth);

	Planet& planet = m_planets.back();

    cpu_entity* earthEntity = cpuEngine.CreateEntity();
	
    planet.mesh.CreateSphere(25.0f, 20, 20);
	
    planet.texture.Load("../../res/earth.png");
    planet.material.pTexture = &planet.texture;
	earthEntity->pMesh = &planet.mesh;
	earthEntity->pMaterial = &planet.material;

    planet.entity = earthEntity;
    planet.entity->transform.pos.x = zone.maxX + 25;
    
}

void App::SpawnMars(SpawnZone zone)
{
    Planet mars;
    mars.name = "Mars";
    m_planets.push_back(mars);

    Planet& planet = m_planets.back();

    cpu_entity* marsEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(15, 20, 20);
    
    planet.texture.Load("../../res/mars.png");
    planet.material.pTexture = &planet.texture;
    marsEntity->pMesh = &planet.mesh;
    marsEntity->pMaterial = &planet.material;

    planet.entity = marsEntity;
    planet.entity->transform.pos.x = zone.minX - 15;
    
}

void App::SpawnVenus(SpawnZone zone)
{
    Planet venus;
    venus.name = "Venus";
    m_planets.push_back(venus);
    Planet& planet = m_planets.back();
    cpu_entity* venusEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(20, 20, 20);
    
    planet.texture.Load("../../res/venus.png");
    planet.material.pTexture = &planet.texture;
    venusEntity->pMesh = &planet.mesh;
    venusEntity->pMaterial = &planet.material;
    planet.entity = venusEntity;
    planet.entity->transform.pos.z = zone.maxZ + 20;
	planet.entity->transform.pos.y = zone.maxX + 20;
}

void App::SpawnMercury(SpawnZone zone)
{
    Planet mercury;
    mercury.name = "Mercury";
    m_planets.push_back(mercury);
    Planet& planet = m_planets.back();
    cpu_entity* mercuryEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(10, 20, 20);
    
    planet.texture.Load("../../res/mercury.png");
    planet.material.pTexture = &planet.texture;
    mercuryEntity->pMesh = &planet.mesh;
    mercuryEntity->pMaterial = &planet.material;
    planet.entity = mercuryEntity;
    planet.entity->transform.pos.z = zone.minZ - 10;
	planet.entity->transform.pos.y = zone.minY - 10;
}

void App::SpawnJupiter(SpawnZone zone)
{
    Planet jupiter;
    jupiter.name = "Jupiter";
    m_planets.push_back(jupiter);
    Planet& planet = m_planets.back();
    cpu_entity* jupiterEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(45, 20, 20);
    
    planet.texture.Load("../../res/jupiter.png");
    planet.material.pTexture = &planet.texture;
    jupiterEntity->pMesh = &planet.mesh;
    jupiterEntity->pMaterial = &planet.material;
    planet.entity = jupiterEntity;
    planet.entity->transform.pos.y = zone.maxY + 45;
}

void App::SpawnSaturn(SpawnZone zone)
{
    Planet saturn;
    saturn.name = "Saturn";
    m_planets.push_back(saturn);
    Planet& planet = m_planets.back();
    cpu_entity* saturnEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(40, 20, 20);
    
    planet.texture.Load("../../res/saturn.png");
    planet.material.pTexture = &planet.texture;
    saturnEntity->pMesh = &planet.mesh;
    saturnEntity->pMaterial = &planet.material;
    planet.entity = saturnEntity;
    planet.entity->transform.pos.y = zone.minY - 40;
}

void App::SpawnUranus(SpawnZone zone)
{
    Planet uranus;
    uranus.name = "Uranus";
    m_planets.push_back(uranus);
    Planet& planet = m_planets.back();
    cpu_entity* uranusEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(35, 20, 20);
    
    planet.texture.Load("../../res/uranus.png");
    planet.material.pTexture = &planet.texture;
    uranusEntity->pMesh = &planet.mesh;
    uranusEntity->pMaterial = &planet.material;
    planet.entity = uranusEntity;
    planet.entity->transform.pos.z = zone.maxZ + 35;
}

void App::SpawnNeptune(SpawnZone zone)
{
    Planet neptune;
    neptune.name = "Neptune";
    m_planets.push_back(neptune);
    Planet& planet = m_planets.back();
    cpu_entity* neptuneEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(30, 20, 20);
    
    planet.texture.Load("../../res/neptune.png");
    planet.material.pTexture = &planet.texture;
    neptuneEntity->pMesh = &planet.mesh;
    neptuneEntity->pMaterial = &planet.material;
    planet.entity = neptuneEntity;
    planet.entity->transform.pos.z = zone.minZ - 30;
}

void App::SpawnSun(SpawnZone zone)
{
    Planet sun;
    sun.name = "Sun";
    m_planets.push_back(sun);
    Planet& planet = m_planets.back();
    cpu_entity* sunEntity = cpuEngine.CreateEntity();
    
    planet.mesh.CreateSphere(60, 20, 20);
    
    planet.texture.Load("../../res/sun.png");
    planet.material.pTexture = &planet.texture;
    sunEntity->pMesh = &planet.mesh;
    sunEntity->pMaterial = &planet.material;
    planet.entity = sunEntity;
	planet.entity->transform.pos.x = zone.minX - 60;
	planet.entity->transform.pos.y = zone.maxY + 60;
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
    cpuEngine.GetParticleData()->Create(100000);

    m_dispatcher.RegisterMessageType<ShipTransformMessage>(OnShipTransform);
    m_dispatcher.RegisterMessageType<MissileTransformMessage>(OnMissileTransform);
    m_dispatcher.RegisterMessageType<SpawnShipMessage>(OnSpawnShip);
    m_dispatcher.RegisterMessageType<SpawnMissileMessage>(OnSpawnMissile);
    m_dispatcher.RegisterMessageType<DeleteShipMessage>(OnDeleteShip);
    m_dispatcher.RegisterMessageType<DeleteMissileMessage>(OnDeleteMissile);
    m_dispatcher.RegisterMessageType<ConnectMessage>(OnConnectRequest);
    m_dispatcher.RegisterMessageType<DisconnectMessage>(OnDisconnectRequest);
    m_dispatcher.RegisterMessageType<NameMessage>(OnNameMessage);
	m_dispatcher.RegisterMessageType<StatMessage>(OnStatMessage);
    
    m_font.Create(12);
    m_redfont.Create(12, CPU_RED);

    m_meshMissile.CreateSphere(0.2f, 10, 10);
    m_materialMissile.ps = MissileShader;
    m_materialMissile.lighting = CPU_LIGHTING_UNLIT;

    m_meshShip.CreateSpaceship();
    m_materialShip.ps = ShipShader;
    m_materialShip.color = cpu::ToColor(175, 175, 175);
    m_materialShip.lighting = CPU_LIGHTING_UNLIT;    

    cpuEngine.GetCamera()->transform.pos.z = -5.0f;

    SpawnZone zone = { BORDER_MINUS, BORDER_PLUS, BORDER_MINUS, BORDER_PLUS, BORDER_MINUS, BORDER_PLUS };
    m_playerManager.SetSpawnZone(zone);
    m_playerManager.SetLocalPlayerId(m_networkManager.GetId());

    m_planets.reserve(10);
    cpuApp.SpawnEarth(zone);
    cpuApp.SpawnMars(zone);
    cpuApp.SpawnVenus(zone);
    cpuApp.SpawnMercury(zone);
    cpuApp.SpawnJupiter(zone);
    cpuApp.SpawnSaturn(zone);
    cpuApp.SpawnUranus(zone);
    cpuApp.SpawnNeptune(zone);
    cpuApp.SpawnSun(zone);

    Connection();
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

	for (auto& ship : m_playerManager.GetAllPlayers())
    {
        if (ship.second->IsAlive())
			ship.second->GetShip()->AnchorEmitter();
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

    auto it = m_explosions.begin();

    while (it != m_explosions.end())
    {
		Emitter& emitter = *it;

        emitter.lifetime += dt;

        if (emitter.lifetime > 1.0f)
        {
			cpuEngine.Release(emitter.emitter);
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

    if (cpuApp.m_playerManager.GetLocalPlayer()->IsAlive()==true)
    {
        SetCursorPos(cpuEngine.GetWindow()->GetWidth() / 2, cpuEngine.GetWindow()->GetHeight() / 2);
        cpuEngine.GetCursor(m_lastMousePos);
    }

    std::pair<Network::Address, Network::Package> received;
    while (m_networkManager.Pull(received))
        m_dispatcher.Dispatch(received);
}

void App::OnExit()
{
    for (auto it = m_missiles.begin(); it != m_missiles.end(); ++it)
        cpuEngine.Release(it->second);
	for (auto& planet : m_planets)
        cpuEngine.Release(planet.entity);
	m_explosions.clear();
    m_missiles.clear();
}

void App::OnRender(int pass)
{
    switch(pass)
    {
    case CPU_PASS_CLEAR_END:
        {
            XMFLOAT3 skyColor= cpu::ToColor(25, 28, 87);
            XMFLOAT3 groundColor= cpu::ToColor(34, 39, 119);
            cpuDevice.ClearSky(groundColor,skyColor);
            break;
        }
    case CPU_PASS_UI_END :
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
                float offset = 1000.f * 1/(max.y - min.y);

                cpuDevice.DrawText(id == m_playerManager.GetLocalPlayerId() ? &m_font : &m_redfont, name.c_str(), (max.x - min.x) / 2 + min.x, min.y - offset, CPU_TEXT_CENTER);
            }
        break;
        }
    default:
        break;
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
    if (playerId == cpuApp.m_playerManager.GetLocalPlayerId())
        return;
    Player* player = cpuApp.m_playerManager.GetPlayer(playerId);
    if (player == nullptr)
    {
        player = cpuApp.m_playerManager.CreatePlayer(playerId);
    }

    if (player != nullptr)
    {
        player->SetName(nameMsg->name);
        cpuApp.m_message = "Player " + nameMsg->name + " joined the game!";
    }
}

void App::OnStatMessage(Network::Address addr, Network::Message* msg)
{
    StatMessage* statMsg = static_cast<StatMessage*>(msg);
    uint32_t playerId = statMsg->clientId;
    Player* player = cpuApp.m_playerManager.GetPlayer(playerId);
    if (player == nullptr)
        return;
    player->SetDeaths(statMsg->deaths);
    player->SetScore(statMsg->score);
}

void App::OnShipTransform(Network::Address addr, Network::Message* msg)
{
    ShipTransformMessage* transformMsg = static_cast<ShipTransformMessage*>(msg);

    if (transformMsg->entityId == cpuApp.m_playerManager.GetLocalPlayerId())
        return;

    Player* player = cpuApp.m_playerManager.GetPlayer(transformMsg->entityId);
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

    if (cpuApp.m_missiles.contains(transformMsg->entityId) == false)
        return;

    cpu_entity* missile = cpuApp.m_missiles[transformMsg->entityId];
    
    missile->transform.pos.x = transformMsg->posX;
    missile->transform.pos.y = transformMsg->posY;
    missile->transform.pos.z = transformMsg->posZ;
    missile->transform.dir.x = transformMsg->dirX;
    missile->transform.dir.y = transformMsg->dirY;
    missile->transform.dir.z = transformMsg->dirZ;
    missile->lifetime = 0;
}

void App::OnSpawnShip(Network::Address addr, Network::Message* msg)
{
    SpawnShipMessage* spawnMsg = static_cast<SpawnShipMessage*>(msg);

    if (spawnMsg->entityId == cpuApp.m_playerManager.GetLocalPlayerId())
        return;

    cpuApp.m_playerManager.SpawnShipAt(
        spawnMsg->entityId,
        spawnMsg->posX, spawnMsg->posY, spawnMsg->posZ
    );
}

void App::OnSpawnMissile(Network::Address addr, Network::Message* msg)
{
    SpawnMissileMessage* spawnMsg = static_cast<SpawnMissileMessage*>(msg);

    cpu_entity* missileEntity = cpuEngine.CreateEntity();
    missileEntity->pMesh = &cpuApp.m_meshMissile;
    missileEntity->pMaterial = &cpuApp.m_materialMissile;
    missileEntity->transform.pos.x = spawnMsg->posX;
    missileEntity->transform.pos.y = spawnMsg->posY;
    missileEntity->transform.pos.z = spawnMsg->posZ;
    missileEntity->transform.dir.x = spawnMsg->dirX;
    missileEntity->transform.dir.y = spawnMsg->dirY;
    missileEntity->transform.dir.z = spawnMsg->dirZ;

    cpuApp.m_missiles[spawnMsg->entityId] = missileEntity;
}

void App::OnDeleteShip(Network::Address addr, Network::Message* msg)
{
    DeleteShipMessage* deleteMsg = static_cast<DeleteShipMessage*>(msg);

    if (!(cpuApp.m_playerManager.GetPlayer(deleteMsg->entityId) == nullptr))
        cpuApp.SpawnExplosion(cpuApp.m_playerManager.GetPlayer(deleteMsg->entityId)->GetShip()->GetPosition());

    if (deleteMsg->entityId == cpuApp.m_playerManager.GetLocalPlayerId())
    {
        Player* localPlayer = cpuApp.m_playerManager.GetLocalPlayer();
        if (localPlayer != nullptr)
            localPlayer->DestroyShip();
    }
    else
        cpuApp.m_playerManager.DestroyShip(deleteMsg->entityId);
}

void App::OnDeleteMissile(Network::Address addr, Network::Message* msg)
{
    DeleteMissileMessage* deleteMsg = static_cast<DeleteMissileMessage*>(msg);

    if (cpuApp.m_missiles.contains(deleteMsg->entityId) == false)
        return;

    cpuEngine.Release(cpuApp.m_missiles[deleteMsg->entityId]);
    cpuApp.m_missiles.erase(deleteMsg->entityId);
}

void App::OnConnectRequest(Network::Address addr, Network::Message* msg)
{
	ConnectMessage* connectMsg = static_cast<ConnectMessage*>(msg);
    if (connectMsg->clientId != cpuApp.m_playerManager.GetLocalPlayerId())
		return;
    cpuApp.m_isConnected = true;
	cpuApp.m_message = "Connected to server.";
    cpuApp.SendPlayerName();
}

void App::OnDisconnectRequest(Network::Address addr, Network::Message* msg)
{
	DisconnectMessage* disconnectMsg = static_cast<DisconnectMessage*>(msg);
    if (disconnectMsg->clientId != cpuApp.m_playerManager.GetLocalPlayerId())
        return;
    cpuApp.m_isConnected = false;
	cpuApp.m_message = "Disconnected from server.";
	cpuEngine.Quit();
}

void App::MissileShader(cpu_ps_io& io) 
{ 
    io.color.x = io.p.color.x;
}

void App::ShipShader(cpu_ps_io& io) 
{ 
    io.color = io.p.color;
}