// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "SwitchInterface.generated.h"

UENUM(BlueprintType)
enum class EFloorSwitchMode : uint8
{
	WhilePressed UMETA(DisplayName="WhilePressed"),
	Toggle UMETA(DisplayName="ToggleWhenPressed"),
	StayOn UMETA(DisplayName="AlwaysOn"),
	TurnOff UMETA(DisplayName="AlwaysOff")
};

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class USwitchInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class FPSATCPP_API ISwitchInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Switch")
	void OnSwitchCommand(AActor* Source, EFloorSwitchMode Mode, bool bPressed);
};

/** One object's on/off, combined from every switch that commands it. */
struct FSwitchDriveState
{
	TSet<TWeakObjectPtr<AActor>> HeldSwitches;
	TSet<TWeakObjectPtr<AActor>> Suppressed;
	bool bLatched = false;

	bool IsSuppressed(AActor* Source) const
	{
		for (const TWeakObjectPtr<AActor>& Item : Suppressed)
		{
			if (Item.Get() == Source)
			{
				return true;
			}
		}
		return false;
	}

	void ReleaseSuppressed(AActor* Source)
	{
		for (auto It = Suppressed.CreateIterator(); It; ++It)
		{
			if (It->Get() == Source)
			{
				It.RemoveCurrent();
			}
		}
	}

	bool IsOn()
	{
		for (auto It = HeldSwitches.CreateIterator(); It; ++It)
		{
			if (!It->IsValid())
			{
				It.RemoveCurrent();
			}
		}

		return bLatched || HeldSwitches.Num() > 0;
	}

	bool Apply(AActor* Source, EFloorSwitchMode Mode, bool bPressed)
	{
		if (Mode == EFloorSwitchMode::WhilePressed)
		{
			if (bPressed && IsValid(Source))
			{
				if (IsSuppressed(Source))
				{
					return IsOn();
				}
				HeldSwitches.Add(TWeakObjectPtr<AActor>(Source));
			}
			else
			{
				ReleaseSuppressed(Source);
				HeldSwitches.Remove(TWeakObjectPtr<AActor>(Source));
			}
		}
		else if (bPressed && Mode == EFloorSwitchMode::Toggle)
		{
			bLatched = !bLatched;
		}
		else if (bPressed && Mode == EFloorSwitchMode::StayOn)
		{
			Suppressed.Reset();
			bLatched = true;
		}
		else if (Mode == EFloorSwitchMode::TurnOff)
		{
			for (const TWeakObjectPtr<AActor>& Held : HeldSwitches)
			{
				if (Held.IsValid())
				{
					Suppressed.Add(Held);
				}
			}
			bLatched = false;
			HeldSwitches.Reset();
			return false;
		}

		return IsOn();
	}
};
