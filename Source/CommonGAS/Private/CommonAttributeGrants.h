// Copyright 2026 rylynn6318. All rights reserved.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"

#include "CommonAttributeGrants.generated.h"

class UAttributeSet;

/** Tracks temporary attribute sets without keeping them or their owners alive. */
UCLASS()
class UCommonAttributeGrants final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	bool IsTemporary(const UAttributeSet* AttributeSet) const;
	void Retain(const UAttributeSet* AttributeSet, const FGuid& GrantId);
	void MakePermanent(const UAttributeSet* AttributeSet);

	/** Returns true only when this grant was the last temporary owner. */
	bool Release(const UAttributeSet* AttributeSet, const FGuid& GrantId);

private:
	using FGrantMap = TMap<FObjectKey, TSet<FGuid>>;
	FGrantMap GrantIdsByAttributeSet;
};
