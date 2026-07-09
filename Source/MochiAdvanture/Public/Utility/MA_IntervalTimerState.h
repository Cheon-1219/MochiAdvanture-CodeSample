#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"

struct FMAIntervalTimerState
{
	float CurrentInterval = 0.f;
	double CycleStartTimeSeconds = 0.0;
	bool bHasActiveCycle = false;

	void Reset()
	{
		CurrentInterval = 0.f;
		CycleStartTimeSeconds = 0.0;
		bHasActiveCycle = false;
	}

	bool HasActiveCycle() const
	{
		return bHasActiveCycle;
	}

	bool IsIntervalDifferent(float NewInterval, float Tolerance = KINDA_SMALL_NUMBER) const
	{
		return !bHasActiveCycle || !FMath::IsNearlyEqual(CurrentInterval, NormalizeInterval(NewInterval), Tolerance);
	}

	float GetFirstDelay(const UWorld* World, float NewInterval, bool bPreserveProgress) const
	{
		const float SafeNewInterval = NormalizeInterval(NewInterval);
		if (!bPreserveProgress || !bHasActiveCycle || !World)
		{
			return SafeNewInterval;
		}

		const double ElapsedTime = FMath::Max(0.0, static_cast<double>(World->GetTimeSeconds()) - CycleStartTimeSeconds);
		return FMath::Max(SafeNewInterval - static_cast<float>(ElapsedTime), KINDA_SMALL_NUMBER);
	}

	void ScheduleCycle(const UWorld* World, float NewInterval, bool bPreserveProgress)
	{
		CurrentInterval = NormalizeInterval(NewInterval);

		if (!bPreserveProgress || !bHasActiveCycle || !World)
		{
			CycleStartTimeSeconds = World ? static_cast<double>(World->GetTimeSeconds()) : 0.0;
		}

		bHasActiveCycle = true;
	}

	void MarkCycleTriggered(const UWorld* World, float Interval)
	{
		CurrentInterval = NormalizeInterval(Interval);
		CycleStartTimeSeconds = World ? static_cast<double>(World->GetTimeSeconds()) : 0.0;
		bHasActiveCycle = true;
	}

private:
	static float NormalizeInterval(float Interval)
	{
		return FMath::Max(Interval, KINDA_SMALL_NUMBER);
	}
};
