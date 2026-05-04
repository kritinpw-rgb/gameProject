#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalCharacter.generated.h"

UCLASS()
class MYPROJECT_API ASurvivalCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ASurvivalCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- Stamina System Variables ---

	UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina")
	float MaxStamina;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentStamina, VisibleAnywhere, BlueprintReadOnly, Category = "Stamina")
	float CurrentStamina;

	UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina")
	float StaminaRegenRate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina")
	float StaminaDrainRate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina")
	float StaminaRegenDelay;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float SprintSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float WalkSpeed;

protected:
	// --- Stamina System Logic ---

	// Replicated variable to keep track of sprinting state on all clients
	UPROPERTY(ReplicatedUsing = OnRep_IsSprinting)
	bool bIsSprinting;

	// Timer to track when we last sprinted for the regen delay
	float LastSprintTime;

	// Blueprint implementable event for UI updates when stamina changes
	UFUNCTION(BlueprintNativeEvent, Category = "Stamina")
	void OnStaminaChanged(float NewStamina, float Max);
	
	UFUNCTION()
	virtual void OnRep_CurrentStamina();

	UFUNCTION()
	virtual void OnRep_IsSprinting();

	// Updates the max walk speed based on sprinting state
	void UpdateMovementSpeed();

	// Server-side logic for ticking stamina
	void HandleStamina(float DeltaTime);

public:
	// Call these to start and stop sprinting (bind to your input actions)
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void StartSprinting();

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void StopSprinting();

protected:
	// Server RPC to handle sprint requests
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SetIsSprinting(bool bNewSprinting);

	// Client RPC to force stop sprinting if stamina runs out on the server
	UFUNCTION(Client, Reliable)
	void Client_ForceStopSprinting();
};
