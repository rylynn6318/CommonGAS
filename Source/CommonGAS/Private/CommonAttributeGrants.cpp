// Copyright 2026 rylynn6318. All rights reserved.

#include "CommonAttributeGrants.h"
#include "AttributeSet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CommonAttributeGrants)

bool UCommonAttributeGrants::IsTemporary(const UAttributeSet* Set) const
{
	return Owners.Contains(FObjectKey(Set));
}

void UCommonAttributeGrants::Retain(UAttributeSet* Set, FGuid Grant)
{
	for (auto It = Owners.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Key().ResolveObjectPtr())) It.RemoveCurrent();
	}
	Owners.FindOrAdd(FObjectKey(Set)).Add(Grant);
}

void UCommonAttributeGrants::MakePermanent(UAttributeSet* Set)
{
	Owners.Remove(FObjectKey(Set));
}

bool UCommonAttributeGrants::Release(UAttributeSet* Set, FGuid Grant)
{
	const FObjectKey Key(Set);
	TSet<FGuid>* Grants = Owners.Find(Key);
	if (!Grants || Grants->Remove(Grant) == 0 || !Grants->IsEmpty())
	{
		return false;
	}
	Owners.Remove(Key);
	return true;
}
