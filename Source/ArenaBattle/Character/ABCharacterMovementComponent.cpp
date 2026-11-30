// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/ABCharacterMovementComponent.h"
#include <ArenaBattle.h>
#include <GameFramework/Character.h>

UABCharacterMovementComponent::UABCharacterMovementComponent()
{
	// 기본 값 설정.
	bPressedTeleport = false;
	bDidTeleport = false;
	
	// 텔레포트로 이동할 거리(6미터).
	TeleportOffset = 600.0f;

	// 텔레포트 쿨타임(단위: 초).
	TeleportCooltime = 3.0f;
}

void UABCharacterMovementComponent::SetTeleportCommand()
{
	// 텔레포트 입력이 들어오면 변수 값 true로 설정.
	bPressedTeleport = true;
}

void UABCharacterMovementComponent::ABTeleport()
{
	// 시선 방향으로 텔레포트 이동 처리.
	if (CharacterOwner)
	{
		AB_SUBLOG(LogABTeleport, Log, TEXT("%s"), TEXT("Teleport Begin"));

		// 텔레포트 위치 구하기.
		FVector TargetLocation
			= CharacterOwner->GetActorLocation()
			+ CharacterOwner->GetActorForwardVector() * TeleportOffset;

		// 텔레포트 수행.
		CharacterOwner->TeleportTo(
			TargetLocation,
			CharacterOwner->GetActorRotation(),
			false,
			true
		);

		// 텔레포트 수행 후 불리언 값 설정.
		bDidTeleport = true;

		// 텔레포트 쿨타임 처리 타이머 설정.
		FTimerHandle Handle;
		GetWorld()->GetTimerManager().SetTimer(
			Handle,
			FTimerDelegate::CreateLambda([&]()
				{
					// 쿨타임이 지났으면 false로 초기화.
					bDidTeleport = false;

					AB_SUBLOG(
						LogABTeleport, 
						Log, 
						TEXT("%s"), 
						TEXT("Teleport End")
					);
				}
			), TeleportCooltime, false
		);
	}
}

void UABCharacterMovementComponent::OnMovementUpdated(
	float DeltaSeconds, 
	const FVector& OldLocation, 
	const FVector& OldVelocity)
{
	Super::OnMovementUpdated(DeltaSeconds, OldLocation, OldVelocity);

	// 텔레포트 실행 조건 확인 후 텔레포트 함수 호출.
	if (bPressedTeleport && !bDidTeleport)
	{
		ABTeleport();
	}

	if (bPressedTeleport)
	{
		bPressedTeleport = false;
	}
}
