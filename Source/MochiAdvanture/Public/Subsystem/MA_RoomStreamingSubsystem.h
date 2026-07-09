#pragma once

#include "CoreMinimal.h"
#include "MA_RunSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "MA_RoomStreamingSubsystem.generated.h"

class UMA_ScreenFadeWidget;
class AMA_CharacterBase;
class AMA_RoomAnchor;
class AMA_RunGameMode;

/** 전환 파이프라인 단계. */
UENUM(BlueprintType)
enum class ERoomStreamingState : uint8
{
	Idle,              // 대기
	FadingOut,         // 페이드아웃 중
	MapSelecting,      // 암전 상태에서 런 맵 노드 선택 대기
	Loading,           // 스트리밍 레벨 로드 요청 완료 대기
	WaitingForAnchor,  // RoomAnchor 탐색 중 (Tick 폴링)
	MovingPlayer,      // 플레이어 이동 처리
	UnloadingOldRoom,  // 이전 레벨 언로드 요청
	FadingIn           // 페이드인 중
};

/** 전환 중 필요한 임시 정보. 전환 완료 후 초기화. */
USTRUCT(BlueprintType)
struct FPendingRoomTransition
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FGeneratedRoomResult GeneratedRoom;

	/** 언로드할 이전 레벨 이름. */
	UPROPERTY(BlueprintReadOnly)
	FName PreviousLevelName = NAME_None;
};

/**
 * 레벨 스트리밍(로드/언로드)과 플레이어 이동을 담당하는 World 서브시스템.
 *
 * 전환 파이프라인:
 *   BeginTransition → FadeOut → LoadLevel → WaitAnchor(Tick)
 *   → MovePlayer → UnloadOld → FadeIn → Finish
 *
 * 룸 라이프사이클 이벤트는 AMA_RunGameMode로 위임.
 * GetAllActorsOfClass/Interface 대신 Level->Actors 직접 순회 (스트리밍 타이밍 문제 회피).
 */
UCLASS()
class MOCHIADVANTURE_API UMA_RoomStreamingSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** WaitingForAnchor 상태일 때만 Tick 실행. RoomAnchor 탐색 폴링에 사용. */
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;

	// ── Public API ──────────────────────────────────────────────

	/** 새 런의 첫 방을 생성하고 전환 시작. BootStrapper에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Streaming")
	bool StartRunAndLoadFirstRoom(int32 Seed);

	/** ExitPortal Overlap 시 호출. FadeOut 이후 암전 상태에서 노드 맵을 연다. */
	UFUNCTION(BlueprintCallable, Category = "Streaming")
	bool StartMapSelectionTransition(bool bIsFirstRoom = false);

	/** RunMap UI에서 노드 선택 성공 후 호출. 기존 스트리밍 로드 파이프라인으로 복귀한다. */
	UFUNCTION(BlueprintCallable, Category = "Streaming")
	bool ContinueMapSelectionWithRoom(const FGeneratedRoomResult& GeneratedRoom);

	/** 이미 선택된 룸 결과로 즉시 전환한다. 디버그/호환 경로용. */
	UFUNCTION(BlueprintCallable, Category = "Streaming")
	bool MoveToNextGeneratedRoom(const FGeneratedRoomResult& GeneratedRoom);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Streaming")
	FORCEINLINE ERoomStreamingState GetStreamingState() const { return StreamingState; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Streaming")
	bool IsTransitionInProgress() const;

	/** FadeWidget.OnFadeOutFinished 콜백. CleanupActors 후 레벨 로드 시작. */
	UFUNCTION(BlueprintCallable, Category = "Streaming")
	void NotifyFadeOutFinished();

	/** FadeWidget.OnFadeInFinished 콜백. 전환 파이프라인 종료. */
	UFUNCTION(BlueprintCallable, Category = "Streaming")
	void NotifyFadeInFinished();

protected:
	/** 전환 시작. 입력 차단, FadeWidget 초기화, FadeOut 시작. */
	void BeginTransition(const FGeneratedRoomResult& GeneratedRoom, bool bIsFirstRoom = false);

	/** 맵 선택 전환 시작. FadeOut 이후 PlayerController가 RunMapWidget을 연다. */
	void BeginMapSelectionTransition(bool bIsFirstRoom = false);

	/** LoadStreamLevel 호출 후 WaitingForAnchor 상태로 전환. */
	void StartLoadLevel();

	/** 레벨 가시화 + RoomAnchor 발견 시 MovePlayerToRoom 진행. Tick에서 호출. */
	void TryResolveLoadedRoom();

	/** 플레이어 위치/회전 설정, CommitEnteredRoom, GameMode::NotifyRoomLoaded 호출. */
	void MovePlayerToRoom();

	/** 이전 레벨 언로드 후 FadeIn 시작. */
	void UnloadPreviousRoom();

	/** 입력 해제, 상태 초기화, GameMode::NotifyTransitionFinished 호출. */
	void FinishTransition();

	/** FadeWidgetClass를 로드해 뷰포트에 추가하고 콜백을 바인딩. */
	bool InitializeFadeWidget();

	/**
	 * 방 전환 전 IMA_RoomTransitionCleanupInterface 액터 정리.
	 * CurrentAnchor 레벨 + PersistentLevel 모두 순회
	 * (SpawnActor로 생성된 액터는 Persistent에 있기 때문).
	 */
	void CleanupRoomTransitionActors() const;

	/** 스트리밍 레벨에서 AMA_RoomAnchor를 탐색해 반환. */
	AMA_RoomAnchor* FindRoomAnchorInStreamingLevel(FName StreamingLevelName) const;

	void BlockPlayerInput() const;
	void UnblockPlayerInput() const;
	AMA_CharacterBase* GetPlayerCharacter() const;
	AMA_RunGameMode* GetRunGameMode() const;
	bool OpenRunMapWidget() const;

	// ── 프로퍼티 ────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMA_ScreenFadeWidget> FadeWidgetClass;

	UPROPERTY()
	TObjectPtr<UMA_ScreenFadeWidget> FadeWidget;

	UPROPERTY(VisibleAnywhere, Category = "Streaming")
	ERoomStreamingState StreamingState = ERoomStreamingState::Idle;

	UPROPERTY(VisibleAnywhere, Category = "Streaming")
	bool bTransitionInProgress = false;

	UPROPERTY(VisibleAnywhere, Category = "Streaming")
	bool bWaitingForMapSelection = false;

	UPROPERTY(VisibleAnywhere, Category = "Streaming")
	bool bPendingFirstRoomSelection = false;

	/** 현재 로드된 스트리밍 레벨 이름. 이전 레벨 언로드 시 사용. */
	UPROPERTY(VisibleAnywhere, Category = "Streaming")
	FName CurrentLoadedLevelName = NAME_None;

	/** 현재 방의 RoomAnchor. CleanupActors·MovePlayer에서 참조. */
	UPROPERTY()
	TObjectPtr<AMA_RoomAnchor> CurrentRoomAnchor;

	/** 로드 중인 다음 방의 RoomAnchor. 발견 시 CurrentRoomAnchor로 승격. */
	UPROPERTY()
	TObjectPtr<AMA_RoomAnchor> PendingRoomAnchor;

	UPROPERTY(VisibleAnywhere, Category = "Streaming")
	FPendingRoomTransition PendingTransition;

	/** WaitingForAnchor 상태의 폴링 간격 (초). */
	UPROPERTY(EditAnywhere, Category = "Streaming")
	float PollInterval = 0.05f;

	float PollAccumulator = 0.f;
};
