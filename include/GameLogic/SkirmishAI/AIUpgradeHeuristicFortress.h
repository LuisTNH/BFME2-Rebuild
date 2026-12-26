// AIUpgradeHeuristicFortress.h: rates an upgrade by whether enemy attackers or heroes stand near one of the
// player's fortresses.
// It is the heuristic for type three, which AIUpgradeHeuristic.h declares as Rva005DA831; that constructor sets both
// members. The recorded name of the rating function is not virtual, although it fills the first slot of that class's
// table, so it cannot be declared as the override there. The virtual destructor below only reserves the table pointer.
#pragma once
#ifndef BFME2_AIUPGRADEHEURISTICFORTRESS_H
#define BFME2_AIUPGRADEHEURISTICFORTRESS_H

#include "Common/BitFlags.h"
#include "Common/GameType.h"

class Player;
class Rva005970ED;

extern KindOfMaskType KINDOFMASK_NONE;

class AIUpgradeHeuristicFortress
{
public:
	virtual ~AIUpgradeHeuristicFortress();
	Int getUpgradeHeuristicResult(Player *player);

protected:
	Rva005970ED *m_owner;		// +0x04
	UnsignedInt m_nextCheckFrame;	// +0x08 all ones until the first check
	Int m_result;			// +0x0C
};
typedef char AIUpgradeHeuristicFortressSize[(sizeof(AIUpgradeHeuristicFortress) == 0x10) ? 1 : -1];

#endif
