// ClickReactionBehaviorInterface.h: what a behavior answers in BehaviorModuleInterface slot 33.
// Target facts: ClickReactionBehavior's constructor stores this interface's pure table 0x007E2B78 and then its own
// 3-slot table 0x00841188 at +0x20. Its BehaviorModuleInterface table 0x008411A0 overrides slot 33 and returns
// that base. The class name is provisional; the methods carry the ledger's placeholder names.
#pragma once
#ifndef BFME2_CLICKREACTIONBEHAVIORINTERFACE_H
#define BFME2_CLICKREACTIONBEHAVIORINTERFACE_H

#include "Common/GameType.h"

class ClickReactionBehaviorInterface
{
public:
	virtual ClickReactionBehaviorInterface *getClickReactionBehaviorInterface() = 0;
	virtual void rva004596F9() = 0;				// GameLogic::selectObject calls it for the player's own object
	virtual void rva00459864(Bool) = 0;			// RampageBehavior and HitReactionBehavior pass false
};

#endif
