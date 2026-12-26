// Copyright 2026 rylynn6318. All rights reserved.

#include "CommonAttributeGrants.h"

#include "AttributeSet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CommonAttributeGrants)

bool UCommonAttributeGrants::IsTemporary(const UAttributeSet* AttributeSet) const
{
	return GrantIdsByAttributeSet.Contains(FObjectKey(AttributeSet));
}

void UCommonAttributeGrants::Retain(const UAttributeSet* AttributeSet, const FGuid& GrantId)
{
	for (FGrantMap::TIterator It = GrantIdsByAttributeSet.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Key().ResolveObjectPtr()))
		{
			It.RemoveCurrent();
		}
	}

	GrantIdsByAttributeSet.FindOrAdd(FObjectKey(AttributeSet)).Add(GrantId);
}

void UCommonAttributeGrants::MakePermanent(const UAttributeSet* AttributeSet)
{
	GrantIdsByAttributeSet.Remove(FObjectKey(AttributeSet));
}

bool UCommonAttributeGrants::Release(const UAttributeSet* AttributeSet, const FGuid& GrantId)
{
	const FObjectKey AttributeSetKey(AttributeSet);
	TSet<FGuid>* GrantIds = GrantIdsByAttributeSet.Find(AttributeSetKey);
	if (!GrantIds || GrantIds->Remove(GrantId) == 0)
	{
		return false;
	}

	if (!GrantIds->IsEmpty())
	{
		return false;
	}

	GrantIdsByAttributeSet.Remove(AttributeSetKey);
	return true;
}
