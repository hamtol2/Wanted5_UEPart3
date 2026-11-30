// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ABCharacterMovementComponent.generated.h"

/**
 * 
 */
UCLASS()
class ARENABATTLE_API UABCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
	
public:
	UABCharacterMovementComponent();

	// 텔레포트 입력 전달 받을 때 사용할 함수.
	void SetTeleportCommand();

protected:
	// 텔레포트 처리 함수.
	virtual void ABTeleport();

	virtual void OnMovementUpdated(
		float DeltaSeconds, 
		const FVector& OldLocation, 
		const FVector& OldVelocity) override;

public:
	// 텔레포트 입력이 눌렸는지 확인하는 플래그.
	// 입력이 전달되면 true로 설정.
	uint8 bPressedTeleport : 1;

	// 텔레포트가 수행 중인지 확인하는 플래그.
	uint8 bDidTeleport : 1;

protected:
	// 텔레포트 거리.
	UPROPERTY()
	float TeleportOffset;

	// 텔레포트 쿨타임.
	UPROPERTY()
	float TeleportCooltime;
};
