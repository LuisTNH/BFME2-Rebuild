// NetPacketAddress.h: an IP address and port (Zero Hour's NetPacketAddress by role).
// Target facts: 8 bytes with padding; Transport's per-slot entries copy it as two dwords (setSlotSocket 0x004D51A7,
// setDestAddrToSocket 0x004D51ED), and RemoveSocketForSlot 0x004D5133 resets one through a value-initialised copy.
// ConnectionManager::parseUserList 0x004D1616 hands Connection 0x0058BAA7 a slot's BfmeNetAddress and an address resolved
// from two strings through the same parameter, so both are the same record.
#pragma once
#ifndef BFME2_NETPACKETADDRESS_H
#define BFME2_NETPACKETADDRESS_H

#include "Common/GameType.h"
#include "GameNetwork/BfmeNetAddress.h"

struct NetPacketAddress : public BfmeNetAddress
{
	NetPacketAddress() {}
	NetPacketAddress(UnsignedInt ip, UnsignedShort port) { m_ip = ip; m_port = port; }
	NetPacketAddress &operator=(const BfmeNetAddress &that) { BfmeNetAddress::operator=(that); return *this; }
	Bool isEmpty() const { return m_ip == 0 && m_port == 0; }
};
// SIZE 8

#endif
