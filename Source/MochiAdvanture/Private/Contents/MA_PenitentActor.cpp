#include "Contents/MA_PenitentActor.h"

#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"

AMA_PenitentActor::AMA_PenitentActor()
{
}

void AMA_PenitentActor::BeginPlay()
{
	// UpdateDescription();
	Super::BeginPlay(); // 위젯 초기화 시 최신 Description이 반영되도록 Super 전에 호출
}

void AMA_PenitentActor::OnInteracted(AMA_CharacterBase* Player)
{
	if (!Player) return;

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSub) return;

	if (HPCost <= 0.f || SoulGain <= 0) return;

	UGameplayStatics::ApplyDamage(Player, HPCost, nullptr, this, nullptr);
	RunSub->AddSouls(SoulGain);

	HPCost *= 2.f;
	// UpdateDescription();
	RefreshInfoWidget();
}

void AMA_PenitentActor::UpdateDescription()
{
	// 이 함수는 현재 쓰이지 않음
	InteractInfo.Description = FText::Format(
		FText::FromString(TEXT("HP -{0}  /  Soul +{1}")),
		FText::AsNumber(FMath::FloorToInt(HPCost)),
		FText::AsNumber(SoulGain)
	);
}
