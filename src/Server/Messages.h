#pragma once
#include "Network.h"

constexpr u_int BODY_OFFSET = 8;

// ============================================================================ TRANSFORM SHIP

struct ShipTransformMessage : Network::MessageBase<ShipTransformMessage>
{
    uint32_t entityId = 0;
    float posX = 0, posY = 0, posZ = 0;
    float quatX = 0, quatY = 0, quatZ = 0, quatW = 1;

    Network::Package Serialize(Network::Message* msg) override
    {
        ShipTransformMessage* self = static_cast<ShipTransformMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->entityId);
        package.WriteBody(self->posX); package.WriteBody(self->posY); package.WriteBody(self->posZ);
        package.WriteBody(self->quatX); package.WriteBody(self->quatY);
        package.WriteBody(self->quatZ); package.WriteBody(self->quatW);
        package.WriteHeader(Network::Package::FLAGS::UNSAFE);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        ShipTransformMessage* msg = new ShipTransformMessage();
        u_int offset = BODY_OFFSET;

        msg->entityId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        msg->posX = package.Read<float>(offset); offset += sizeof(float);
        msg->posY = package.Read<float>(offset); offset += sizeof(float);
        msg->posZ = package.Read<float>(offset); offset += sizeof(float);
        msg->quatX = package.Read<float>(offset); offset += sizeof(float);
        msg->quatY = package.Read<float>(offset); offset += sizeof(float);
        msg->quatZ = package.Read<float>(offset); offset += sizeof(float);
        msg->quatW = package.Read<float>(offset);

        return msg;
    }
};

// ============================================================================ TRANSFORM MISSILE

struct MissileTransformMessage : Network::MessageBase<MissileTransformMessage>
{
    uint32_t entityId = 0;
    float posX = 0, posY = 0, posZ = 0;
    float dirX = 0, dirY = 0, dirZ = 1;

    Network::Package Serialize(Network::Message* msg) override
    {
        MissileTransformMessage* self = static_cast<MissileTransformMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->entityId);
        package.WriteBody(self->posX); package.WriteBody(self->posY); package.WriteBody(self->posZ);
        package.WriteBody(self->dirX); package.WriteBody(self->dirY); package.WriteBody(self->dirZ);
        package.WriteHeader(Network::Package::FLAGS::UNSAFE);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        MissileTransformMessage* msg = new MissileTransformMessage();
        u_int offset = BODY_OFFSET;

        msg->entityId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        msg->posX = package.Read<float>(offset); offset += sizeof(float);
        msg->posY = package.Read<float>(offset); offset += sizeof(float);
        msg->posZ = package.Read<float>(offset); offset += sizeof(float);
        msg->dirX = package.Read<float>(offset); offset += sizeof(float);
        msg->dirY = package.Read<float>(offset); offset += sizeof(float);
        msg->dirZ = package.Read<float>(offset);

        return msg;
    }
};

// ============================================================================ SPAWN SHIP

struct SpawnShipMessage : Network::MessageBase<SpawnShipMessage>
{
    uint32_t entityId = 0;
    float posX = 0, posY = 0, posZ = 0;
    float quatX = 0, quatY = 0, quatZ = 0, quatW = 1;

    Network::Package Serialize(Network::Message* msg) override
    {
        SpawnShipMessage* self = static_cast<SpawnShipMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->entityId);
        package.WriteBody(self->posX); package.WriteBody(self->posY); package.WriteBody(self->posZ);
        package.WriteBody(self->quatX); package.WriteBody(self->quatY);
        package.WriteBody(self->quatZ); package.WriteBody(self->quatW);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        SpawnShipMessage* msg = new SpawnShipMessage();
        u_int offset = BODY_OFFSET;

        msg->entityId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        msg->posX = package.Read<float>(offset); offset += sizeof(float);
        msg->posY = package.Read<float>(offset); offset += sizeof(float);
        msg->posZ = package.Read<float>(offset); offset += sizeof(float);
        msg->quatX = package.Read<float>(offset); offset += sizeof(float);
        msg->quatY = package.Read<float>(offset); offset += sizeof(float);
        msg->quatZ = package.Read<float>(offset); offset += sizeof(float);
        msg->quatW = package.Read<float>(offset);

        return msg;
    }
};

// ============================================================================ SPAWN MISSILE

struct SpawnMissileMessage : Network::MessageBase<SpawnMissileMessage>
{
    uint32_t entityId = 0;
    uint32_t ownerId = 0;
    float posX = 0, posY = 0, posZ = 0;
    float dirX = 0, dirY = 0, dirZ = 1;
    float speed = 50.0f;

    Network::Package Serialize(Network::Message* msg) override
    {
        SpawnMissileMessage* self = static_cast<SpawnMissileMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->entityId);
        package.WriteBody(self->ownerId);
        package.WriteBody(self->posX); package.WriteBody(self->posY); package.WriteBody(self->posZ);
        package.WriteBody(self->dirX); package.WriteBody(self->dirY); package.WriteBody(self->dirZ);
        package.WriteBody(self->speed);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        SpawnMissileMessage* msg = new SpawnMissileMessage();
        u_int offset = BODY_OFFSET;

        msg->entityId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        msg->ownerId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        msg->posX = package.Read<float>(offset); offset += sizeof(float);
        msg->posY = package.Read<float>(offset); offset += sizeof(float);
        msg->posZ = package.Read<float>(offset); offset += sizeof(float);
        msg->dirX = package.Read<float>(offset); offset += sizeof(float);
        msg->dirY = package.Read<float>(offset); offset += sizeof(float);
        msg->dirZ = package.Read<float>(offset); offset += sizeof(float);
        msg->speed = package.Read<float>(offset);

        return msg;
    }
};

// ============================================================================ DELETE SHIP

struct DeleteShipMessage : Network::MessageBase<DeleteShipMessage>
{
    uint32_t entityId = 0;

    Network::Package Serialize(Network::Message* msg) override
    {
        DeleteShipMessage* self = static_cast<DeleteShipMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->entityId);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        DeleteShipMessage* msg = new DeleteShipMessage();
        msg->entityId = package.Read<uint32_t>(BODY_OFFSET);
        return msg;
    }
};

// ============================================================================Delete MISSILE

struct DeleteMissileMessage : Network::MessageBase<DeleteMissileMessage>
{
    uint32_t entityId = 0;

    Network::Package Serialize(Network::Message* msg) override
    {
        DeleteMissileMessage* self = static_cast<DeleteMissileMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->entityId);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        DeleteMissileMessage* msg = new DeleteMissileMessage();
        msg->entityId = package.Read<uint32_t>(BODY_OFFSET);
        return msg;
    }
};

// ============================================================================ CONNECT MESSAGE

struct ConnectMessage : Network::MessageBase<ConnectMessage>
{
    uint32_t clientId = 0;
    Network::Package Serialize(Network::Message* msg) override
    {
        ConnectMessage* self = static_cast<ConnectMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->clientId);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }
    Network::Message* Deserialize(Network::Package& package) override
    {
        ConnectMessage* msg = new ConnectMessage();
        msg->clientId = package.Read<uint32_t>(BODY_OFFSET);
        return msg;
    }
};

// ============================================================================ DISCONNECT MESSAGE

struct DisconnectMessage : Network::MessageBase<DisconnectMessage>
{
    uint32_t clientId = 0;
    Network::Package Serialize(Network::Message* msg) override
    {
        DisconnectMessage* self = static_cast<DisconnectMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->clientId);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }
    Network::Message* Deserialize(Network::Package& package) override
    {
        DisconnectMessage* msg = new DisconnectMessage();
        msg->clientId = package.Read<uint32_t>(BODY_OFFSET);
        return msg;
    }
};

// ============================================================================ NAME MESSAGE

struct NameMessage : Network::MessageBase<NameMessage>
{
    uint32_t clientId = 0;
    std::string name;

    Network::Package Serialize(Network::Message* msg) override
    {
        NameMessage* self = static_cast<NameMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->clientId);
        
        uint32_t nameLength = static_cast<uint32_t>(self->name.size());
        package.WriteBody(nameLength);
        for (uint32_t i = 0; i < nameLength; i++)
        {
            package.WriteBody(self->name[i]);
        }
        
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }

    Network::Message* Deserialize(Network::Package& package) override
    {
        NameMessage* msg = new NameMessage();
        u_int offset = BODY_OFFSET;
        
        msg->clientId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        uint32_t nameLength = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
             
        msg->name.resize(nameLength);
        for (uint32_t i = 0; i < nameLength; i++)
        {
            msg->name[i] = package.Read<char>(offset); 
            offset += sizeof(char);
        }
        
        return msg;
    }
};

// ============================================================================ SCORE/DEATH MESSAGE

struct StatMessage : Network::MessageBase<StatMessage>
{
    uint32_t clientId = 0;
    int score = 0;
    int deaths = 0;
    Network::Package Serialize(Network::Message* msg) override
    {
        StatMessage* self = static_cast<StatMessage*>(msg);
        Network::Package package;
        package.WriteBody(self->clientId);
        package.WriteBody(self->score);
        package.WriteBody(self->deaths);
        package.WriteHeader(Network::Package::FLAGS::QUESTION);
        return package;
    }
    Network::Message* Deserialize(Network::Package& package) override
    {
        StatMessage* msg = new StatMessage();
        u_int offset = BODY_OFFSET;
        msg->clientId = package.Read<uint32_t>(offset); offset += sizeof(uint32_t);
        msg->score = package.Read<int>(offset); offset += sizeof(int);
        msg->deaths = package.Read<int>(offset);
        return msg;
    }
};