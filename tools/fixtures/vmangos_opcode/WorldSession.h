#pragma once

struct WorldPacket
{
    unsigned int value = 0;
    unsigned int reads = 0;
};

struct ClientPacket
{
    unsigned int value = 0;

    void ReadFromWorldPacket(WorldPacket& input)
    {
        ++input.reads;
        value = input.value;
    }
};

struct WorldSession
{
    unsigned int seen = 0;

    void Accept(WorldPacket& packet) { seen = packet.value; }
    bool AcceptTyped(ClientPacket const& packet) { seen = packet.value; return true; }
    void HandleMoveWorldportAck() { seen = 1; }
    void HandleMoveWorldportAckOpcode() { seen = 2; }
};
