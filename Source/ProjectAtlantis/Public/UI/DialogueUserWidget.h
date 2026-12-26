// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inkpot/InkpotStory.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DialogueUserWidget.generated.h"

/**
 * 
 */

class URichTextBlock;

USTRUCT(BlueprintType)
struct FTagContentElement
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadWrite)
	FString Tag {};

	UPROPERTY(BlueprintReadWrite)
	FString Content {};
};

USTRUCT(BlueprintType)
struct FDialogueLineRichTextData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FTagContentElement> TagContentArray {};

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Result {};

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TextWithoutTags {};
};

UCLASS()
class PROJECTATLANTIS_API UDialogueUserWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:

private:
	// Maps raw HTML tag names to your UE5 Data Table row names
	FString NormalizeHtmlTagName(const FString& RawTag);

	// Joins active stack tags alphabetically (e.g., ["Underline", "Center"] -> "Center_Underline")
	FString BuildCombinedTagName(const TArray<FString>& ActiveTags);
protected:
	FTimerHandle TextSectionTimerHandle;
	int x = 0;
	int y = 1;
	FDialogueLineRichTextData DialogueLineData;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	URichTextBlock* DialogueRichTextBlock;
	
	UPROPERTY(BlueprintReadWrite)
	UInkpotStory* Story;

	UPROPERTY()
	FString StableText = "";
	
	UPROPERTY()
	FString SubStableText = "";
	
	UFUNCTION(BlueprintCallable, Category = "Dialogue|RichText")
	FDialogueLineRichTextData ConvertInkHtmlToUnrealRichText(const FString& InHtmlText);
	
	UFUNCTION(BlueprintCallable, Category = "Dialogue|RichText")
	void HandleDialogueTypeWriterEffect(const FString& InHtmlText, URichTextBlock* TextContainer, float DialogueSpeed);

	UFUNCTION(BlueprintCallable, Category = "Dialogue|RichText")
	void SkipTypeWriterEffect();

	UFUNCTION()
	void TypeWriteText();

	//UFUNCTION()
	//void UpdateChoicesView();

	UFUNCTION(BlueprintImplementableEvent)
	void OnDialogueLineCompleted();
	// Joins active stack tags alphabetically (e.g., ["Underline", "Center"] -> "Center_Underline")
};
