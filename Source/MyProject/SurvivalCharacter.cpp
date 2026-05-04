#include "SurvivalCharacter.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

// Sets default values
ASurvivalCharacter::ASurvivalCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// Initialize Stamina variables
	MaxStamina = 100.0f;
	CurrentStamina = 100.0f;
	StaminaRegenRate = 15.0f;
	StaminaDrainRate = 20.0f;
	StaminaRegenDelay = 2.0f;

	// Initialize Movement variables
	WalkSpeed = 200.0f;
	SprintSpeed = 1000.0f;
	bIsSprinting = false;
	LastSprintTime = 0.0f;

	// Setup character movement component defaults
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	}
}

// Called when the game starts or when spawned
void ASurvivalCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	if (HasAuthority())
	{
		CurrentStamina = MaxStamina;
	}
}

// Called every frame
void ASurvivalCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Stamina logic only runs on the server
	if (HasAuthority())
	{
		HandleStamina(DeltaTime);
	}
}

void ASurvivalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASurvivalCharacter, MaxStamina);
	DOREPLIFETIME(ASurvivalCharacter, CurrentStamina);
	DOREPLIFETIME(ASurvivalCharacter, StaminaRegenRate);
	
	// Replicate sprint state to simulated proxies so they animate/move correctly
	// COND_SimulatedOnly ensures the locally controlled client doesn't get their locally predicted sprint state overwritten
	DOREPLIFETIME_CONDITION(ASurvivalCharacter, bIsSprinting, COND_SimulatedOnly);
}

// Called to bind functionality to input
void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Example bindings using older input system, replace with Enhanced Input if needed
	PlayerInputComponent->BindAction("Sprint", IE_Pressed, this, &ASurvivalCharacter::StartSprinting);
	PlayerInputComponent->BindAction("Sprint", IE_Released, this, &ASurvivalCharacter::StopSprinting);
}

void ASurvivalCharacter::StartSprinting()
{
	if (CurrentStamina > 0.0f && GetCharacterMovement()->MovementMode != MOVE_Falling)
	{
		// Optimistically start sprinting locally for responsiveness
		bIsSprinting = true;
		UpdateMovementSpeed();

		// Notify the server
		Server_SetIsSprinting(true);
	}
}

void ASurvivalCharacter::StopSprinting()
{
	// Optimistically stop sprinting locally
	bIsSprinting = false;
	UpdateMovementSpeed();

	// Notify the server
	Server_SetIsSprinting(false);
}

void ASurvivalCharacter::UpdateMovementSpeed()
{
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	}
}

void ASurvivalCharacter::Server_SetIsSprinting_Implementation(bool bNewSprinting)
{
	// Server-side validation
	if (bNewSprinting && CurrentStamina <= 0.0f)
	{
		return; // Prevent sprinting if out of stamina
	}

	bIsSprinting = bNewSprinting;
	UpdateMovementSpeed();
}

bool ASurvivalCharacter::Server_SetIsSprinting_Validate(bool bNewSprinting)
{
	return true; // Optional: add anti-cheat validation here
}

void ASurvivalCharacter::Client_ForceStopSprinting_Implementation()
{
	// Called on the owning client from the server to force them to stop sprinting
	if (bIsSprinting)
	{
		bIsSprinting = false;
		UpdateMovementSpeed();
	}
}

void ASurvivalCharacter::HandleStamina(float DeltaTime)
{
	if (bIsSprinting)
	{
		// Drain stamina
		CurrentStamina -= StaminaDrainRate * DeltaTime;
		CurrentStamina = FMath::Clamp(CurrentStamina, 0.0f, MaxStamina);
		
		LastSprintTime = GetWorld()->GetTimeSeconds();

		// Force stop sprinting if stamina depleted
		if (CurrentStamina <= 0.0f)
		{
			bIsSprinting = false;
			UpdateMovementSpeed();
			
			// Tell the owning client to stop predicting the sprint
			Client_ForceStopSprinting();
		}
	}
	else
	{
		// Regenerate stamina
		float CurrentTime = GetWorld()->GetTimeSeconds();
		if (CurrentTime - LastSprintTime >= StaminaRegenDelay)
		{
			if (CurrentStamina < MaxStamina)
			{
				CurrentStamina += StaminaRegenRate * DeltaTime;
				CurrentStamina = FMath::Clamp(CurrentStamina, 0.0f, MaxStamina);
			}
		}
	}
	
	// Optional: Fire event on server immediately if server is also a listening client
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnStaminaChanged(CurrentStamina, MaxStamina);
	}
}

void ASurvivalCharacter::OnRep_CurrentStamina()
{
	// This will fire on clients when CurrentStamina is updated from the server
	OnStaminaChanged(CurrentStamina, MaxStamina);
}

void ASurvivalCharacter::OnRep_IsSprinting()
{
	// Fires on simulated proxies when sprint state changes so they interpolate at the right speed
	UpdateMovementSpeed();
}

void ASurvivalCharacter::OnStaminaChanged_Implementation(float NewStamina, float Max)
{
	// Default implementation, can be overridden in Blueprints for UI updates
}
