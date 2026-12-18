#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/LTCombatTypes.h"
#include "Combat/LTTurnQueue.h"
#include "LTBattleManager.generated.h"

class ULTCombatantComponent;
class ALTBattleArena;
class UDataTable;
class UCurveTable;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnBattleStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLTOnTurnStarted, ULTCombatantComponent*, Actor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnDamageDealt, ULTCombatantComponent*, Target, int32, Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FLTOnBattleEnded, bool, bVictory, int32, ExperienceGained, int32, LevelsGained);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnActionUsed, ULTCombatantComponent*, User, FText, ActionName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnElementHit, ULTCombatantComponent*, Target, float, Multiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnHeroRevived);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnReturnedToWorld);

class ULTInventoryComponent;
struct FLTTechniqueRow;
struct FLTItemRow;

/** Steuert einen rundenbasierten Kampf. Einmal pro Level platzieren. */
UCLASS()
class LOSTTOWER_API ALTBattleManager : public AActor
{
	GENERATED_BODY()

public:
	ALTBattleManager();

	// --- Konfiguration ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UDataTable> EnemyTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UCurveTable> HeroGrowth;

	/** Muss eine ULTCombatantComponent besitzen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSubclassOf<AActor> BattleEnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSubclassOf<UUserWidget> BattleHUDClass;

	/** RowStruct FLTTechniqueRow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UDataTable> TechniqueTable;

	/** RowStruct FLTItemRow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UDataTable> ItemTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	float EnemyTurnDelay = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	float CameraBlendTime = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	float PostBattleImmunitySeconds = 3.0f;

	/** Ab- und Aufblenden (je Richtung) beim Wechsel Welt <-> Kampf. 0 = harter Schnitt mit Kamerablende. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle", meta = (ClampMin = "0.0"))
	float TransitionFadeSeconds = 0.4f;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnBattleStarted OnBattleStarted;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnTurnStarted OnTurnStarted;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnDamageDealt OnDamageDealt;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnBattleEnded OnBattleEnded;

	/** Vor der Wirkung einer Aktion (Angriff, Technik, Item, Flucht). */
	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnActionUsed OnActionUsed;

	/** Nur bei Multiplikator != 1 (Schwäche oder Resistenz). */
	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnElementHit OnElementHit;

	/** Eine Wiederbelebungsfeder hat den Helden gerettet. */
	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnHeroRevived OnHeroRevived;

	/** Held ist wieder in der Welt (nach Sieg oder Flucht), Immunität läuft. */
	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnReturnedToWorld OnReturnedToWorld;

	// --- API ---

	/** false, wenn bereits ein Kampf läuft oder Immunität aktiv ist. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool StartBattle(APawn* Hero, const TArray<FName>& EnemyRows, ALTBattleArena* Arena, AActor* OverworldEnemy);

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitAttack(ULTCombatantComponent* Target);

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitDefend();

	/** Freigeschaltete Techniken des Helden (nach UnlockLevel). */
	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<FName> GetAvailableTechniques() const;

	/** Freigeschaltet und genug MP. */
	UFUNCTION(BlueprintPure, Category = "Battle")
	bool CanUseTechnique(FName Technique) const;

	/** Target wird bei AllEnemies ignoriert. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitTechnique(FName Technique, ULTCombatantComponent* Target);

	/** "Feuerball (3 MP)" */
	UFUNCTION(BlueprintPure, Category = "Battle")
	FText GetTechniqueLabel(FName Technique) const;

	/** Inventar-Ids mit Effekt RestoreHP/RestoreMP. */
	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<FName> GetBattleItems() const;

	/** Vorhanden, im Kampf nutzbar und hätte eine Wirkung. */
	UFUNCTION(BlueprintPure, Category = "Battle")
	bool CanUseItem(FName Item) const;

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitItem(FName Item);

	/** "Heiltrank x3" */
	UFUNCTION(BlueprintPure, Category = "Battle")
	FText GetItemLabel(FName Item) const;

	/** false, wenn ein Gegner bBlocksFlee hat. */
	UFUNCTION(BlueprintPure, Category = "Battle")
	bool CanFlee() const;

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitFlee();

	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ULTCombatantComponent*> GetTurnPreview(int32 Count) const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ULTCombatantComponent*> GetLivingEnemies() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	ULTCombatantComponent* GetHeroCombatant() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	ELTBattleState GetState() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	bool IsEncounterImmune() const;

	/** Nach Sieg: zurück in die Welt. Nach Niederlage: Level neu laden. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void FinishBattle();

	static int32 SumExperience(const TArray<ULTCombatantComponent*>& Enemies);

private:
	void AdvanceTurn();
	void ExecuteEnemyTurn();
	void ResolveAttack(ULTCombatantComponent* Attacker, ULTCombatantComponent* Target);
	/** true, wenn der Kampf damit beendet ist. */
	bool CheckOutcome();
	void SetPlayerBattleInput(bool bInBattle);

	/** Schaden anwenden, OnDamageDealt melden, tote Gegner aus der Queue nehmen, Held ggf. per Feder retten. */
	void ApplyDamage(ULTCombatantComponent* Target, int32 Damage);
	void ResolveTechniqueHit(const FLTTechniqueRow& Technique, ULTCombatantComponent* Target);
	/** true, wenn eine Feder verbraucht und der Held wiederbelebt wurde. */
	bool TryReviveHero();
	/** Held zurück in die Welt, HUD weg, Immunität. Sieg: Overworld-Gegner besiegt (oder zerstört ohne
	 *  LTOverworldEnemyComponent); sonst kehrt er heim. */
	void ReturnToWorld(bool bVictory);
	/** Teil von StartBattle nach dem Abblenden: Held in die Arena, Kamera, HUD, erster Zug. */
	void EnterArena();
	/** Teil von ReturnToWorld nach dem Abblenden. */
	void CompleteReturnToWorld(bool bVictory);
	/** Nach Niederlage und Abblenden: letzten Spielstand laden. */
	void RestartAfterDefeat();
	/** Blendet ab und ruft danach Then; ohne PlayerController oder Blendzeit sofort. */
	void FadeOutThen(TFunction<void()> Then);
	/** Blendet nach dem Wechsel wieder auf. */
	void FadeIn();
	APlayerController* GetHeroController() const;
	ULTInventoryComponent* GetHeroInventory() const;
	const FLTTechniqueRow* FindTechnique(FName Technique) const;
	const FLTItemRow* FindItem(FName Item) const;
	/** Mindestens eine Gegnerzeile dieses Kampfes hat bBlocksFlee. */
	bool bFleeBlocked = false;

	ELTBattleState State = ELTBattleState::Idle;

	FLTTurnQueue Queue;
	FRandomStream Stream;

	/** Index = Queue-Id. 0 = Held. */
	UPROPERTY()
	TArray<TObjectPtr<ULTCombatantComponent>> Combatants;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedEnemies;

	UPROPERTY()
	TObjectPtr<APawn> HeroPawn;

	UPROPERTY()
	TObjectPtr<ALTBattleArena> CurrentArena;

	UPROPERTY()
	TObjectPtr<AActor> CurrentOverworldEnemy;

	UPROPERTY()
	TObjectPtr<UUserWidget> BattleHUD;

	UPROPERTY()
	TObjectPtr<ULTCombatantComponent> CurrentActor;

	FTransform SavedHeroTransform;
	double ImmunityEndTime = -1.0;
	FTimerHandle EnemyTurnTimer;
	FTimerHandle TransitionTimer;
	/** Während einer Blende: verhindert doppeltes FinishBattle/Flucht. */
	bool bInTransition = false;
};
