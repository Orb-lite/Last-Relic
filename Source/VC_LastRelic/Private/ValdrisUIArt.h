#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

/**
 * Cargador de texturas oficiales de botones de Valdris Chronicles.
 * Resuelve primero /Game/LastRelic/UI/Buttons/<AssetName> y, si aun no se ha importado a .uasset,
 * decodifica directamente Content/LastRelic/UI/Buttons/<AssetName>.png en tiempo de ejecucion.
 */
struct FValdrisUIArt
{
	static UTexture2D* LoadButtonTexture(const FString& AssetName)
	{
		if (AssetName.IsEmpty())
		{
			return nullptr;
		}

		static TMap<FString, TWeakObjectPtr<UTexture2D>> CachedTextures;
		if (TWeakObjectPtr<UTexture2D>* Found = CachedTextures.Find(AssetName))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}

		const FString SoftObjectStr = FString::Printf(TEXT("/Game/LastRelic/UI/Buttons/%s.%s"), *AssetName, *AssetName);
		if (UTexture2D* AssetTex = LoadObject<UTexture2D>(nullptr, *SoftObjectStr))
		{
			CachedTextures.Add(AssetName, AssetTex);
			return AssetTex;
		}

		const FString PngPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("LastRelic/UI/Buttons"), AssetName + TEXT(".png"));
		TArray<uint8> FileData;
		if (!FPaths::FileExists(PngPath) || !FFileHelper::LoadFileToArray(FileData, *PngPath))
		{
			return nullptr;
		}

		IImageWrapperModule* ImageWrapperModule = FModuleManager::GetModulePtr<IImageWrapperModule>(FName("ImageWrapper"));
		if (!ImageWrapperModule)
		{
			ImageWrapperModule = &FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));
		}

		TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule->CreateImageWrapper(EImageFormat::PNG);
		if (!ImageWrapper.IsValid() || !ImageWrapper->SetCompressed(FileData.GetData(), FileData.Num()))
		{
			return nullptr;
		}

		TArray<uint8> RawBGRA;
		if (!ImageWrapper->GetRaw(ERGBFormat::BGRA, 8, RawBGRA))
		{
			return nullptr;
		}

		const int32 Width = ImageWrapper->GetWidth();
		const int32 Height = ImageWrapper->GetHeight();
		if (Width <= 0 || Height <= 0)
		{
			return nullptr;
		}

		UTexture2D* RuntimeTex = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
		if (!RuntimeTex || !RuntimeTex->PlatformData || RuntimeTex->PlatformData->Mips.Num() == 0)
		{
			return nullptr;
		}

		RuntimeTex->SRGB = true;
		RuntimeTex->Filter = TF_Bilinear;
		RuntimeTex->NeverStream = true;
		RuntimeTex->AddToRoot();

		void* MipData = RuntimeTex->PlatformData->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		if (MipData)
		{
			FMemory::Memcpy(MipData, RawBGRA.GetData(), RawBGRA.Num());
		}
		RuntimeTex->PlatformData->Mips[0].BulkData.Unlock();
		RuntimeTex->UpdateResource();

		CachedTextures.Add(AssetName, RuntimeTex);
		return RuntimeTex;
	}

	static FSlateBrush MakeBrush(
		const FString& AssetName,
		bool bUseNineSlice,
		float Margin,
		const FLinearColor& Tint,
		const FVector2D& FallbackSize = FVector2D(64.0f, 64.0f))
	{
		FSlateBrush Brush;
		if (UTexture2D* Tex = LoadButtonTexture(AssetName))
		{
			Brush.SetResourceObject(Tex);
			Brush.ImageSize = FVector2D(static_cast<float>(Tex->GetSizeX()), static_cast<float>(Tex->GetSizeY()));
		}
		else
		{
			Brush.ImageSize = FallbackSize;
		}
		Brush.DrawAs = bUseNineSlice ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
		Brush.Margin = bUseNineSlice ? FMargin(Margin) : FMargin(0.0f);
		Brush.TintColor = FSlateColor(Tint);
		return Brush;
	}

	static void ApplyButtonTextureStyle(
		UButton* Button,
		const FString& AssetName,
		bool bUseNineSlice = true,
		float Margin = 0.22f,
		const FLinearColor& NormalTint = FLinearColor(0.95f, 0.95f, 0.95f, 1.0f),
		const FLinearColor& HoverTint = FLinearColor(1.12f, 1.02f, 0.80f, 1.0f),
		const FLinearColor& PressedTint = FLinearColor(1.00f, 0.68f, 0.35f, 1.0f))
	{
		if (!Button)
		{
			return;
		}

		FButtonStyle Style = Button->WidgetStyle;
		Style.SetNormal(MakeBrush(AssetName, bUseNineSlice, Margin, NormalTint));
		Style.SetHovered(MakeBrush(AssetName, bUseNineSlice, Margin, HoverTint));
		Style.SetPressed(MakeBrush(AssetName, bUseNineSlice, Margin, PressedTint));
		Style.SetDisabled(MakeBrush(AssetName, bUseNineSlice, Margin, FLinearColor(0.45f, 0.45f, 0.45f, 0.70f)));
		Style.NormalPadding = FMargin(14.0f, 8.0f);
		Style.PressedPadding = FMargin(14.0f, 10.0f, 14.0f, 6.0f);
		Button->SetStyle(Style);
		Button->SetBackgroundColor(FLinearColor::White);
	}

	static void ApplyImageTexture(UImage* ImageWidget, const FString& AssetName, const FVector2D& Size = FVector2D(40.0f, 40.0f))
	{
		if (!ImageWidget)
		{
			return;
		}
		if (UTexture2D* Tex = LoadButtonTexture(AssetName))
		{
			ImageWidget->SetBrushFromTexture(Tex, false);
			ImageWidget->SetBrushSize(Size);
		}
	}
};
