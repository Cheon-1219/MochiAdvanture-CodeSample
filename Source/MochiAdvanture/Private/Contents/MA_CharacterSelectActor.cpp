#include "Contents/MA_CharacterSelectActor.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Player/Data/MA_CharacterSelectionData.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Subsystem/MA_RunSubsystem.h"

namespace
{
	bool IsCurrentStartRoom(UMA_RunSubsystem* RunSubsystem)
	{
		if (!RunSubsystem)
		{
			return false;
		}

		const FRunState& RunState = RunSubsystem->GetRunState();
		const UMA_RoomPoolData* RoomPoolData = RunSubsystem->GetRoomPoolData();
		if (!RoomPoolData)
		{
			return RunState.CurrentDepth == 0;
		}

		for (const FRoomDefinition& Room : RoomPoolData->Rooms)
		{
			if (Room.RoomID == RunState.CurrentRoomID)
			{
				return Room.RoomType == ERoomType::Start;
			}
		}

		return RunState.CurrentDepth == 0;
	}

	FMAStatModifier MakeInverseModifier(const FMAStatModifier& Modifier)
	{
		FMAStatModifier Inverse;
		Inverse.MaxHealthAdd = -Modifier.MaxHealthAdd;
		Inverse.DamageAdd = -Modifier.DamageAdd;
		Inverse.AttackSpeedAdd = -Modifier.AttackSpeedAdd;
		Inverse.SkillCooldownAdd = -Modifier.SkillCooldownAdd;
		Inverse.ProjectileSpeedAdd = -Modifier.ProjectileSpeedAdd;
		Inverse.RangeAdd = -Modifier.RangeAdd;
		Inverse.ProjectileCountAdd = -Modifier.ProjectileCountAdd;
		Inverse.SpreadAngleAdd = -Modifier.SpreadAngleAdd;
		Inverse.MaxSpeedAdd = -Modifier.MaxSpeedAdd;
		Inverse.ProjectileScaleAdd = -Modifier.ProjectileScaleAdd;
		Inverse.PierceAdd = -Modifier.PierceAdd;
		return Inverse;
	}
}

AMA_CharacterSelectActor::AMA_CharacterSelectActor()
{
	PreviewMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("PreviewMesh"));
	PreviewMesh->SetupAttachment(InfoSphere.Get());
	PreviewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMA_CharacterSelectActor::BeginPlay()
{
	Super::BeginPlay();
	RefreshFromCharacterData();
}

void AMA_CharacterSelectActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshFromCharacterData();
}

void AMA_CharacterSelectActor::OnInteracted(AMA_CharacterBase* Player)
{
	if (!Player || !CharacterData)
	{
		return;
	}

	UGameInstance* GI = Player->GetGameInstance();
	UMA_RunSubsystem* RunSubsystem = GI ? GI->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	if (!RunSubsystem)
	{
		return;
	}

	if (bOnlyAllowDepthZero && !IsCurrentStartRoom(RunSubsystem))
	{
		return;
	}

	AMA_PlayerStateBase* PlayerState = Player->GetMAPlayerState();
	UMA_CharacterSelectionData* PreviousCharacter = RunSubsystem->GetSelectedCharacter();
	UMA_CharacterSelectionData* NewCharacter = CharacterData.Get();
	const bool bPreviousEffectsApplied = RunSubsystem->AreSelectedCharacterEffectsApplied();

	if (!NewCharacter || PreviousCharacter == NewCharacter)
	{
		return;
	}

	if (PlayerState && PreviousCharacter && bPreviousEffectsApplied)
	{
		PlayerState->RemovePersistentTags(PreviousCharacter->PersistentTags);
		PlayerState->AddStatModifier(MakeInverseModifier(PreviousCharacter->StatModifier));
	}

	if (CharacterData->SkeletalMesh)
	{
		Player->ApplyMesh(CharacterData->SkeletalMesh, CharacterData->AnimClass);
	}

	Player->OverrideSFXSet(CharacterData->SFXSet);

	if (PlayerState)
	{
		PlayerState->AddPersistentTags(CharacterData->PersistentTags);
		PlayerState->AddStatModifier(CharacterData->StatModifier);
	}

	if (CharacterData->bRefillHealthOnSelect && PlayerState)
	{
		Player->Heal(PlayerState->GetFinalStats().MaxHealth);
	}

	CharacterData->ApplyActiveSkillLoadoutToPlayer(Player);

	RunSubsystem->SetSelectedCharacter(NewCharacter);

	if (PreviousCharacter)
	{
		CharacterData = PreviousCharacter;
		RefreshFromCharacterData();
	}
}

void AMA_CharacterSelectActor::RefreshFromCharacterData()
{
	if (!CharacterData)
	{
		return;
	}

	InteractInfo = CharacterData->DisplayInfo;
	if (InteractInfo.InteractHint.IsEmpty())
	{
		InteractInfo.InteractHint = FText::FromString(TEXT("E 키로 선택"));
	}
	RefreshInfoWidget();

	if (PreviewMesh)
	{
		PreviewMesh->SetSkeletalMesh(CharacterData->SkeletalMesh);
		PreviewMesh->SetAnimInstanceClass(CharacterData->AnimClass);
	}
}
