// Copyright 2026 rylynn6318. All rights reserved.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "CommonAttributeGrants.generated.h"

class UAttributeSet;

/** Only sets created by temporary grants are tracked. Keys do not retain a destroyed actor. */
UCLASS()
class UCommonAttributeGrants final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	bool IsTemporary(const UAttributeSet* Set) const;
	void Retain(UAttributeSet* Set, FGuid Grant);
	void MakePermanent(UAttributeSet* Set);
	bool Release(UAttributeSet* Set, FGuid Grant);

private:
	TMap<FObjectKey, TSet<FGuid>> Owners;
};
