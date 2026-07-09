#include "Utility/MA_DamageTargetPolicy.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "Interface/MA_DamagableInterface.h"
#include "Utility/MA_CollisionChannels.h"

namespace
{
	UPrimitiveComponent* GetRootPrimitive(AActor* Actor)
	{
		return Actor ? Cast<UPrimitiveComponent>(Actor->GetRootComponent()) : nullptr;
	}

	bool HasObjectType(AActor* Actor, ECollisionChannel ObjectType)
	{
		const UPrimitiveComponent* RootPrimitive = GetRootPrimitive(Actor);
		return RootPrimitive && RootPrimitive->GetCollisionObjectType() == ObjectType;
	}

	bool IsDamageableObject(AActor* Actor)
	{
		return HasObjectType(Actor, MACollisionChannels::DamageableObject)
			&& Actor
			&& Actor->Implements<UMA_DamagableInterface>();
	}

	bool IsPlayerCharacter(AActor* Actor)
	{
		return HasObjectType(Actor, MACollisionChannels::PlayerCharacter);
	}

	bool IsEnemyCharacter(AActor* Actor)
	{
		return HasObjectType(Actor, MACollisionChannels::EnemyCharacter)
			&& Actor
			&& Actor->Implements<UMA_DamagableInterface>();
	}

}

EMADamageTargetPolicy MADamageTargetPolicy::FromProjectileCollisionProfile(FName CollisionProfileName)
{
	return CollisionProfileName == FName(TEXT("EnemyProjectile"))
		? EMADamageTargetPolicy::EnemyProjectileTargets
		: EMADamageTargetPolicy::PlayerProjectileTargets;
}

bool MADamageTargetPolicy::CanDamageTarget(AActor* Actor, EMADamageTargetPolicy TargetPolicy)
{
	if (!Actor)
	{
		return false;
	}

	if (IsDamageableObject(Actor))
	{
		return true;
	}

	switch (TargetPolicy)
	{
	case EMADamageTargetPolicy::EnemyProjectileTargets:
		return IsPlayerCharacter(Actor);
	case EMADamageTargetPolicy::PlayerProjectileTargets:
		return IsEnemyCharacter(Actor);
	case EMADamageTargetPolicy::AllCharactersAndDamageable:
	default:
		return Actor->IsA<ACharacter>();
	}
}

void MADamageTargetPolicy::ApplyCollisionResponses(UPrimitiveComponent* Component, EMADamageTargetPolicy TargetPolicy)
{
	if (!Component)
	{
		return;
	}

	Component->SetCollisionResponseToChannel(MACollisionChannels::DamageableObject, ECR_Overlap);

	switch (TargetPolicy)
	{
	case EMADamageTargetPolicy::EnemyProjectileTargets:
		Component->SetCollisionResponseToChannel(MACollisionChannels::PlayerCharacter, ECR_Overlap);
		Component->SetCollisionResponseToChannel(MACollisionChannels::EnemyCharacter, ECR_Ignore);
		break;
	case EMADamageTargetPolicy::PlayerProjectileTargets:
		Component->SetCollisionResponseToChannel(MACollisionChannels::PlayerCharacter, ECR_Ignore);
		Component->SetCollisionResponseToChannel(MACollisionChannels::EnemyCharacter, ECR_Overlap);
		break;
	case EMADamageTargetPolicy::AllCharactersAndDamageable:
	default:
		Component->SetCollisionResponseToChannel(MACollisionChannels::PlayerCharacter, ECR_Overlap);
		Component->SetCollisionResponseToChannel(MACollisionChannels::EnemyCharacter, ECR_Overlap);
		break;
	}
}
