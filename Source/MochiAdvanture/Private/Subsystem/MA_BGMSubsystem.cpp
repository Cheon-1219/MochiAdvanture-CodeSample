#include "Subsystem/MA_BGMSubsystem.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UMA_BGMSubsystem::HandleTransitionStart(USoundBase* NextBGM)
{
	// 같은 BGM이면 FadeOut 없이 그대로 유지
	if (NextBGM == CurrentBGM)
	{
		return;
	}

	// 다른 BGM(null 포함)으로 전환 → 현재 BGM FadeOut
	if (IsValid(BGMAudioComp) && BGMAudioComp->IsPlaying())
	{
		BGMAudioComp->FadeOut(FadeOutTime, 0.0f);
	}
}

void UMA_BGMSubsystem::StopBGM()
{
	if (IsValid(BGMAudioComp) && BGMAudioComp->IsPlaying())
	{
		BGMAudioComp->Stop();
	}
	CurrentBGM = nullptr;
}

void UMA_BGMSubsystem::FadeOutBGM()
{
	if (IsValid(BGMAudioComp) && BGMAudioComp->IsPlaying())
	{
		BGMAudioComp->FadeOut(FadeOutTime, 0.0f);
	}
	CurrentBGM = nullptr;
}

void UMA_BGMSubsystem::HandleFadeIn(USoundBase* NextBGM)
{
	// null → BGM 없음. FadeOut은 이미 HandleTransitionStart에서 시작됨.
	if (!IsValid(NextBGM))
	{
		CurrentBGM = nullptr;
		return;
	}

	// 같은 BGM → 이미 재생 중, 아무것도 안 함
	if (NextBGM == CurrentBGM)
	{
		RestoreCurrentBGMIfNeeded();
		return;
	}

	CurrentBGM = NextBGM;

	UWorld* World = GetGameInstance()->GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (!IsValid(BGMAudioComp))
	{
		// 최초 생성. bAutoDestroy=false, bPersistAcrossLevelTransitions=true
		BGMAudioComp = UGameplayStatics::CreateSound2D(
			World, NextBGM, 1.0f, 1.0f, 0.0f, nullptr, true, false);
	}

	if (IsValid(BGMAudioComp))
	{
		BGMAudioComp->SetSound(NextBGM);
		BGMAudioComp->FadeIn(FadeInTime);
	}
}

void UMA_BGMSubsystem::RestoreCurrentBGMIfNeeded()
{
	if (!IsValid(CurrentBGM))
	{
		return;
	}

	UWorld* World = GetGameInstance()->GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (!IsValid(BGMAudioComp))
	{
		BGMAudioComp = UGameplayStatics::CreateSound2D(
			World, CurrentBGM, 1.0f, 1.0f, 0.0f, nullptr, true, false);
	}

	if (IsValid(BGMAudioComp) && !BGMAudioComp->IsPlaying())
	{
		BGMAudioComp->SetSound(CurrentBGM);
		BGMAudioComp->FadeIn(FadeInTime);
	}
}
