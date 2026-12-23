
// Copyright (c) 2026 ASGC

#include "UI/DialogueUserWidget.h"
#include "Components/RichTextBlock.h"

FString UDialogueUserWidget::NormalizeHtmlTagName(const FString& RawTag)
{
	FString CleanTag = RawTag.TrimStartAndEnd().ToLower();
	

	// Standard HTML to UE5 Data Table Style Name mappings
	if (CleanTag == TEXT("b") || CleanTag == TEXT("strong")) return TEXT("Bold");
	if (CleanTag == TEXT("i") || CleanTag == TEXT("em"))     return TEXT("Italic");
	if (CleanTag == TEXT("u"))                               return TEXT("Underline");
	if (CleanTag == TEXT("center"))                          return TEXT(""); //center isn't supported by UMG RichTextBlock
	if (CleanTag == TEXT("s") || CleanTag == TEXT("strike")) return TEXT("Strikethrough");

	// Fallback: Capitalize first letter for any custom tag
	if (CleanTag.Len() > 0)
	{
		CleanTag[0] = FChar::ToUpper(CleanTag[0]);
	}
	return CleanTag;
}

FString UDialogueUserWidget::BuildCombinedTagName(const TArray<FString>& ActiveTags)
{
	if (ActiveTags.Num() == 0)
	{
		return FString();
	}

	// Sort alphabetically so <b><i> and <i><b> both produce "Bold_Italic"
	TArray<FString> SortedTags = ActiveTags;
	SortedTags.Sort();

	return FString::Join(SortedTags, TEXT("_"));
}

FDialogueLineRichTextData UDialogueUserWidget::ConvertInkHtmlToUnrealRichText(const FString& InHtmlText)
{

	const auto& SpeakerVarRef = Story->GetVariable(TEXT("spk"));
	FString InputText = SpeakerVarRef.IsValid() && !SpeakerVarRef->ToString().IsEmpty() ? SpeakerVarRef->ToString() + " : " + InHtmlText : InHtmlText;
	
	FString Result;
	Result.Reserve(InputText.Len() * 1.5f);
	
	FString TextWithoutTags;
	Result.Reserve(InputText.Len() * 1.5f);

	TArray<FString> TagStack;
	TArray<FTagContentElement> TagContentList;
	FString PendingText;
	bool bHasOpenUnrealTag = false;

	auto FlushPendingText = [&]()
	{
		if (PendingText.IsEmpty())
		{
			return;
		}

		if (TagStack.Num() > 0)
		{
			FString CombinedTag = BuildCombinedTagName(TagStack);
			TagContentList.Add({CombinedTag, PendingText});
			TextWithoutTags += PendingText;
			Result += FString::Printf(TEXT("<%s>%s</>"), *CombinedTag, *PendingText);
		}
		else
		{
			TagContentList.Add({"", PendingText});
			TextWithoutTags += PendingText;
			Result += PendingText;
		}

		PendingText.Empty();
	};

	int32 i = 0;
	const int32 Len = InputText.Len();

	while (i < Len)
	{
		if (InputText[i] == TEXT('<'))
		{
			int32 CloseBracketIndex = InputText.Find(TEXT(">"), ESearchCase::CaseSensitive, ESearchDir::FromStart, i);

			// If there's a stray '<' with no closing '>', treat it as normal text
			if (CloseBracketIndex == INDEX_NONE)
			{
				PendingText.AppendChar(InputText[i]);
				i++;
				continue;
			}

			// Flush any accumulated text under the current tag state before changing the stack
			FlushPendingText();

			FString TagContent = InputText.Mid(i + 1, CloseBracketIndex - i - 1).TrimStartAndEnd();

			if (TagContent.StartsWith(TEXT("/")))
			{
				// Closing tag (e.g., </u> or </center>)
				FString ClosingTagName = NormalizeHtmlTagName(TagContent.RightChop(1));

				// Remove the most recent matching tag from the stack
				for (int32 StackIdx = TagStack.Num() - 1; StackIdx >= 0; --StackIdx)
				{
					if (TagStack[StackIdx] == ClosingTagName)
					{
						TagStack.RemoveAt(StackIdx);
						break;
					}
				}
			}
			else if (!TagContent.EndsWith(TEXT("/"))) // Ignore self-closing tags like <br/>
			{
				// Opening tag (e.g., <u> or <center>)
				FString OpeningTagName = NormalizeHtmlTagName(TagContent);
				if (!OpeningTagName.IsEmpty())
				{
					TagStack.Add(OpeningTagName);
				}
			}

			i = CloseBracketIndex + 1;
		}
		else
		{
			PendingText.AppendChar(InputText[i]);
			i++;
		}
	}

	// Flush any remaining text after the last tag
	FlushPendingText();

	return FDialogueLineRichTextData{ TagContentList, Result, TextWithoutTags };
}

void UDialogueUserWidget::HandleDialogueTypeWriterEffect(const FString& InHtmlText, URichTextBlock* TextContainer, float DialogueSpeed)
{
	//Clear Data
	DialogueRichTextBlock = TextContainer;
	TextContainer->SetText(FText());
	float TypeWriterSingleLetterDelayDuration = DialogueSpeed;
	
	DialogueLineData = ConvertInkHtmlToUnrealRichText(InHtmlText);
	if (!DialogueLineData.Result.IsEmpty()) { TypeWriterSingleLetterDelayDuration = DialogueSpeed / DialogueLineData.Result.Len(); }
	//FTimerHandle TextLineTimerHandle;
	//bool bLineTimerIsRunning = true;
	
	//bool bSectionTimerIsRunning = true;
	
	x = 0;
	y = 1;
	StableText = "";
	GetWorld()->GetTimerManager().ClearTimer(TextSectionTimerHandle);
	GetWorld()->GetTimerManager().SetTimer(TextSectionTimerHandle, this, &UDialogueUserWidget::TypeWriteText, TypeWriterSingleLetterDelayDuration, true);
			

}
void UDialogueUserWidget::TypeWriteText()
{
	if ( (x == DialogueLineData.TagContentArray.Num()) || DialogueLineData.TagContentArray.IsEmpty())
	{
		GetWorld()->GetTimerManager().ClearTimer(TextSectionTimerHandle);
		OnDialogueLineCompleted();
	}
	else if (!DialogueLineData.TagContentArray.IsEmpty())
	{
		const auto TagElement = DialogueLineData.TagContentArray[x];
		const auto& Tag = TagElement.Tag;
		const auto& TaggedText = TagElement.Content;
		
		if (y > TaggedText.Len())
		{
			y = 1;
			++x;
			StableText = DialogueRichTextBlock->GetText().ToString();;
			DialogueRichTextBlock->SetText(FText::FromString(StableText));
		}
		else
		{
			if (Tag.IsEmpty())
			{
				DialogueRichTextBlock->SetText(FText::FormatOrdered(INVTEXT("{0}{1}"), FText::FromString(StableText), FText::FromString(TaggedText.Left(y))));
			}
			else
			{
				DialogueRichTextBlock->SetText(FText::FormatOrdered(INVTEXT("{0}<{1}>{2}</>"), FText::FromString(StableText), FText::FromString(Tag), FText::FromString(TaggedText.Left(y))));
			}
			++y;
		}
	}
}

void UDialogueUserWidget::SkipTypeWriterEffect()
{
	GetWorld()->GetTimerManager().ClearTimer(TextSectionTimerHandle);
	DialogueRichTextBlock->SetText(FText::FromString(DialogueLineData.Result));
	OnDialogueLineCompleted();
}
