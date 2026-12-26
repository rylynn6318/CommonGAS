// Copyright 2026 rylynn6318. All rights reserved.

#include "CommonAbilitySet.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "CommonAttributeGrants.h"
#include "CommonGAS.h"
#include "Engine/World.h"
#include "GameplayEffect.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CommonAbilitySet)

void FCommonAbilitySet_GrantedHandles::AddAbilitySpecHandle(const FGameplayAbilitySpecHandle& Handle)
{
	if (Handle.IsValid())
	{
		AbilitySpecHandles.Add(Handle);
	}
}

void FCommonAbilitySet_GrantedHandles::AddGameplayEffectHandle(const FActiveGameplayEffectHandle& Handle)
{
	if (Handle.IsValid())
	{
		GameplayEffectHandles.Add(Handle);
	}
}

void FCommonAbilitySet_GrantedHandles::AddAttributeSet(UAttributeSet* AttributeSet)
{
	if (!IsValid(AttributeSet) || GrantedAttributeSets.Contains(AttributeSet))
	{
		return;
	}

	UCommonAttributeGrants* AttributeGrants = UWorld::GetSubsystem<UCommonAttributeGrants>(AttributeSet->GetWorld());
	if (IsValid(AttributeGrants))
	{
		if (!AttributeGrantId.IsValid())
		{
			AttributeGrantId = FGuid::NewGuid();
		}

		AttributeGrants->Retain(AttributeSet, AttributeGrantId);
	}

	GrantedAttributeSets.Add(AttributeSet);
}

void FCommonAbilitySet_GrantedHandles::TakeFromAbilitySystem(UAbilitySystemComponent* AbilitySystemComponent)
{
	if (!IsValid(AbilitySystemComponent) || !AbilitySystemComponent->IsOwnerActorAuthoritative())
	{
		// Must be authoritative to give or take ability sets.
		return;
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilitySpecHandles)
	{
		if (Handle.IsValid())
		{
			AbilitySystemComponent->ClearAbility(Handle);
		}
	}

	for (const FActiveGameplayEffectHandle& Handle : GameplayEffectHandles)
	{
		if (Handle.IsValid())
		{
			AbilitySystemComponent->RemoveActiveGameplayEffect(Handle);
		}
	}

	UCommonAttributeGrants* AttributeGrants = UWorld::GetSubsystem<UCommonAttributeGrants>(AbilitySystemComponent->GetWorld());

	for (UAttributeSet* AttributeSet : GrantedAttributeSets)
	{
		if (!IsValid(AttributeSet) || !AbilitySystemComponent->GetSpawnedAttributes().Contains(AttributeSet))
		{
			continue;
		}

		// A tracked set can only be removed by its last temporary grant.
		if (AttributeGrantId.IsValid() && (!IsValid(AttributeGrants) || !AttributeGrants->Release(AttributeSet, AttributeGrantId)))
		{
			continue;
		}

		AbilitySystemComponent->RemoveSpawnedAttribute(AttributeSet);
	}

	AbilitySpecHandles.Reset();
	GameplayEffectHandles.Reset();
	GrantedAttributeSets.Reset();
	AttributeGrantId.Invalidate();
}

UCommonAbilitySet::UCommonAbilitySet(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UCommonAbilitySet::GiveToAbilitySystem(UAbilitySystemComponent* AbilitySystemComponent, FCommonAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject) const
{
	if (!IsValid(AbilitySystemComponent) || !AbilitySystemComponent->IsOwnerActorAuthoritative())
	{
		// Must be authoritative to give or take ability sets.
		return;
	}

	// Grant attribute sets.
	for (int32 SetIndex = 0; SetIndex < GrantedAttributes.Num(); ++SetIndex)
	{
		const FCommonAbilitySet_AttributeSet& SetToGrant = GrantedAttributes[SetIndex];
		if (!IsValid(SetToGrant.AttributeSet))
		{
			UE_LOG(LogCommonGAS, Error, TEXT("GrantedAttributes[%d] on ability set [%s] is not valid"), SetIndex, *GetNameSafe(this));
			continue;
		}

		// Match GAS attribute lookup, including derived sets.
		UAttributeSet* ExistingSet = nullptr;

		for (UAttributeSet* AttributeSet : AbilitySystemComponent->GetSpawnedAttributes())
		{
			if (IsValid(AttributeSet) && AttributeSet->IsA(SetToGrant.AttributeSet))
			{
				ExistingSet = AttributeSet;
				break;
			}
		}

		if (IsValid(ExistingSet))
		{
			UCommonAttributeGrants* AttributeGrants = UWorld::GetSubsystem<UCommonAttributeGrants>(AbilitySystemComponent->GetWorld());
			if (!IsValid(AttributeGrants) || !AttributeGrants->IsTemporary(ExistingSet))
			{
				// Never take ownership of a pre-existing permanent set.
				continue;
			}

			if (OutGrantedHandles)
			{
				OutGrantedHandles->AddAttributeSet(ExistingSet);
			}
			else
			{
				AttributeGrants->MakePermanent(ExistingSet);
			}

			continue;
		}

		UAttributeSet* NewSet = NewObject<UAttributeSet>(AbilitySystemComponent->GetOwner(), SetToGrant.AttributeSet);
		AbilitySystemComponent->AddAttributeSetSubobject(NewSet);

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddAttributeSet(NewSet);
		}
	}

	// Grant gameplay abilities.
	for (int32 AbilityIndex = 0; AbilityIndex < GrantedGameplayAbilities.Num(); ++AbilityIndex)
	{
		const FCommonAbilitySet_GameplayAbility& AbilityToGrant = GrantedGameplayAbilities[AbilityIndex];
		if (!IsValid(AbilityToGrant.Ability))
		{
			UE_LOG(LogCommonGAS, Error, TEXT("GrantedGameplayAbilities[%d] on ability set [%s] is not valid"), AbilityIndex, *GetNameSafe(this));
			continue;
		}

		UGameplayAbility* AbilityCDO = AbilityToGrant.Ability->GetDefaultObject<UGameplayAbility>();

		FGameplayAbilitySpec AbilitySpec(AbilityCDO, AbilityToGrant.AbilityLevel);
		AbilitySpec.SourceObject = SourceObject;
		AbilitySpec.GetDynamicSpecSourceTags().AddTag(AbilityToGrant.InputTag);

		const FGameplayAbilitySpecHandle AbilitySpecHandle = AbilitySystemComponent->GiveAbility(AbilitySpec);
		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddAbilitySpecHandle(AbilitySpecHandle);
		}
	}

	// Grant gameplay effects.
	for (int32 EffectIndex = 0; EffectIndex < GrantedGameplayEffects.Num(); ++EffectIndex)
	{
		const FCommonAbilitySet_GameplayEffect& EffectToGrant = GrantedGameplayEffects[EffectIndex];
		if (!IsValid(EffectToGrant.GameplayEffect))
		{
			UE_LOG(LogCommonGAS, Error, TEXT("GrantedGameplayEffects[%d] on ability set [%s] is not valid"), EffectIndex, *GetNameSafe(this));
			continue;
		}

		const UGameplayEffect* GameplayEffect = EffectToGrant.GameplayEffect->GetDefaultObject<UGameplayEffect>();
		const FActiveGameplayEffectHandle GameplayEffectHandle = AbilitySystemComponent->ApplyGameplayEffectToSelf(
			GameplayEffect,
			EffectToGrant.EffectLevel,
			AbilitySystemComponent->MakeEffectContext());

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddGameplayEffectHandle(GameplayEffectHandle);
		}
	}
}
