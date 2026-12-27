// Copyright Carter Wooton

#pragma once

#include "CoreMinimal.h"
#include "UI/ScareSpaceUserWidgetBase.h"
#include "NoteReaderWidget.generated.h"

/**
 * 
 */
UCLASS()
class SCARESPACE_API UNoteReaderWidget : public UScareSpaceUserWidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Display")
	FText DisplayText = FText();

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Display")
	TObjectPtr<UTexture2D> BackgroundTexture;
	
};
