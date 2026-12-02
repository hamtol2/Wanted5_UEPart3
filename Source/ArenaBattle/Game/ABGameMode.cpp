// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/ABGameMode.h"
#include "ABGameMode.h"
#include "Player/ABPlayerController.h"
#include "ABPlayerState.h"

// < 이모양의 괄호가 최근 C++에서 권장하는 인클루드 구문입니다.
// " 따옴표는 같은 경로에 있는 헤더 인클루드할 때 사용하라고 권장합니다.
#include <ArenaBattle.h>
#include "ABGameState.h"

#include <EngineUtils.h>
#include <GameFramework/PlayerStart.h>

AABGameMode::AABGameMode()
{
	static ConstructorHelpers::FClassFinder<APawn> DefaultPawnClassRef(TEXT("/Script/Engine.Blueprint'/Game/ArenaBattle/Blueprint/BP_ABCharacterPlayer.BP_ABCharacterPlayer_C'"));
	if (DefaultPawnClassRef.Class)
	{
		DefaultPawnClass = DefaultPawnClassRef.Class;
	}

	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerClassRef(TEXT("/Script/ArenaBattle.ABPlayerController"));
	if (PlayerControllerClassRef.Class)
	{
		PlayerControllerClass = PlayerControllerClassRef.Class;
	}

	GameStateClass = AABGameState::StaticClass();

	// 플레이어 스테이트 클래스 지정.
	PlayerStateClass = AABPlayerState::StaticClass();
}

FTransform AABGameMode::GetRandomStartTransform() const
{
	// 플레이어 스타트 액터 배열에서 랜덤으로 선택 후 반환.
	if (PlayerStartArray.Num() == 0)
	{
		return FTransform(FVector(0.0f, 0.0f, 45.8f));
	}

	// 랜덤으로 인덱스 선택.
	int32 RandIndex = FMath::RandRange(0, PlayerStartArray.Num() - 1);

	return PlayerStartArray[RandIndex]->GetActorTransform();
}

void AABGameMode::OnPlayerKilled(
	AController* Killer, 
	AController* KilledPlayer, 
	APawn* KilledPawn)
{
	// 로그 출력.
	AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("Begin"));

	// 점수 획득 처리.
	APlayerState* KillerPlayerState = Killer->PlayerState;
	if (KillerPlayerState)
	{
		// 이게 OOP가 공격 받는 이유 중 하나.
		KillerPlayerState->SetScore(KillerPlayerState->GetScore() + 1);

		// 목표 킬(점수) 수.
		static int32 TargetScore = 3;

		// 목표 점수에 도달했으면.
		if (KillerPlayerState->GetScore() >= TargetScore)
		{
			// 경기 종료 처리.
			FinishMatch();
		}
	}
}

void AABGameMode::PreLogin(
	const FString& Options, 
	const FString& Address, 
	const FUniqueNetIdRepl& UniqueId, 
	FString& ErrorMessage)
{
	AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("==============================="));
	AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("Begin"));

	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	// NetDriver 가져오기.
	UNetDriver* NetDriver = GetNetDriver();
	if (NetDriver)
	{
		// 서버 입장에서 클라이언트의 접속이 있는지 확인.
		if (NetDriver->ClientConnections.Num() == 0)
		{
			AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("No client connections"));
		}
		else
		{
			for (const auto& Connection : NetDriver->ClientConnections)
			{
				AB_LOG(
					LogABNetwork, 
					Log, 
					TEXT("Client connection: %s"), 
					*Connection->GetName()
				);
			}
		}
	}
	else
	{
		AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("No NetDriver"));
	}

	AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("End"));
}

APlayerController* AABGameMode::Login(
	UPlayer * NewPlayer, 
	ENetRole InRemoteRole, 
	const FString & Portal, 
	const FString & Options, 
	const FUniqueNetIdRepl & UniqueId, 
	FString & ErrorMessage)
{
	AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("Begin"));

	APlayerController* NewPlayerController = Super::Login(
		NewPlayer, InRemoteRole, Portal, Options, UniqueId, ErrorMessage);

	AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("End"));

	return NewPlayerController;
}

void AABGameMode::PostLogin(APlayerController* NewPlayer)
{
	//AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("Begin"));

	Super::PostLogin(NewPlayer);

	//AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("End"));
}

void AABGameMode::StartPlay()
{
	//AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("Begin"));
	
	Super::StartPlay();
	
	//AB_LOG(LogABNetwork, Log, TEXT("%s"), TEXT("End"));

	// 월드에 배치된 플레이어 스타트 액터 검색 후 저장.
	// EngineUtils.h 인클루드 필요.
	for (auto* PlayerStart : TActorRange<APlayerStart>(GetWorld()))
	{
		PlayerStartArray.Add(PlayerStart);
	}
}

void AABGameMode::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// 카운트 다운 (게임 시간 제한).
	GetWorld()->GetTimerManager().SetTimer(
		GameTimerHandle,
		this,
		&AABGameMode::DefaultGameTimer,
		GetWorldSettings()->GetEffectiveTimeDilation() /*1.0f*/,
		true
	);
}

void AABGameMode::DefaultGameTimer()
{
	// 남은 시간을 계산.
	auto* const ABGameState = Cast<AABGameState>(GameState);
	if (ABGameState)
	{
		// 1초씩 감소 처리.
		ABGameState->RemainingTime -= 1;

		// 남은 시간 출력.
		AB_LOG(
			LogABNetwork,
			Log,
			TEXT("Remaining Time: %d"),
			ABGameState->RemainingTime
		);

		// 게임시간이 모두 흘렀는지 확인.
		if (ABGameState->RemainingTime <= 0)
		{
			// 게임 시간이 모두 지났으면 매치(경기) 상태 변경.
			if (GetMatchState() == MatchState::InProgress)
			{
				// 경기가 진행 중일 때는 경기 종료 처리.
				FinishMatch();
			}

			// 게임이 종료되고, 다음 경기를 기다리는 중일 때는 월드 이동.
			else if (GetMatchState() == MatchState::WaitingPostMatch)
			{
				// ServerTravel은 서버에 접속한 클라이언트의 접속을 유지한채로
				// 다른 레벨로 이동시키는 함수.
				GetWorld()->ServerTravel(
					TEXT("/Game/ArenaBattle/Maps/Part3Step2?listen")
				);
			}
		}
	}
}

void AABGameMode::FinishMatch()
{
	auto* const ABGameState = Cast<AABGameState>(GameState);
	if (ABGameState && IsMatchInProgress() 
		/*GetMatchState() == MatchState::InProgress*/)
	{
		// 경기 종료 함수.
		EndMatch();

		// 경기 종료 처리 후 잠시 대기를 위해 타이머 시간 조정.
		ABGameState->RemainingTime = ABGameState->ShowResultWaitingTime;
	}
}
