#pragma once

#include "GameFramework/Character.h"
#include "DialogueNPC.generated.h"

class UNPCDialogueWidget;

USTRUCT(BlueprintType)
struct FNPCDialogueOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(DisplayName="选项文字"))
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(DisplayName="NPC 回复"))
	FText Reply;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(DisplayName="选项标识"))
	FName ActionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(DisplayName="选择后关闭对话"))
	bool bCloseDialogue = false;
};

UCLASS(Abstract, Blueprintable)
class DEMO_API ADialogueNPC : public ACharacter
{
	GENERATED_BODY()

public:
	ADialogueNPC();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Dialogue", meta=(DisplayName="NPC 名称"))
	FText SpeakerName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Dialogue", meta=(DisplayName="对话选项", TitleProperty="Label"))
	TArray<FNPCDialogueOption> DialogueOptions;

	UFUNCTION(BlueprintCallable, Category="Dialogue", meta=(DisplayName="Open NPC Dialogue"))
	void OpenNPCDialogue(AActor* Interactor, FText OpeningLine);

	UFUNCTION(BlueprintImplementableEvent, Category="Dialogue", meta=(DisplayName="On Dialogue Option Selected"))
	void OnDialogueOptionSelected(FName ActionId, APawn* Interactor);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<UNPCDialogueWidget> ActiveDialogue;
};
