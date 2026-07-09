#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MA_BGMSubsystem.generated.h"

class USoundBase;
class UAudioComponent;

/**
 * SubLevel별 BGM을 관리하는 GameInstance 서브시스템.
 *
 * - null BGM → 현재 BGM FadeOut 후 종료
 * - 동일 BGM → 끊김 없이 유지 (FadeOut/FadeIn 없음)
 * - 다른 BGM → FadeOut 후 FadeIn
 *
 * RoomStreamingSubsystem의 BeginTransition / UnloadPreviousRoom에서 호출.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_BGMSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** BeginTransition 시 호출. 다른 BGM이면 현재 BGM FadeOut 시작. */
	void HandleTransitionStart(USoundBase* NextBGM);

	/** 레벨 이동 등 즉시 정지가 필요할 때 호출. FadeOut 없이 바로 중단. */
	void StopBGM();

	/** 현재 BGM을 FadeOut으로 종료. */
	void FadeOutBGM();

	/** FadeIn 시작 시 호출. null이면 종료, 동일이면 유지, 다르면 FadeIn. */
	void HandleFadeIn(USoundBase* NextBGM);

	/** 볼륨 0 등으로 현재 BGM 컴포넌트가 멈췄을 때 같은 BGM을 다시 재생한다. */
	void RestoreCurrentBGMIfNeeded();

private:
	UPROPERTY()
	TObjectPtr<UAudioComponent> BGMAudioComp;

	UPROPERTY()
	TObjectPtr<USoundBase> CurrentBGM;

	static constexpr float FadeOutTime = 1.0f;
	static constexpr float FadeInTime  = 1.0f;
};
