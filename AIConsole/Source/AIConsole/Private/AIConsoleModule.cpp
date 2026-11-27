#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "HttpServerModule.h"
#include "IHttpRouter.h"
#include "HttpPath.h"
#include "HttpServerRequest.h"
#include "HttpServerResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Console.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "FGChatManager.h"
#include "FGInventoryComponent.h"
#include "Resources/FGItemDescriptor.h"
#include "Buildables/FGBuildable.h"
#include "Buildables/FGBuildableManufacturer.h"
#include "Buildables/FGBuildableBlueprintDesigner.h"
#include "Buildables/FGBuildableRailroadTrack.h"
#include "Buildables/FGBuildableRailroadSignal.h"
#include "Buildables/FGBuildableWidgetSign.h"
#include "FGIconDatabaseSubsystem.h"
#include "FGColorInterface.h"
#include "FGFactoryColoringTypes.h"
#include "FGRailroadTrackConnectionComponent.h"
#include "Buildables/FGBuildableTrainPlatform.h"
#include "Buildables/FGBuildableTrainPlatformCargo.h"
#include "Buildables/FGBuildableRailroadStation.h"
#include "FGRailroadSubsystem.h"
#include "FGTrain.h"
#include "FGRailroadVehicle.h"
#include "FGDismantleInterface.h"
#include "FGRailroadTimeTable.h"
#include "FGTrainStationIdentifier.h"
#include "Hologram/FGHologram.h"
#include "Hologram/FGTrainPlatformHologram.h"
#include "Hologram/FGRailroadVehicleHologram.h"
#include "FGConstructDisqualifier.h"
#include "FGRecipe.h"
#include "FGBlueprintSubsystem.h"
#include "FGFactoryBlueprintTypes.h"
#include "UObject/UObjectIterator.h"
#include "Buildables/FGBuildableSplitterSmart.h"
#include "Buildables/FGBuildableFactory.h"
#include "Buildables/FGBuildableDroneStation.h"
#include "Buildables/FGBuildablePriorityPowerSwitch.h"
#include "Buildables/FGBuildableCircuitSwitch.h"
#include "Buildables/FGBuildablePipeline.h"
#include "Buildables/FGBuildablePipeHyper.h"
#include "Buildables/FGBuildableConveyorLift.h"
#include "FGDroneStationInfo.h"
#include "FGPriorityPowerSwitchInfo.h"
#include "FGCircuitSubsystem.h"
#include "FGPowerCircuit.h"
#include "FGPipeConnectionComponent.h"
#include "FGFactoryConnectionComponent.h"
#include "FGRailroadSignalBlock.h"
#include "FGSaveSession.h"
#include "FGLocomotiveMovementComponent.h"
#include "Resources/FGWildCardDescriptor.h"
#include "Resources/FGAnyUndefinedDescriptor.h"
#include "Resources/FGNoneDescriptor.h"
#include "Resources/FGOverflowDescriptor.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "FGFoliageRemovalSubsystem.h"
#include "FGCentralStorageSubsystem.h"
#include "FGResourceSinkSubsystem.h"
#include "FGGamePhaseManager.h"
#include "FGGamePhase.h"
#include "FGSchematicManager.h"
#include "FGSchematic.h"
#include "FGTrainDockingRules.h"
#include "Buildables/FGBuildablePipelinePump.h"
#include "Buildables/FGBuildableDockingStation.h"
#include "WheeledVehicles/FGWheeledVehicle.h"
#include "Resources/FGResourceNodeBase.h"
#include "Resources/FGResourceNode.h"
#include "Hologram/FGResourceExtractorHologram.h"
#include "Buildables/FGBuildableGenerator.h"
#include "Buildables/FGBuildableGeneratorFuel.h"
#include "Buildables/FGBuildableGeneratorNuclear.h"
#include "Buildables/FGBuildableWire.h"
#include "Buildables/FGBuildableConveyorBase.h"
#include "FGConveyorChainActor.h"
#include "Buildables/FGBuildablePortalBase.h"
#include "Buildables/FGBuildablePortal.h"
#include "Buildables/FGBuildablePortalSatellite.h"
#include "Buildables/FGBuildableLightsControlPanel.h"
#include "Buildables/FGBuildableLightSource.h"
#include "Buildables/FGBuildableRadarTower.h"
#include "WheeledVehicles/FGVehicleAutopilotComponent.h"
#include "FGMapManager.h"
#include "FGMapMarker.h"
#include "FGTimeSubsystem.h"
#include "FGCharacterPlayer.h"
#include "FGInventoryComponentEquipment.h"
#include "FGResearchManager.h"
#include "FGResearchTree.h"
#include "FGHardDrive.h"
#include "FGPlayerController.h"
#include "FGDropPod.h"
#include "FGItemPickup.h"
#include "Creature/FGCreature.h"
#include "FGBuildableSubsystem.h"
#include "Buildables/FGBuildablePipeReservoir.h"
#include "FGPipeSubsystem.h"
#include "FGGameRulesSubsystem.h"
#include "FGHealthComponent.h"
#include "WheeledVehicles/FGWheeledVehicleIdentifier.h"
#include "WheeledVehicles/FGVehicleSubsystem.h"
#include "WheeledVehicles/FGVehiclePathNode.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "Containers/Ticker.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogAIConsole, Log, All);

static const FString BridgeBaseUrl = TEXT("http://127.0.0.1:8899");
static const uint32 LocalApiPort = 8897;

static UWorld* GetActiveGameWorld()
{
	if (GEngine && GEngine->GameViewport)
	{
		if (UWorld* W = GEngine->GameViewport->GetWorld())
		{
			return W;
		}
	}
	if (GEngine)
	{
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			if (Ctx.WorldType == EWorldType::Game && Ctx.World())
			{
				return Ctx.World();
			}
		}
	}
	return nullptr;
}

static FString SerializeJsonObj(const TSharedPtr<FJsonObject>& Obj)
{
	FString OutStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutStr);
	FJsonSerializer::Serialize(Obj.ToSharedRef(), Writer);
	return OutStr;
}

static void PrintToConsoleAndChat(UWorld* World, const FString& Text, bool bSendToChat = true)
{
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines, false);

	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->ViewportConsole)
	{
		for (const FString& Line : Lines)
		{
			GEngine->GameViewport->ViewportConsole->OutputText(FString::Printf(TEXT("[AGY] %s"), *Line));
		}
	}

	UE_LOG(LogAIConsole, Log, TEXT("%s"), *Text);

	if (bSendToChat)
	{
		UWorld* TargetWorld = World ? World : GetActiveGameWorld();
		if (TargetWorld)
		{
			if (AFGChatManager* ChatMgr = AFGChatManager::Get(TargetWorld))
			{
				int32 Sent = 0;
				for (const FString& Line : Lines)
				{
					FString Trimmed = Line.TrimStartAndEnd();
					if (Trimmed.IsEmpty()) continue;
					if (Sent >= 6)
					{
						FChatMessageStruct MoreMsg;
						MoreMsg.MessageText = FText::FromString(TEXT("... (open ~ console for full output)"));
						MoreMsg.MessageType = EFGChatMessageType::CMT_CustomMessage;
						MoreMsg.MessageSender = FText::FromString(TEXT("AI"));
						MoreMsg.MessageSenderColor = FLinearColor(0.25f, 0.85f, 1.0f, 1.0f);
						ChatMgr->AddChatMessageToReceived(MoreMsg);
						break;
					}
					FChatMessageStruct Msg;
					Msg.MessageText = FText::FromString(Trimmed);
					Msg.MessageType = EFGChatMessageType::CMT_CustomMessage;
					Msg.MessageSender = FText::FromString(TEXT("AI"));
					Msg.MessageSenderColor = FLinearColor(0.25f, 0.85f, 1.0f, 1.0f);
					ChatMgr->AddChatMessageToReceived(Msg);
					Sent++;
				}
			}
		}
	}
}

// ============================================================================
// EXACT / ALTERNATE RECIPE HELPER
// ============================================================================
struct FMfgInventoryAccess : public AFGBuildableManufacturer
{
	void ClearAllInventories()
	{
		ClearInputInventoryItems();
		ClearOutputInventoryItems();
	}
};

static TSubclassOf<UFGRecipe> FindMatchingRecipe(AFGBuildableManufacturer* Mfg, const FString& Query)
{
	if (!Mfg || Query.IsEmpty()) return nullptr;
	TArray<TSubclassOf<UFGRecipe>> Available;
	Mfg->GetAvailableRecipes(Available);

	const FString Q = Query.TrimStartAndEnd();
	TSubclassOf<UFGRecipe> SubMatch = nullptr;

	for (TSubclassOf<UFGRecipe> R : Available)
	{
		if (!R) continue;
		const FString ClassName = R->GetName();
		const FString DisplayName = UFGRecipe::GetRecipeName(R).ToString();

		if (ClassName.Equals(Q, ESearchCase::IgnoreCase) || DisplayName.Equals(Q, ESearchCase::IgnoreCase))
		{
			return R;
		}
		if (!SubMatch && (DisplayName.Contains(Q, ESearchCase::IgnoreCase) || ClassName.Contains(Q, ESearchCase::IgnoreCase)))
		{
			SubMatch = R;
		}
	}
	return SubMatch;
}

static int32 SetRecipeInRegion(UWorld* World, const FString& RecipeQuery, const FVector& CenterCm, float RadiusCm, float ZMinCm, float ZMaxCm, bool bUseZBounds, FString& OutMatchedName)
{
	if (!World) return 0;
	const float RadiusSq = RadiusCm * RadiusCm;
	int32 Updated = 0;

	for (TActorIterator<AFGBuildableManufacturer> It(World); It; ++It)
	{
		AFGBuildableManufacturer* Mfg = *It;
		if (!IsValid(Mfg)) continue;
		const FVector Loc = Mfg->GetActorLocation();
		if (bUseZBounds && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, CenterCm) > RadiusSq) continue;

		TSubclassOf<UFGRecipe> Match = FindMatchingRecipe(Mfg, RecipeQuery);
		if (Match)
		{
			static_cast<FMfgInventoryAccess*>(Mfg)->ClearAllInventories();
			Mfg->SetRecipe(Match);
			if (OutMatchedName.IsEmpty())
			{
				OutMatchedName = FString::Printf(TEXT("%s (%s)"), *UFGRecipe::GetRecipeName(Match).ToString(), *Match->GetName());
			}
			Updated++;
		}
	}
	return Updated;
}

// ============================================================================
// NATIVE SATISFACTORY BLUEPRINT (.sbp) HELPERS
// ============================================================================
static UFGBlueprintDescriptor* FindBlueprintDescriptorByNameSafe(UWorld* World, const FString& Name)
{
	if (!World || Name.IsEmpty()) return nullptr;
	AFGBlueprintSubsystem* Sub = AFGBlueprintSubsystem::Get(World);
	if (!Sub) return nullptr;

	Sub->RefreshBlueprintsAndDescriptors();
	TArray<UFGBlueprintDescriptor*> Descs;
	AFGBlueprintSubsystem::GetBlueprintDescriptors(Descs, World);

	const FString Q = Name.TrimStartAndEnd();
	UFGBlueprintDescriptor* SubMatch = nullptr;
	for (UFGBlueprintDescriptor* D : Descs)
	{
		if (!IsValid(D)) continue;
		const FString DName = D->GetBlueprintNameAsString();
		if (DName.Equals(Q, ESearchCase::IgnoreCase))
		{
			return D;
		}
		if (!SubMatch && DName.Contains(Q, ESearchCase::IgnoreCase))
		{
			SubMatch = D;
		}
	}
	return SubMatch;
}

static bool CreateBlueprintFromRegion(
	UWorld* World, const FString& Name, const FString& Description,
	const FVector& OriginCm, float YawDeg, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZBounds,
	const FIntVector& Dims, int32& OutCount, FString& OutError)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	AFGBlueprintSubsystem* Sub = AFGBlueprintSubsystem::Get(World);
	if (!Sub) { OutError = TEXT("AFGBlueprintSubsystem not found"); return false; }

	const FString CleanName = AFGBlueprintSubsystem::SanitizeBlueprintFileName(Name.TrimStartAndEnd());
	if (CleanName.IsEmpty()) { OutError = TEXT("invalid blueprint name"); return false; }

	const float RadiusSq = RadiusCm * RadiusCm;
	TArray<AFGBuildable*> Buildables;
	for (TActorIterator<AFGBuildable> It(World); It; ++It)
	{
		AFGBuildable* B = *It;
		if (!IsValid(B)) continue;
		if (B->IsA<AFGBuildableBlueprintDesigner>()) continue;
		const FVector Loc = B->GetActorLocation();
		if (bUseZBounds && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, OriginCm) > RadiusSq) continue;
		Buildables.Add(B);
	}

	OutCount = Buildables.Num();
	if (OutCount == 0)
	{
		OutError = TEXT("no buildables found in region");
		return false;
	}

	FBlueprintRecord Record;
	Record.BlueprintName = CleanName;
	Record.BlueprintDescription = Description;

	const FTransform OriginTransform(FRotator(0.0f, YawDeg, 0.0f), OriginCm);
	Sub->WriteBlueprintToArchive(Record, OriginTransform, Buildables, Dims);
	const bool bSaved = Sub->WriteBlueprintToDisk(Record);
	Sub->RefreshBlueprintsAndDescriptors();

	if (!bSaved)
	{
		OutError = TEXT("WriteBlueprintToDisk returned false");
		return false;
	}
	return true;
}

// ============================================================================
static bool PlaceBlueprintByName(
	UWorld* World, const FString& Name,
	const FVector& OriginCm, float YawDeg,
	int32& OutSpawned, FString& OutMatchedName, FString& OutError)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	AFGBlueprintSubsystem* Sub = AFGBlueprintSubsystem::Get(World);
	if (!Sub) { OutError = TEXT("AFGBlueprintSubsystem not found"); return false; }

	UFGBlueprintDescriptor* Desc = FindBlueprintDescriptorByNameSafe(World, Name);
	if (!Desc)
	{
		OutError = FString::Printf(TEXT("blueprint '%s' not found"), *Name);
		return false;
	}

	OutMatchedName = Desc->GetBlueprintNameAsString();
	APawn* InstigatorPawn = nullptr;
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		InstigatorPawn = PC->GetPawn();
	}

	TArray<AFGBuildable*> Spawned;
	const FTransform OriginTransform(FRotator(0.0f, YawDeg, 0.0f), OriginCm);
	Sub->LoadStoredBlueprint(Desc, OriginTransform, Spawned, false, nullptr, InstigatorPawn, nullptr);
	OutSpawned = Spawned.Num();
	return true;
}

// ============================================================================
// NATIVE TRAIN STATION + INTEGRATED TRACK + COUPLED TRAIN BUILDER
// ============================================================================
static TSubclassOf<UFGRecipe> FindRecipeClassByName(const FString& ExactClassName)
{
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Cls = *It;
		if (!Cls || !Cls->IsChildOf(UFGRecipe::StaticClass())) continue;
		if (Cls->GetName().Equals(ExactClassName, ESearchCase::IgnoreCase))
		{
			return Cls;
		}
	}
	return nullptr;
}

static AActor* ConstructHologramAt(
	UWorld* World, TSubclassOf<UFGRecipe> Recipe,
	const FHitResult& Hit, int32 ScrollRot,
	const FVector& DesiredForward, bool bAlignForward, bool bForceFlip180,
	TArray<AActor*>& OutChildren, FString& OutErr)
{
	if (!World || !Recipe) { OutErr = TEXT("null world or recipe"); return nullptr; }
	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;

	AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(Recipe, PC, Hit.ImpactPoint, Pawn);
	if (!Holo) { OutErr = FString::Printf(TEXT("SpawnHologramFromRecipe failed for %s"), *Recipe->GetName()); return nullptr; }

	auto ApplyPlacement = [&]()
	{
		Holo->PreHologramPlacement(Hit, true);
		if (!Holo->TrySnapToActor(Hit))
		{
			Holo->SetHologramLocationAndRotation(Hit);
		}
		Holo->PostHologramPlacement(Hit, true);
	};

	if (ScrollRot != 0)
	{
		Holo->SetScrollRotateValue(ScrollRot);
	}
	ApplyPlacement();

	const FVector PreFlipFwd = Holo->GetActorForwardVector();
	if (bForceFlip180)
	{
		// Rotate hologram 180 deg AFTER PostHologramPlacement so PostHologramPlacement can't reset it
		FRotator Rot = Holo->GetActorRotation();
		Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + 180.0f);
		Holo->SetActorRotation(Rot);
	}

	if (bAlignForward && !DesiredForward.IsNearlyZero())
	{
		// Check if hologram forward is opposite DesiredForward; if so, flip 180 deg via ScrollRotate!
		FVector CurFwd = Holo->GetActorForwardVector();
		CurFwd.Z = 0.0f;
		FVector WantFwd = DesiredForward;
		WantFwd.Z = 0.0f;
		if (FVector::DotProduct(CurFwd.GetSafeNormal(), WantFwd.GetSafeNormal()) < -0.1f)
		{
			Holo->ScrollRotate(1, 1);
			ApplyPlacement();
		}
	}

	// Safety guard for railroad vehicles: check non-cost disqualifiers before Construct() so FGVehicleHologram::Construct check(vehicle) can NEVER crash!
	if (Holo->IsA(AFGRailroadVehicleHologram::StaticClass()))
	{
		TArray<TSubclassOf<UFGConstructDisqualifier>> Disqs;
		Holo->GetConstructDisqualifiers(Disqs);
		TArray<FString> FatalDisqs;
		for (TSubclassOf<UFGConstructDisqualifier> D : Disqs)
		{
			if (!D) continue;
			const FString DN = D->GetName();
			if (DN.Contains(TEXT("Afford")) || DN.Contains(TEXT("SoftClearance")) || DN.Contains(TEXT("Initializing"))) continue;
			FatalDisqs.Add(DN);
		}
		if (FatalDisqs.Num() > 0)
		{
			OutErr = FString::Printf(TEXT("blocked by disqualifiers: %s"), *FString::Join(FatalDisqs, TEXT(", ")));
			Holo->Destroy();
			return nullptr;
		}
	}

	OutChildren.Reset();
	AActor* Built = Holo->Construct(OutChildren, FNetConstructionID());
	Holo->Destroy();
	if (!Built)
	{
		OutErr = FString::Printf(TEXT("Construct returned null for %s"), *Recipe->GetName());
	}
	else if (bForceFlip180 && FVector::DotProduct(Built->GetActorForwardVector(), PreFlipFwd) > 0.5f)
	{
		// Guarantee 180-deg flip on the constructed Freight Platform while leaving its child integrated track untouched!
		FRotator BRot = Built->GetActorRotation();
		BRot.Yaw = FRotator::NormalizeAxis(BRot.Yaw + 180.0f);
		Built->SetActorRotation(BRot);
	}
	return Built;
}

static bool BuildCompleteTrainStation(
	UWorld* World, const FVector& StationOriginCm, float YawDeg,
	int32 NumEngines, int32 NumCars, bool bFlipFreight, bool bSpawnTrains, bool bLoadMode, const FString& StationName,
	int32& OutPlatformsBuilt, int32& OutVehiclesBuilt,
	FString& OutStationForwardStr, FString& OutError)
{
	OutPlatformsBuilt = 0;
	OutVehiclesBuilt = 0;
	if (!World) { OutError = TEXT("no active game world"); return false; }

	TSubclassOf<UFGRecipe> RecTS   = FindRecipeClassByName(TEXT("Recipe_TrainStation_C"));
	TSubclassOf<UFGRecipe> RecEMP  = FindRecipeClassByName(TEXT("Recipe_TrainPlatformEmpty_C"));
	TSubclassOf<UFGRecipe> RecFP   = FindRecipeClassByName(TEXT("Recipe_TrainDockingStation_C"));
	TSubclassOf<UFGRecipe> RecLoco = FindRecipeClassByName(TEXT("Recipe_Locomotive_C"));
	TSubclassOf<UFGRecipe> RecCar  = FindRecipeClassByName(TEXT("Recipe_FreightWagon_C"));

	if (!RecTS || !RecEMP || !RecFP)
	{
		OutError = TEXT("Missing station/platform recipe classes");
		return false;
	}

	NumEngines = FMath::Max(1, NumEngines);
	NumCars    = FMath::Max(0, NumCars);
	const int32 TotalSlots = NumEngines + NumCars;

	// Trace down to hit the foundation/floor at StationOriginCm
	FHitResult FloorHit;
	FCollisionQueryParams Params;
	const FVector TraceStart = StationOriginCm + FVector(0.0f, 0.0f, 400.0f);
	const FVector TraceEnd   = StationOriginCm - FVector(0.0f, 0.0f, 400.0f);
	if (!World->LineTraceSingleByChannel(FloorHit, TraceStart, TraceEnd, ECC_Visibility, Params))
	{
		FloorHit.bBlockingHit = true;
		FloorHit.Location = StationOriginCm;
		FloorHit.ImpactPoint = StationOriginCm;
		FloorHit.ImpactNormal = FVector::UpVector;
	}
	else
	{
		FloorHit.Location = StationOriginCm;
		FloorHit.ImpactPoint = StationOriginCm;
	}

	// Build Train Station (slot 0) with ScrollRotate = round(YawDeg + 180):
	// In Satisfactory, Build_TrainStation_C local -X is the station's FRONT (exit arrow, away from platforms)!
	// So rotating by YawDeg + 180 makes the station front face +TravelDir (YawDeg), away from the empty/freight platforms!
	const FVector WantFwd(FMath::Cos(FMath::DegreesToRadians(YawDeg)), FMath::Sin(FMath::DegreesToRadians(YawDeg)), 0.0f);
	TArray<AActor*> Children;
	FString Err;
	AActor* StationActor = ConstructHologramAt(World, RecTS, FloorHit, FMath::RoundToInt(YawDeg + 180.0f), WantFwd, false, false, Children, Err);
	if (!StationActor)
	{
		OutError = FString::Printf(TEXT("TrainStation failed: %s"), *Err);
		return false;
	}

	// Read the ACTUAL travel direction (-ActorForwardVector of the Train Station) and origin!
	// Platforms snap BEHIND the station along -ActualFwd at 1600cm (16m) intervals; engines face +ActualFwd to pull the load!
	const FVector ActualOrigin = StationActor->GetActorLocation();
	FVector ActualFwd = -StationActor->GetActorForwardVector();
	ActualFwd.Z = 0.0f;
	ActualFwd.Normalize();
	OutStationForwardStr = FString::Printf(TEXT("actorYaw=%.1f travelFwd=(%.2f,%.2f)"), StationActor->GetActorRotation().Yaw, ActualFwd.X, ActualFwd.Y);

	if (!StationName.IsEmpty())
	{
		if (AFGBuildableRailroadStation* RRStation = Cast<AFGBuildableRailroadStation>(StationActor))
		{
			if (AFGTrainStationIdentifier* Id = RRStation->GetStationIdentifier())
			{
				Id->SetStationName(FText::FromString(StationName));
			}
		}
	}

	TArray<AActor*> Platforms;
	TArray<AFGBuildableRailroadTrack*> Tracks;
	Platforms.Add(StationActor);

	auto FindTrackFor = [&](AActor* Plat, const TArray<AActor*>& Kids) -> AFGBuildableRailroadTrack*
	{
		for (AActor* K : Kids)
		{
			if (AFGBuildableRailroadTrack* T = Cast<AFGBuildableRailroadTrack>(K)) return T;
		}
		// Fallback: find nearest integrated track to Plat
		AFGBuildableRailroadTrack* Best = nullptr;
		float BestDistSq = 1000.0f * 1000.0f;
		const FVector PLoc = Plat->GetActorLocation();
		for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
		{
			const float D = FVector::DistSquared(It->GetActorLocation(), PLoc);
			if (D < BestDistSq) { BestDistSq = D; Best = *It; }
		}
		return Best;
	};
	Tracks.Add(FindTrackFor(StationActor, Children));
	OutPlatformsBuilt++;

	// Build slots 1 .. TotalSlots-1 BEHIND the station along -ActualFwd at 1600cm pitch!
	// Slot 1 .. NumEngines-1 = Empty Platform; Slot NumEngines .. TotalSlots-1 = Freight Platform
	for (int32 i = 1; i < TotalSlots; ++i)
	{
		const bool bIsFreight = (i >= NumEngines);
		TSubclassOf<UFGRecipe> SlotRec = bIsFreight ? RecFP : RecEMP;
		const FVector SlotLoc = ActualOrigin - ActualFwd * (1600.0f * static_cast<float>(i));

		// Hit the PREVIOUS platform so AFGTrainPlatformHologram::TrySnapToActor snaps directly onto its rear connection!
		FHitResult SnapHit;
		SnapHit.bBlockingHit = true;
		SnapHit.HitObjectHandle = FActorInstanceHandle(Platforms.Last());
		SnapHit.Location = SlotLoc;
		SnapHit.ImpactPoint = SlotLoc;
		SnapHit.ImpactNormal = FVector::UpVector;

		TArray<AActor*> SlotKids;
		AActor* Plat = ConstructHologramAt(World, SlotRec, SnapHit, 0, ActualFwd, false, false, SlotKids, Err);
		if (!Plat)
		{
			OutError = FString::Printf(TEXT("Platform slot %d failed: %s"), i, *Err);
			return false;
		}
		if (bIsFreight)
		{
			if (AFGBuildableTrainPlatformCargo* Cargo = Cast<AFGBuildableTrainPlatformCargo>(Plat))
			{
				Cargo->SetIsInLoadMode(bLoadMode);
			}
		}
		Platforms.Add(Plat);
		Tracks.Add(FindTrackFor(Plat, SlotKids));
		OutPlatformsBuilt++;
	}

	// If bFlipFreight is requested, flip all built Freight Platforms 180 deg AFTER all platforms have snapped
	// in-line (temporarily unlocking Static root mobility so Unreal applies the 180-deg rotation cleanly!).
	if (bFlipFreight)
	{
		for (int32 i = NumEngines; i < Platforms.Num(); ++i)
		{
			if (AActor* FP = Platforms[i])
			{
				USceneComponent* Root = FP->GetRootComponent();
				const EComponentMobility::Type OldMob = Root ? Root->Mobility.GetValue() : EComponentMobility::Static;
				if (Root) Root->SetMobility(EComponentMobility::Movable);
				FRotator BRot = FP->GetActorRotation();
				BRot.Yaw = FRotator::NormalizeAxis(BRot.Yaw + 180.0f);
				FP->SetActorRotation(BRot);
				if (Root) Root->SetMobility(OldMob);
			}
		}
	}

	// Now spawn the train vehicles (NumEngines Locomotives + NumCars Freight Cars) directly onto each platform's track!
	// Spawn front-to-back (slot 0 -> TotalSlots-1) so each vehicle snaps and couples onto the previous one!
	if (bSpawnTrains && RecLoco && RecCar)
	{
		AFGRailroadVehicle* PrevVeh = nullptr;
		for (int32 i = 0; i < TotalSlots; ++i)
		{
			AFGBuildableRailroadTrack* Trk = Tracks.IsValidIndex(i) ? Tracks[i] : nullptr;
			if (!Trk) continue;

			const bool bIsEngine = (i < NumEngines);
			TSubclassOf<UFGRecipe> VehRec = bIsEngine ? RecLoco : RecCar;
			// Anchor each subsequent car (GetLength() + 5cm) behind PrevVeh's actual snapped location so the hologram couples natively with zero overlap!
			const float StepCm = IsValid(PrevVeh) ? (FMath::Max(1600.0f, PrevVeh->GetLength()) + 5.0f) : 1600.0f;
			const FVector BaseLoc = IsValid(PrevVeh)
				? (PrevVeh->GetActorLocation() - ActualFwd * StepCm)
				: Platforms[i]->GetActorLocation();
			const FVector VehLoc = BaseLoc + FVector(0.0f, 0.0f, 50.0f);

			FHitResult TrackHit;
			TrackHit.bBlockingHit = true;
			TrackHit.HitObjectHandle = FActorInstanceHandle(Trk);
			TrackHit.Location = VehLoc;
			TrackHit.ImpactPoint = VehLoc;
			TrackHit.ImpactNormal = FVector::UpVector;

			TArray<AActor*> VehKids;
			FString VehErr;
			AActor* Veh = ConstructHologramAt(World, VehRec, TrackHit, 0, ActualFwd, bIsEngine, false, VehKids, VehErr);
			if (AFGRailroadVehicle* NewVeh = Cast<AFGRailroadVehicle>(Veh))
			{
				PrevVeh = NewVeh;
				OutVehiclesBuilt++;
			}
			else
			{
				UE_LOG(LogAIConsole, Warning, TEXT("Vehicle slot %d failed: %s"), i, *VehErr);
			}
		}
	}

	return true;
}

static bool SetTrainTimetableAndAutopilot(
	UWorld* World, const FVector& NearCm, float RadiusCm,
	const TArray<FString>& StopNames, bool bSelfDriving, const FString& TrainName,
	int32& OutStopsAdded, FString& OutError)
{
	OutStopsAdded = 0;
	if (!World) { OutError = TEXT("no active game world"); return false; }
	AFGRailroadSubsystem* RR = AFGRailroadSubsystem::Get(World);
	if (!RR) { OutError = TEXT("AFGRailroadSubsystem not found"); return false; }

	// Find nearest AFGRailroadVehicle -> its owning AFGTrain
	AFGTrain* TargetTrain = nullptr;
	float BestDistSq = RadiusCm * RadiusCm;
	for (TActorIterator<AFGRailroadVehicle> It(World); It; ++It)
	{
		AFGRailroadVehicle* V = *It;
		if (!IsValid(V)) continue;
		const float D = FVector::DistSquared(V->GetActorLocation(), NearCm);
		if (D < BestDistSq)
		{
			if (AFGTrain* T = V->GetTrain())
			{
				BestDistSq = D;
				TargetTrain = T;
			}
		}
	}
	if (!TargetTrain)
	{
		OutError = TEXT("no train found within radius");
		return false;
	}

	// Gather all station identifiers
	TArray<AFGTrainStationIdentifier*> AllStations;
	RR->GetAllTrainStations(AllStations);

	AFGRailroadTimeTable* TT = TargetTrain->GetTimeTable();
	if (!TT)
	{
		TT = TargetTrain->NewTimeTable();
	}
	if (!TT)
	{
		OutError = TEXT("failed to create timetable");
		return false;
	}

	// Clear any existing stops
	while (TT->GetNumStops() > 0)
	{
		TT->RemoveStop(0);
	}

	for (const FString& WantName : StopNames)
	{
		AFGTrainStationIdentifier* Found = nullptr;
		for (AFGTrainStationIdentifier* S : AllStations)
		{
			if (!IsValid(S)) continue;
			if (S->GetStationName().ToString().Equals(WantName, ESearchCase::IgnoreCase))
			{
				Found = S;
				break;
			}
		}
		if (!Found)
		{
			for (AFGTrainStationIdentifier* S : AllStations)
			{
				if (!IsValid(S)) continue;
				if (S->GetStationName().ToString().Contains(WantName, ESearchCase::IgnoreCase))
				{
					Found = S;
					break;
				}
			}
		}
		if (!Found)
		{
			OutError = FString::Printf(TEXT("station '%s' not found"), *WantName);
			return false;
		}
		FTimeTableStop Stop;
		Stop.Station = Found;
		if (TT->AddStop(OutStopsAdded, Stop))
		{
			OutStopsAdded++;
		}
	}

	if (!TrainName.IsEmpty())
	{
		TargetTrain->SetTrainName(FText::FromString(TrainName));
	}
	TargetTrain->SetSelfDrivingEnabled(bSelfDriving);
	return true;
}

static bool BuildBlockSignalOnTrack(UWorld* World, const FVector& NearCm, float YawDeg, FString& OutError, bool bPathSignal = false)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	const TCHAR* RecName = bPathSignal ? TEXT("Recipe_RailroadPathSignal_C") : TEXT("Recipe_RailroadBlockSignal_C");
	TSubclassOf<UFGRecipe> RecSig = FindRecipeClassByName(RecName);
	if (!RecSig) { OutError = FString::Printf(TEXT("%s not found"), RecName); return false; }

	// Find the nearest CONNECTED track joint within 25m whose connection normal strictly aligns with WantFwd!
	// At every joint between Track A and Track B, one connection normal points +WantFwd and the other -WantFwd;
	// snapping to the +WantFwd track guarantees the signal always guards travel along WantFwd on the right-hand side!
	const FVector WantFwd(FMath::Cos(FMath::DegreesToRadians(YawDeg)), FMath::Sin(FMath::DegreesToRadians(YawDeg)), 0.0f);

	AFGBuildableRailroadTrack* BestTrack = nullptr;
	UFGRailroadTrackConnectionComponent* BestConn = nullptr;
	float BestD2 = 2500.0f * 2500.0f;
	for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
	{
		AFGBuildableRailroadTrack* Trk = *It;
		if (!IsValid(Trk)) continue;
		for (int32 c = 0; c < 2; ++c)
		{
			UFGRailroadTrackConnectionComponent* Conn = Trk->GetConnection(c);
			if (!Conn || !Conn->IsConnected()) continue;
			FVector CN = Conn->GetConnectorNormal();
			CN.Z = 0.0f;
			if (FVector::DotProduct(CN.GetSafeNormal(), WantFwd) < 0.3f) continue;
			const float D2 = FVector::DistSquared(Conn->GetConnectorLocation(), NearCm);
			if (D2 < BestD2)
			{
				BestD2 = D2;
				BestTrack = Trk;
				BestConn = Conn;
			}
		}
	}
	if (!BestTrack || !BestConn)
	{
		OutError = TEXT("no connected railroad track joint found within 25m");
		return false;
	}

	const FVector JointLoc = BestConn->GetConnectorLocation();
	FHitResult Hit;
	Hit.bBlockingHit = true;
	Hit.HitObjectHandle = FActorInstanceHandle(BestTrack);
	Hit.Location = JointLoc;
	Hit.ImpactPoint = JointLoc;
	Hit.ImpactNormal = FVector::UpVector;

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(RecSig, PC, JointLoc, Pawn);
	if (!Holo) { OutError = TEXT("SpawnHologramFromRecipe failed for Block Signal"); return false; }

	auto SnapSignal = [&]()
	{
		Holo->PreHologramPlacement(Hit, true);
		if (!Holo->TrySnapToActor(Hit)) { Holo->SetHologramLocationAndRotation(Hit); }
		Holo->PostHologramPlacement(Hit, true);
	};

	SnapSignal();

	// Ensure signal forward direction aligns with WantFwd (flip via ScrollRotate if facing opposite!)
	// Note: Build_RailroadBlockSignal_C actor origin is at JointLoc, so check GetActorForwardVector(), NOT location offset!
	FVector CurFwd = Holo->GetActorForwardVector();
	CurFwd.Z = 0.0f;
	if (!CurFwd.IsNearlyZero() && FVector::DotProduct(CurFwd.GetSafeNormal(), WantFwd) < 0.0f)
	{
		Holo->ScrollRotate(1, 1);
		SnapSignal();
	}

	TArray<AActor*> Kids;
	AActor* Built = Holo->Construct(Kids, FNetConstructionID());
	Holo->Destroy();
	if (!Built)
	{
		OutError = TEXT("Block Signal Construct returned null");
		return false;
	}
	return true;
}

static bool BuildCurvedRailroadTrack(
	UWorld* World, const FVector& FromCm, const FVector& ToCm,
	float StartYawDeg, float EndYawDeg, bool bUseStartYaw, bool bUseEndYaw,
	FString& OutError)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	TSubclassOf<UFGRecipe> RecTrack = FindRecipeClassByName(TEXT("Recipe_RailroadTrack_C"));
	if (!RecTrack) { OutError = TEXT("Recipe_RailroadTrack_C not found"); return false; }

	auto MakeTrackHit = [&](const FVector& PosCm, bool& bOutSnappedTrack) -> FHitResult
	{
		// Prefer snapping to an UNCONNECTED existing track end within 6m (falling back to connected if needed)
		AFGBuildableRailroadTrack* BestOpenTrack = nullptr;
		FVector BestOpenPt = PosCm;
		float BestOpenD2 = 600.0f * 600.0f;

		AFGBuildableRailroadTrack* BestAnyTrack = nullptr;
		FVector BestAnyPt = PosCm;
		float BestAnyD2 = 600.0f * 600.0f;

		for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
		{
			AFGBuildableRailroadTrack* Trk = *It;
			if (!IsValid(Trk)) continue;
			for (int32 c = 0; c < 2; ++c)
			{
				if (UFGRailroadTrackConnectionComponent* Conn = Trk->GetConnection(c))
				{
					const float D2 = FVector::DistSquared(Conn->GetConnectorLocation(), PosCm);
					if (!Conn->IsConnected() && D2 < BestOpenD2)
					{
						BestOpenD2 = D2; BestOpenTrack = Trk; BestOpenPt = Conn->GetConnectorLocation();
					}
					if (D2 < BestAnyD2)
					{
						BestAnyD2 = D2; BestAnyTrack = Trk; BestAnyPt = Conn->GetConnectorLocation();
					}
				}
			}
		}

		AFGBuildableRailroadTrack* BestTrack = BestOpenTrack ? BestOpenTrack : BestAnyTrack;
		const FVector BestPt = BestOpenTrack ? BestOpenPt : BestAnyPt;

		FHitResult Hit;
		if (BestTrack)
		{
			bOutSnappedTrack = true;
			Hit.bBlockingHit = true;
			Hit.HitObjectHandle = FActorInstanceHandle(BestTrack);
			Hit.Location = BestPt;
			Hit.ImpactPoint = BestPt;
			Hit.ImpactNormal = FVector::UpVector;
			return Hit;
		}
		bOutSnappedTrack = false;
		FCollisionQueryParams Params;
		if (World->LineTraceSingleByChannel(Hit, PosCm + FVector(0, 0, 400), PosCm - FVector(0, 0, 400), ECC_Visibility, Params))
		{
			Hit.Location = PosCm;
			Hit.ImpactPoint = PosCm;
			return Hit;
		}
		Hit.bBlockingHit = true;
		Hit.Location = PosCm;
		Hit.ImpactPoint = PosCm;
		Hit.ImpactNormal = FVector::UpVector;
		return Hit;
	};

	auto ApplyStep = [](AFGHologram* Holo, const FHitResult& Hit)
	{
		Holo->PreHologramPlacement(Hit, true);
		if (!Holo->TrySnapToActor(Hit)) { Holo->SetHologramLocationAndRotation(Hit); }
		Holo->PostHologramPlacement(Hit, true);
	};

	// Self-calibrating yaw alignment for free-standing track ends:
	// Measures BaseYaw at ScrollRotate=0, computes exact DeltaDeg, and verifies alignment with WantFwd!
	auto AlignFreeEndYaw = [&](AFGHologram* Holo, const FHitResult& Hit, float WantYawDeg)
	{
		const FVector WantFwd(FMath::Cos(FMath::DegreesToRadians(WantYawDeg)), FMath::Sin(FMath::DegreesToRadians(WantYawDeg)), 0.0f);
		Holo->SetScrollRotateValue(0);
		ApplyStep(Holo, Hit);
		FVector BaseFwd = Holo->GetActorForwardVector();
		BaseFwd.Z = 0.0f;
		if (BaseFwd.IsNearlyZero()) return;
		const float BaseYaw = FMath::RadiansToDegrees(FMath::Atan2(BaseFwd.Y, BaseFwd.X));
		const float DeltaDeg = FMath::FindDeltaAngleDegrees(BaseYaw, WantYawDeg);

		// Try direct degrees first (strict 0.9995 = < 1.8 deg tolerance so 5-deg grid offsets don't pass early!)
		Holo->SetScrollRotateValue(FMath::RoundToInt(DeltaDeg));
		ApplyStep(Holo, Hit);
		FVector CurFwd = Holo->GetActorForwardVector();
		CurFwd.Z = 0.0f;
		if (FVector::DotProduct(CurFwd.GetSafeNormal(), WantFwd) >= 0.9995f) return;

		// Fallback: try negative delta or stepped clicks (in case ScrollRotate is indexed by GetRotationStep)
		const int32 StepDeg = FMath::Max(1, Holo->GetRotationStep());
		const int32 Candidates[] = {
			FMath::RoundToInt(-DeltaDeg),
			FMath::RoundToInt(DeltaDeg / static_cast<float>(StepDeg)),
			FMath::RoundToInt(-DeltaDeg / static_cast<float>(StepDeg))
		};
		float BestDot = FVector::DotProduct(CurFwd.GetSafeNormal(), WantFwd);
		int32 BestVal = FMath::RoundToInt(DeltaDeg);
		for (int32 Val : Candidates)
		{
			Holo->SetScrollRotateValue(Val);
			ApplyStep(Holo, Hit);
			FVector F = Holo->GetActorForwardVector();
			F.Z = 0.0f;
			const float D = FVector::DotProduct(F.GetSafeNormal(), WantFwd);
			if (D > BestDot) { BestDot = D; BestVal = Val; }
		}
		Holo->SetScrollRotateValue(BestVal);
		ApplyStep(Holo, Hit);
	};

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	bool bSnap1 = false, bSnap2 = false;
	const FHitResult Hit1 = MakeTrackHit(FromCm, bSnap1);
	const FHitResult Hit2 = MakeTrackHit(ToCm, bSnap2);

	AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(RecTrack, PC, Hit1.ImpactPoint, Pawn);
	if (!Holo) { OutError = TEXT("SpawnHologramFromRecipe failed for RailroadTrack"); return false; }

	// Step 1: anchor start point (snaps to existing track tangent automatically; if free-standing & yaw given, calibrate!)
	if (!bSnap1 && bUseStartYaw)
	{
		AlignFreeEndYaw(Holo, Hit1, StartYawDeg);
	}
	else
	{
		ApplyStep(Holo, Hit1);
	}
	Holo->DoMultiStepPlacement(false);

	// Step 2: anchor end point (AFGRailroadTrackHologram::AutoRouteSpline computes exact smooth Bezier curve!)
	if (!bSnap2 && bUseEndYaw)
	{
		// On Step 2, Holo->GetActorForwardVector() stays fixed to Step 1's start tangent,
		// so compute the exact relative yaw delta from the chord direction directly (prevents 90-deg sideways twists!).
		const FVector Chord = ToCm - FromCm;
		const float ChordYaw = FMath::RadiansToDegrees(FMath::Atan2(Chord.Y, Chord.X));
		const float RelDelta = FMath::FindDeltaAngleDegrees(ChordYaw, EndYawDeg);
		Holo->SetScrollRotateValue(FMath::RoundToInt(RelDelta));
		ApplyStep(Holo, Hit2);
	}
	else
	{
		ApplyStep(Holo, Hit2);
	}

	TArray<AActor*> Kids;
	AActor* Built = Holo->Construct(Kids, FNetConstructionID());
	Holo->Destroy();
	if (!Built)
	{
		OutError = TEXT("RailroadTrack Construct returned null (check length <= 100m & turn radius >= 17m)");
		return false;
	}
	return true;
}

// Builds a dead-straight railroad track from FromCm to ToCm, auto-splitting runs > 90m into equal segments.
static bool BuildStraightRailroadTrack(UWorld* World, const FVector& FromCm, const FVector& ToCm, int32& OutSegments, FString& OutError)
{
	OutSegments = 0;
	const FVector Delta = ToCm - FromCm;
	const float DistCm = Delta.Size2D();
	if (DistCm < 1200.0f) { OutError = TEXT("straight track shorter than 12m minimum"); return false; }
	const float YawDeg = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
	const int32 NumSegs = FMath::Max(1, FMath::CeilToInt(DistCm / 9000.0f));
	for (int32 i = 0; i < NumSegs; ++i)
	{
		const FVector P0 = FMath::Lerp(FromCm, ToCm, static_cast<float>(i) / static_cast<float>(NumSegs));
		const FVector P1 = FMath::Lerp(FromCm, ToCm, static_cast<float>(i + 1) / static_cast<float>(NumSegs));
		if (!BuildCurvedRailroadTrack(World, P0, P1, YawDeg, YawDeg, true, false, OutError))
		{
			return false;
		}
		OutSegments++;
	}
	return true;
}

// Builds a clean, symmetrical U-turn turnaround between two parallel track ends (FromCm exiting along ExitYawDeg,
// ToCm entering along ExitYawDeg + 180):
// 1) Builds the dead-straight perpendicular spine FIRST (splitting into <= 80m segments if wide enough),
// 2) Extends any recessed parallel end straight to the corner tangent point,
// 3) Snaps both exact 90-degree Bezier corner arcs between the parallel tracks and the perpendicular spine,
// 4) Optionally places a right-hand Block Signal at the spine midpoint!
static bool BuildTrackTurnaround(
	UWorld* World, const FVector& FromCm, const FVector& ToCm,
	float ExitYawDeg, float RadiusCm, bool bAddMidSignal,
	int32& OutSegments, bool& bOutMidSignalPlaced, FString& OutError)
{
	OutSegments = 0;
	bOutMidSignalPlaced = false;
	const float R = FMath::Max(2000.0f, RadiusCm);
	const FVector Fwd(FMath::Cos(FMath::DegreesToRadians(ExitYawDeg)), FMath::Sin(FMath::DegreesToRadians(ExitYawDeg)), 0.0f);
	const FVector Delta = ToCm - FromCm;
	const float FwdProj = FVector::DotProduct(Delta, Fwd);
	FVector LatVec = Delta - Fwd * FwdProj;
	LatVec.Z = 0.0f;
	const float LatDist = LatVec.Size();
	if (LatDist < 2.0f * R - 1.0f)
	{
		OutError = FString::Printf(TEXT("lateral separation %.1fm is smaller than 2*radius (%.1fm)"), LatDist / 100.0f, (2.0f * R) / 100.0f);
		return false;
	}
	const FVector SideDir = LatVec.GetSafeNormal();
	const float SideYawDeg = FMath::RadiansToDegrees(FMath::Atan2(SideDir.Y, SideDir.X));

	// Corner tangent line along Fwd: at least max(0, FwdProj) ahead of FromCm so neither end has to go backwards
	const float CornerBaseFwd = FMath::Max(0.0f, FwdProj);
	const FVector FromCornerStart = FromCm + Fwd * CornerBaseFwd;
	const FVector ToCornerEnd = ToCm + Fwd * (CornerBaseFwd - FwdProj);

	// 1) Extend whichever parallel end is recessed (if >= 12m)
	if (CornerBaseFwd >= 1200.0f)
	{
		int32 Segs = 0;
		if (!BuildStraightRailroadTrack(World, FromCm, FromCornerStart, Segs, OutError)) return false;
		OutSegments += Segs;
	}
	if ((CornerBaseFwd - FwdProj) >= 1200.0f)
	{
		int32 Segs = 0;
		if (!BuildStraightRailroadTrack(World, ToCornerEnd, ToCm, Segs, OutError)) return false;
		OutSegments += Segs;
	}

	// 2) Build the dead-straight perpendicular spine FIRST (if LatDist > 2*R + 12m)
	const FVector SpineStart = FromCornerStart + Fwd * R + SideDir * R;
	const FVector SpineEnd = ToCornerEnd + Fwd * R - SideDir * R;
	const float SpineLen = FVector::Dist2D(SpineStart, SpineEnd);
	FVector MidJointCm = (SpineStart + SpineEnd) * 0.5f;
	bool bHasMidJoint = false;

	if (SpineLen >= 1200.0f)
	{
		// Split into >= 2 segments if adding a midpoint signal and SpineLen >= 24m, or if SpineLen > 80m
		int32 NumSpineSegs = FMath::Max(1, FMath::CeilToInt(SpineLen / 8000.0f));
		if (bAddMidSignal && NumSpineSegs == 1 && SpineLen >= 2400.0f)
		{
			NumSpineSegs = 2;
		}
		for (int32 i = 0; i < NumSpineSegs; ++i)
		{
			const FVector P0 = FMath::Lerp(SpineStart, SpineEnd, static_cast<float>(i) / static_cast<float>(NumSpineSegs));
			const FVector P1 = FMath::Lerp(SpineStart, SpineEnd, static_cast<float>(i + 1) / static_cast<float>(NumSpineSegs));
			if (!BuildCurvedRailroadTrack(World, P0, P1, SideYawDeg, SideYawDeg, true, false, OutError)) return false;
			OutSegments++;
		}
		if (NumSpineSegs >= 2)
		{
			bHasMidJoint = true;
			MidJointCm = FMath::Lerp(SpineStart, SpineEnd, static_cast<float>(NumSpineSegs / 2) / static_cast<float>(NumSpineSegs));
		}

		// 3) Snap BOTH exact 90-degree Bezier corner arcs between parallel tracks and the perpendicular spine!
		if (!BuildCurvedRailroadTrack(World, FromCornerStart, SpineStart, 0.0f, 0.0f, false, false, OutError)) return false;
		OutSegments++;
		if (!BuildCurvedRailroadTrack(World, SpineEnd, ToCornerEnd, 0.0f, 0.0f, false, false, OutError)) return false;
		OutSegments++;
	}
	else
	{
		// Pure semicircle (LatDist == 2*R): single midpoint at apex
		const FVector Apex = FromCornerStart + Fwd * R + SideDir * (LatDist * 0.5f);
		if (!BuildCurvedRailroadTrack(World, FromCornerStart, Apex, 0.0f, SideYawDeg, false, true, OutError)) return false;
		OutSegments++;
		if (!BuildCurvedRailroadTrack(World, Apex, ToCornerEnd, 0.0f, 0.0f, false, false, OutError)) return false;
		OutSegments++;
		bHasMidJoint = true;
		MidJointCm = Apex;
	}

	// 4) Optional midpoint Block Signal
	if (bAddMidSignal && bHasMidJoint)
	{
		FString SigErr;
		bOutMidSignalPlaced = BuildBlockSignalOnTrack(World, MidJointCm, SideYawDeg, SigErr);
	}
	return true;
}

template <typename RetType>
static bool CallNoArgUFn(UObject* Obj, const TCHAR* FnName, RetType& OutVal)
{
	if (!IsValid(Obj)) return false;
	UFunction* Fn = Obj->FindFunction(FName(FnName));
	if (!Fn) return false;
	struct FRetParams { RetType ReturnValue; };
	FRetParams Params{};
	Obj->ProcessEvent(Fn, &Params);
	OutVal = Params.ReturnValue;
	return true;
}

static TSharedPtr<FJsonObject> BuildRailStatusJson(UWorld* World, const FVector& CenterCm, float RadiusCm, bool bFilterRadius)
{
	TSharedPtr<FJsonObject> Root = MakeShareable(new FJsonObject());
	if (!World)
	{
		Root->SetStringField(TEXT("error"), TEXT("no active game world"));
		return Root;
	}

	const float R2 = RadiusCm * RadiusCm;
	auto InRange = [&](const FVector& Loc) -> bool
	{
		return !bFilterRadius || FVector::DistSquared(Loc, CenterCm) <= R2;
	};

	// 1) Trains
	TArray<TSharedPtr<FJsonValue>> TrainsArr;
	if (AFGRailroadSubsystem* RailSub = AFGRailroadSubsystem::Get(World))
	{
		TArray<AFGTrain*> AllTrains;
		RailSub->GetAllTrains(AllTrains);
		for (AFGTrain* Tr : AllTrains)
		{
			if (!IsValid(Tr)) continue;
			AFGRailroadVehicle* FirstVeh = Tr->GetFirstVehicle();
			const FVector Loc = IsValid(FirstVeh) ? FirstVeh->GetActorLocation() : Tr->GetActorLocation();
			if (!InRange(Loc)) continue;

			FText NameTxt;
			CallNoArgUFn<FText>(Tr, TEXT("GetTrainName"), NameTxt);
			bool bDerailed = false;
			CallNoArgUFn<bool>(Tr, TEXT("IsDerailed"), bDerailed);
			ESelfDrivingLocomotiveError SdErr = ESelfDrivingLocomotiveError::SDLE_NoError;
			CallNoArgUFn<ESelfDrivingLocomotiveError>(Tr, TEXT("GetSelfDrivingError"), SdErr);
			ETrainStatus TrStatus = ETrainStatus::TS_Parked;
			CallNoArgUFn<ETrainStatus>(Tr, TEXT("GetTrainStatus"), TrStatus);
			ETrainDockingState DockSt = ETrainDockingState::TDS_None;
			CallNoArgUFn<ETrainDockingState>(Tr, TEXT("GetDockingState"), DockSt);

			TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
			Obj->SetStringField(TEXT("name"), NameTxt.ToString());
			Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
			Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
			Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
			Obj->SetBoolField(TEXT("isDerailed"), bDerailed);
			Obj->SetBoolField(TEXT("selfDriving"), Tr->IsSelfDrivingEnabled());
			Obj->SetStringField(TEXT("selfDrivingError"), StaticEnum<ESelfDrivingLocomotiveError>()->GetNameStringByValue(static_cast<int64>(SdErr)));
			Obj->SetStringField(TEXT("trainStatus"), StaticEnum<ETrainStatus>()->GetNameStringByValue(static_cast<int64>(TrStatus)));
			Obj->SetStringField(TEXT("dockingState"), StaticEnum<ETrainDockingState>()->GetNameStringByValue(static_cast<int64>(DockSt)));
			Obj->SetBoolField(TEXT("hasTimeTable"), Tr->HasTimeTable());
			Obj->SetNumberField(TEXT("vehicleCount"), Tr->mConsistData.Vehicles.Num());

			TArray<TSharedPtr<FJsonValue>> StopsArr;
			if (AFGRailroadTimeTable* TT = Tr->GetTimeTable())
			{
				TArray<FTimeTableStop> Stops;
				TT->GetStops(Stops);
				for (const FTimeTableStop& St : Stops)
				{
					if (IsValid(St.Station))
					{
						StopsArr.Add(MakeShareable(new FJsonValueString(St.Station->GetStationName().ToString())));
					}
				}
			}
			Obj->SetArrayField(TEXT("stops"), StopsArr);
			TrainsArr.Add(MakeShareable(new FJsonValueObject(Obj)));
		}
	}
	Root->SetArrayField(TEXT("trains"), TrainsArr);

	// 2) Signals
	TArray<TSharedPtr<FJsonValue>> SignalsArr;
	for (TActorIterator<AFGBuildableRailroadSignal> It(World); It; ++It)
	{
		AFGBuildableRailroadSignal* Sig = *It;
		if (!IsValid(Sig)) continue;
		const FVector Loc = Sig->GetActorLocation();
		if (!InRange(Loc)) continue;

		ERailroadSignalAspect Aspect = ERailroadSignalAspect::RSA_None;
		CallNoArgUFn<ERailroadSignalAspect>(Sig, TEXT("GetAspect"), Aspect);
		ERailroadBlockValidation Valid = ERailroadBlockValidation::RBV_Unvalidated;
		CallNoArgUFn<ERailroadBlockValidation>(Sig, TEXT("GetBlockValidation"), Valid);
		const FVector Fwd = Sig->GetActorForwardVector();

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetNumberField(TEXT("yaw"), FMath::RadiansToDegrees(FMath::Atan2(Fwd.Y, Fwd.X)));
		Obj->SetStringField(TEXT("aspect"), StaticEnum<ERailroadSignalAspect>()->GetNameStringByValue(static_cast<int64>(Aspect)));
		Obj->SetStringField(TEXT("blockValidation"), StaticEnum<ERailroadBlockValidation>()->GetNameStringByValue(static_cast<int64>(Valid)));
		SignalsArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Root->SetArrayField(TEXT("signals"), SignalsArr);

	// 3) Unconnected track ends in range
	TArray<TSharedPtr<FJsonValue>> OpenEndsArr;
	for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
	{
		AFGBuildableRailroadTrack* Trk = *It;
		if (!IsValid(Trk)) continue;
		for (int32 c = 0; c < 2; ++c)
		{
			UFGRailroadTrackConnectionComponent* Conn = Trk->GetConnection(c);
			if (!Conn || Conn->IsConnected()) continue;
			const FVector Loc = Conn->GetConnectorLocation();
			if (!InRange(Loc)) continue;
			TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
			Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
			Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
			Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
			OpenEndsArr.Add(MakeShareable(new FJsonValueObject(Obj)));
		}
	}
	Root->SetArrayField(TEXT("unconnectedTrackEnds"), OpenEndsArr);

	// 4) All Train Stations (name + location)
	TArray<TSharedPtr<FJsonValue>> StationsArr;
	if (AFGRailroadSubsystem* RailSubSt = AFGRailroadSubsystem::Get(World))
	{
		TArray<AFGTrainStationIdentifier*> AllSts;
		RailSubSt->GetAllTrainStations(AllSts);
		for (AFGTrainStationIdentifier* St : AllSts)
		{
			if (!IsValid(St)) continue;
			AFGBuildableRailroadStation* StB = St->GetStation();
			const FVector Loc = IsValid(StB) ? StB->GetActorLocation() : St->GetActorLocation();
			if (!InRange(Loc)) continue;
			TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
			Obj->SetStringField(TEXT("name"), St->GetStationName().ToString());
			Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
			Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
			Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
			StationsArr.Add(MakeShareable(new FJsonValueObject(Obj)));
		}
	}
	Root->SetArrayField(TEXT("stations"), StationsArr);
	return Root;
}

static int32 RerailTrainsInRegion(UWorld* World, const FVector& CenterCm, float RadiusCm, bool bAll, TArray<FString>& OutRerailed)
{
	if (!World) return 0;
	AFGRailroadSubsystem* RailSub = AFGRailroadSubsystem::Get(World);
	if (!RailSub) return 0;

	const float R2 = RadiusCm * RadiusCm;
	TArray<AFGTrain*> AllTrains;
	RailSub->GetAllTrains(AllTrains);
	int32 Count = 0;
	for (AFGTrain* Tr : AllTrains)
	{
		if (!IsValid(Tr)) continue;
		bool bDerailed = false;
		if (!CallNoArgUFn<bool>(Tr, TEXT("IsDerailed"), bDerailed) || !bDerailed) continue;
		AFGRailroadVehicle* FirstVeh = Tr->GetFirstVehicle();
		const FVector Loc = IsValid(FirstVeh) ? FirstVeh->GetActorLocation() : Tr->GetActorLocation();
		if (!bAll && FVector::DistSquared(Loc, CenterCm) > R2) continue;

		FText NameTxt;
		CallNoArgUFn<FText>(Tr, TEXT("GetTrainName"), NameTxt);
		Tr->Rerail();
		OutRerailed.Add(NameTxt.ToString());
		Count++;
	}
	return Count;
}

static int32 RemoveRailroadVehiclesInRegion(UWorld* World, const FVector& CenterCm, float RadiusCm, float ZMinCm, float ZMaxCm, bool bUseZ, int32& OutSkippedDocking)
{
	OutSkippedDocking = 0;
	if (!World) return 0;
	const float R2 = RadiusCm * RadiusCm;

	// First cancel docking & autopilot on any trains in the region so a platform docking timer
	// never fires AFGTrain::OnDockingComplete() on a destroyed train!
	TSet<AFGTrain*> DockingTrains;
	if (AFGRailroadSubsystem* RailSub = AFGRailroadSubsystem::Get(World))
	{
		TArray<AFGTrain*> AllTrains;
		RailSub->GetAllTrains(AllTrains);
		for (AFGTrain* Tr : AllTrains)
		{
			if (!IsValid(Tr)) continue;
			AFGRailroadVehicle* FirstVeh = Tr->GetFirstVehicle();
			const FVector Loc = IsValid(FirstVeh) ? FirstVeh->GetActorLocation() : Tr->GetActorLocation();
			if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
			if (FVector::DistSquared(Loc, CenterCm) > R2) continue;

			Tr->SetSelfDrivingEnabled(false);
			ETrainDockingState DockSt = ETrainDockingState::TDS_None;
			CallNoArgUFn<ETrainDockingState>(Tr, TEXT("GetDockingState"), DockSt);
			if (DockSt != ETrainDockingState::TDS_None && DockSt != ETrainDockingState::TDS_ReadyToDock)
			{
				Tr->CancelDockingSequence();
				DockingTrains.Add(Tr);
				OutSkippedDocking++;
			}
		}
	}

	TArray<AFGRailroadVehicle*> Targets;
	for (TActorIterator<AFGRailroadVehicle> It(World); It; ++It)
	{
		AFGRailroadVehicle* Veh = *It;
		if (!IsValid(Veh)) continue;
		const FVector Loc = Veh->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;
		if (AFGTrain* OwnerTrain = Veh->GetTrain())
		{
			if (DockingTrains.Contains(OwnerTrain)) continue;
		}
		Targets.Add(Veh);
	}
	int32 Removed = 0;
	for (AFGRailroadVehicle* Veh : Targets)
	{
		if (!IsValid(Veh)) continue;
		if (Veh->Implements<UFGDismantleInterface>())
		{
			IFGDismantleInterface::Execute_Dismantle(Veh);
			Removed++;
		}
		else if (Veh->Destroy())
		{
			Removed++;
		}
	}
	return Removed;
}

// ============================================================================
// EXTENDED HELPERS (Tracks, Exact Dismantle, Rail Rebuild, Train Control,
// Pipes/Hypertubes, Lifts, Smart Splitters, Overclock, Inventory, Drones,
// Power Switches, Quick-Save)
// ============================================================================

static TSubclassOf<UFGItemDescriptor> FindItemDescriptorByName(const FString& Query)
{
	if (Query.IsEmpty()) return nullptr;
	if (Query.Equals(TEXT("Any"), ESearchCase::IgnoreCase) || Query.Equals(TEXT("Wildcard"), ESearchCase::IgnoreCase))
		return UFGWildCardDescriptor::StaticClass();
	if (Query.Equals(TEXT("AnyUndefined"), ESearchCase::IgnoreCase) || Query.Equals(TEXT("Any Undefined"), ESearchCase::IgnoreCase))
		return UFGAnyUndefinedDescriptor::StaticClass();
	if (Query.Equals(TEXT("Overflow"), ESearchCase::IgnoreCase))
		return UFGOverflowDescriptor::StaticClass();
	if (Query.Equals(TEXT("None"), ESearchCase::IgnoreCase))
		return UFGNoneDescriptor::StaticClass();

	TSubclassOf<UFGItemDescriptor> SubMatch = nullptr;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Cls = *It;
		if (!Cls || !Cls->IsChildOf(UFGItemDescriptor::StaticClass()) || Cls->HasAnyClassFlags(CLASS_Abstract)) continue;
		const FString Name = Cls->GetName();
		if (Name.StartsWith(TEXT("SKEL_")) || Name.StartsWith(TEXT("REINST_"))) continue;
		if (Name.Equals(Query, ESearchCase::IgnoreCase)) return Cls;
		const FString Disp = UFGItemDescriptor::GetItemName(Cls).ToString();
		if (Disp.Equals(Query, ESearchCase::IgnoreCase)) return Cls;
		if (!SubMatch && (Name.Contains(Query, ESearchCase::IgnoreCase) || Disp.Contains(Query, ESearchCase::IgnoreCase)))
			SubMatch = Cls;
	}
	return SubMatch;
}

static TSharedPtr<FJsonObject> BuildTracksJson(
	UWorld* World, const FVector& CenterCm, float RadiusCm, bool bFilterRadius,
	float ZMinCm, float ZMaxCm, bool bUseZ)
{
	TSharedPtr<FJsonObject> Root = MakeShareable(new FJsonObject());
	if (!World) { Root->SetStringField(TEXT("error"), TEXT("no active game world")); return Root; }

	const float R2 = RadiusCm * RadiusCm;
	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
	{
		AFGBuildableRailroadTrack* Trk = *It;
		if (!IsValid(Trk)) continue;
		UFGRailroadTrackConnectionComponent* C0 = Trk->GetConnection(0);
		UFGRailroadTrackConnectionComponent* C1 = Trk->GetConnection(1);
		if (!C0 || !C1) continue;

		const FVector P0 = C0->GetConnectorLocation();
		const FVector P1 = C1->GetConnectorLocation();
		const FVector Mid = (P0 + P1) * 0.5f;
		if (bUseZ && (Mid.Z < ZMinCm || Mid.Z > ZMaxCm)) continue;
		if (bFilterRadius && FVector::DistSquared(P0, CenterCm) > R2 && FVector::DistSquared(P1, CenterCm) > R2) continue;

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("id"), Trk->GetName());
		Obj->SetNumberField(TEXT("length_m"), Trk->GetLength() / 100.0);
		Obj->SetNumberField(TEXT("trackGraphId"), Trk->GetTrackGraphID());

		auto MakePt = [](const FVector& V)
		{
			TSharedPtr<FJsonObject> O = MakeShareable(new FJsonObject());
			O->SetNumberField(TEXT("x"), V.X / 100.0);
			O->SetNumberField(TEXT("y"), V.Y / 100.0);
			O->SetNumberField(TEXT("z"), V.Z / 100.0);
			return O;
		};
		Obj->SetObjectField(TEXT("start"), MakePt(P0));
		Obj->SetObjectField(TEXT("end"), MakePt(P1));

		auto FillNeighbors = [&](UFGRailroadTrackConnectionComponent* Conn, const TCHAR* CountKey, const TCHAR* ArrKey)
		{
			const TArray<UFGRailroadTrackConnectionComponent*> Comps = Conn->GetConnections();
			Obj->SetNumberField(CountKey, Comps.Num());
			TArray<TSharedPtr<FJsonValue>> NArr;
			for (UFGRailroadTrackConnectionComponent* Other : Comps)
			{
				if (Other && Other->GetTrack())
					NArr.Add(MakeShareable(new FJsonValueString(Other->GetTrack()->GetName())));
			}
			Obj->SetArrayField(ArrKey, NArr);
		};
		FillNeighbors(C0, TEXT("conn0Count"), TEXT("conn0Neighbors"));
		FillNeighbors(C1, TEXT("conn1Count"), TEXT("conn1Neighbors"));

		if (TSharedPtr<FFGRailroadSignalBlock> Blk = Trk->GetSignalBlock().Pin())
		{
			Obj->SetStringField(TEXT("blockPtr"), FString::Printf(TEXT("0x%llx"), reinterpret_cast<uint64>(Blk.Get())));
			Obj->SetBoolField(TEXT("isOccupied"), Blk->IsOccupied());
			Obj->SetStringField(TEXT("blockValidation"),
				StaticEnum<ERailroadBlockValidation>()->GetNameStringByValue(static_cast<int64>(Blk->GetBlockValidation())));
		}
		else
		{
			Obj->SetStringField(TEXT("blockPtr"), TEXT("none"));
			Obj->SetBoolField(TEXT("isOccupied"), false);
			Obj->SetStringField(TEXT("blockValidation"), TEXT("None"));
		}
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Root->SetNumberField(TEXT("count"), Arr.Num());
	Root->SetArrayField(TEXT("tracks"), Arr);
	return Root;
}

static int32 DismantleActorsByIdsOrEndpoints(
	UWorld* World, const TArray<FString>& Ids,
	bool bByEndpoints, const FVector& FromCm, const FVector& ToCm, float TolCm,
	TArray<FString>& OutDismantled)
{
	if (!World) return 0;
	TArray<AActor*> Targets;

	if (Ids.Num() > 0)
	{
		TSet<FString> IdSet(Ids);
		for (TActorIterator<AFGBuildable> It(World); It; ++It)
		{
			AFGBuildable* B = *It;
			if (IsValid(B) && IdSet.Contains(B->GetName()))
				Targets.Add(B);
		}
	}
	if (bByEndpoints)
	{
		const float Tol2 = TolCm * TolCm;
		for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
		{
			AFGBuildableRailroadTrack* Trk = *It;
			if (!IsValid(Trk)) continue;
			UFGRailroadTrackConnectionComponent* C0 = Trk->GetConnection(0);
			UFGRailroadTrackConnectionComponent* C1 = Trk->GetConnection(1);
			if (!C0 || !C1) continue;
			const FVector P0 = C0->GetConnectorLocation();
			const FVector P1 = C1->GetConnectorLocation();
			const bool bMatchFwd = FVector::DistSquared(P0, FromCm) <= Tol2 && FVector::DistSquared(P1, ToCm) <= Tol2;
			const bool bMatchRev = FVector::DistSquared(P0, ToCm) <= Tol2 && FVector::DistSquared(P1, FromCm) <= Tol2;
			if (bMatchFwd || bMatchRev)
				Targets.AddUnique(Trk);
		}
	}

	int32 Count = 0;
	for (AActor* A : Targets)
	{
		if (!IsValid(A)) continue;
		const FString Name = A->GetName();
		if (A->GetClass()->ImplementsInterface(UFGDismantleInterface::StaticClass()))
		{
			IFGDismantleInterface::Execute_Dismantle(A);
		}
		else
		{
			A->Destroy();
		}
		OutDismantled.Add(Name);
		Count++;
	}
	return Count;
}

static bool RebuildAllRailGraphs(UWorld* World, int32& OutGraphs)
{
	OutGraphs = 0;
	if (!World) return false;
	AFGRailroadSubsystem* RailSub = AFGRailroadSubsystem::Get(World);
	if (!RailSub) return false;
	RailSub->Debug_MarkAllGraphsForFullRebuild();
	RailSub->Debug_MarkAllGraphsAsChanged();
	TSet<int32> GraphIds;
	for (TActorIterator<AFGBuildableRailroadTrack> It(World); It; ++It)
	{
		if (IsValid(*It)) GraphIds.Add((*It)->GetTrackGraphID());
	}
	OutGraphs = GraphIds.Num();
	return true;
}

static bool ControlTrainByName(
	UWorld* World, const FString& TrainName, const FString& Action,
	bool bEnabled, float Throttle, FString& OutMatched, FString& OutError)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	AFGRailroadSubsystem* RailSub = AFGRailroadSubsystem::Get(World);
	if (!RailSub) { OutError = TEXT("RailroadSubsystem unavailable"); return false; }

	TArray<AFGTrain*> AllTrains;
	RailSub->GetAllTrains(AllTrains);
	AFGTrain* Target = nullptr;
	for (AFGTrain* Tr : AllTrains)
	{
		if (!IsValid(Tr)) continue;
		FText NameTxt;
		CallNoArgUFn<FText>(Tr, TEXT("GetTrainName"), NameTxt);
		const FString Cur = NameTxt.ToString();
		if (Cur.Equals(TrainName, ESearchCase::IgnoreCase)) { Target = Tr; OutMatched = Cur; break; }
		if (!Target && Cur.Contains(TrainName, ESearchCase::IgnoreCase)) { Target = Tr; OutMatched = Cur; }
	}
	if (!Target) { OutError = FString::Printf(TEXT("train '%s' not found"), *TrainName); return false; }

	if (Action.Equals(TEXT("set_autopilot"), ESearchCase::IgnoreCase))
	{
		Target->SetSelfDrivingEnabled(bEnabled);
		return true;
	}
	if (Action.Equals(TEXT("dock"), ESearchCase::IgnoreCase))
	{
		Target->Dock();
		return true;
	}
	if (Action.Equals(TEXT("cancel_dock"), ESearchCase::IgnoreCase))
	{
		Target->CancelDockingSequence();
		return true;
	}
	if (Action.Equals(TEXT("nudge"), ESearchCase::IgnoreCase))
	{
		Target->SetSelfDrivingEnabled(false);
		if (AFGRailroadVehicle* FirstVeh = Target->GetFirstVehicle())
		{
			if (UFGLocomotiveMovementComponent* Move = FirstVeh->FindComponentByClass<UFGLocomotiveMovementComponent>())
			{
				Move->SetThrottleInput(FMath::Clamp(Throttle, -1.0f, 1.0f));
				return true;
			}
		}
		OutError = TEXT("train has no locomotive movement component");
		return false;
	}
	OutError = FString::Printf(TEXT("unknown action '%s' (use set_autopilot|dock|cancel_dock|nudge)"), *Action);
	return false;
}

static bool BuildSplinePipeOrTube(
	UWorld* World, const FString& RecipeName,
	const FVector& FromCm, const FVector& ToCm, FString& OutError)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	TSubclassOf<UFGRecipe> Rec = FindRecipeClassByName(RecipeName);
	if (!Rec) { OutError = FString::Printf(TEXT("%s not found"), *RecipeName); return false; }

	auto MakePipeHit = [&](const FVector& PosCm) -> FHitResult
	{
		UFGPipeConnectionComponentBase* BestConn = nullptr;
		float BestD2 = 600.0f * 600.0f;
		for (TActorIterator<AFGBuildable> It(World); It; ++It)
		{
			AFGBuildable* B = *It;
			if (!IsValid(B)) continue;
			TInlineComponentArray<UFGPipeConnectionComponentBase*> Comps;
			B->GetComponents<UFGPipeConnectionComponentBase>(Comps);
			for (UFGPipeConnectionComponentBase* C : Comps)
			{
				if (!IsValid(C) || C->IsConnected()) continue;
				const float D2 = FVector::DistSquared(C->GetConnectorLocation(), PosCm);
				if (D2 < BestD2) { BestD2 = D2; BestConn = C; }
			}
		}
		FHitResult Hit;
		Hit.bBlockingHit = true;
		if (BestConn && BestConn->GetOwner())
		{
			Hit.HitObjectHandle = FActorInstanceHandle(BestConn->GetOwner());
			Hit.Location = BestConn->GetConnectorLocation();
			Hit.ImpactPoint = Hit.Location;
			Hit.ImpactNormal = FVector::UpVector;
			return Hit;
		}
		Hit.Location = PosCm;
		Hit.ImpactPoint = PosCm;
		Hit.ImpactNormal = FVector::UpVector;
		return Hit;
	};

	auto ApplyStep = [](AFGHologram* Holo, const FHitResult& Hit)
	{
		Holo->PreHologramPlacement(Hit, true);
		if (!Holo->TrySnapToActor(Hit)) { Holo->SetHologramLocationAndRotation(Hit); }
		Holo->PostHologramPlacement(Hit, true);
	};

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const FHitResult Hit1 = MakePipeHit(FromCm);
	const FHitResult Hit2 = MakePipeHit(ToCm);

	AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(Rec, PC, Hit1.ImpactPoint, Pawn);
	if (!Holo) { OutError = TEXT("SpawnHologramFromRecipe failed"); return false; }

	ApplyStep(Holo, Hit1);
	Holo->DoMultiStepPlacement(false);
	ApplyStep(Holo, Hit2);

	TArray<AActor*> Kids;
	AActor* Built = Holo->Construct(Kids, FNetConstructionID());
	Holo->Destroy();
	if (!Built) { OutError = TEXT("Construct returned null (check length/bend limits)"); return false; }
	return true;
}

static bool BuildConveyorLift(
	UWorld* World, int32 Mk, const FVector& FromCm, const FVector& ToCm,
	float YawDeg, FString& OutError)
{
	if (!World) { OutError = TEXT("no active game world"); return false; }
	const int32 ClampedMk = FMath::Clamp(Mk, 1, 6);
	const FString RecName = FString::Printf(TEXT("Recipe_ConveyorLiftMk%d_C"), ClampedMk);
	TSubclassOf<UFGRecipe> Rec = FindRecipeClassByName(RecName);
	if (!Rec) { OutError = FString::Printf(TEXT("%s not found"), *RecName); return false; }

	auto MakeLiftHit = [&](const FVector& PosCm) -> FHitResult
	{
		UFGFactoryConnectionComponent* BestConn = nullptr;
		float BestD2 = 400.0f * 400.0f;
		for (TActorIterator<AFGBuildable> It(World); It; ++It)
		{
			AFGBuildable* B = *It;
			if (!IsValid(B)) continue;
			TInlineComponentArray<UFGFactoryConnectionComponent*> Comps;
			B->GetComponents<UFGFactoryConnectionComponent>(Comps);
			for (UFGFactoryConnectionComponent* C : Comps)
			{
				if (!IsValid(C) || C->IsConnected()) continue;
				const float D2 = FVector::DistSquared(C->GetConnectorLocation(), PosCm);
				if (D2 < BestD2) { BestD2 = D2; BestConn = C; }
			}
		}
		FHitResult Hit;
		Hit.bBlockingHit = true;
		if (BestConn && BestConn->GetOwner())
		{
			Hit.HitObjectHandle = FActorInstanceHandle(BestConn->GetOwner());
			Hit.Location = BestConn->GetConnectorLocation();
			Hit.ImpactPoint = Hit.Location;
			Hit.ImpactNormal = FVector::UpVector;
			return Hit;
		}
		Hit.Location = PosCm;
		Hit.ImpactPoint = PosCm;
		Hit.ImpactNormal = FVector::UpVector;
		return Hit;
	};

	auto ApplyStep = [](AFGHologram* Holo, const FHitResult& Hit)
	{
		Holo->PreHologramPlacement(Hit, true);
		if (!Holo->TrySnapToActor(Hit)) { Holo->SetHologramLocationAndRotation(Hit); }
		Holo->PostHologramPlacement(Hit, true);
	};

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const FHitResult Hit1 = MakeLiftHit(FromCm);
	const FHitResult Hit2 = MakeLiftHit(ToCm);

	AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(Rec, PC, Hit1.ImpactPoint, Pawn);
	if (!Holo) { OutError = TEXT("SpawnHologramFromRecipe failed for ConveyorLift"); return false; }

	Holo->SetScrollRotateValue(FMath::RoundToInt(YawDeg));
	ApplyStep(Holo, Hit1);
	Holo->DoMultiStepPlacement(false);
	ApplyStep(Holo, Hit2);

	TArray<AActor*> Kids;
	AActor* Built = Holo->Construct(Kids, FNetConstructionID());
	Holo->Destroy();
	if (!Built) { OutError = TEXT("ConveyorLift Construct returned null"); return false; }
	return true;
}

static bool SetSmartSplitterRulesNear(
	UWorld* World, const FVector& NearCm, float RadiusCm,
	const TArray<TSharedPtr<FJsonValue>>& RulesJson, int32& OutUpdated, FString& OutError)
{
	OutUpdated = 0;
	if (!World) { OutError = TEXT("no active game world"); return false; }

	TArray<FSplitterSortRule> NewRules;
	for (const TSharedPtr<FJsonValue>& Val : RulesJson)
	{
		const TSharedPtr<FJsonObject>* RuleObj = nullptr;
		if (!Val.IsValid() || !Val->TryGetObject(RuleObj) || !RuleObj) continue;

		int32 OutIdx = 1; // 0=Left, 1=Center, 2=Right
		FString OutStr;
		double OutNum = 1;
		if ((*RuleObj)->TryGetStringField(TEXT("output"), OutStr))
		{
			if (OutStr.Equals(TEXT("left"), ESearchCase::IgnoreCase)) OutIdx = 0;
			else if (OutStr.Equals(TEXT("center"), ESearchCase::IgnoreCase)) OutIdx = 1;
			else if (OutStr.Equals(TEXT("right"), ESearchCase::IgnoreCase)) OutIdx = 2;
		}
		else if ((*RuleObj)->TryGetNumberField(TEXT("output"), OutNum))
		{
			OutIdx = FMath::Clamp(static_cast<int32>(OutNum), 0, 2);
		}

		FString ItemQuery;
		if (!(*RuleObj)->TryGetStringField(TEXT("item"), ItemQuery)) continue;
		TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemQuery);
		if (!Desc) { OutError = FString::Printf(TEXT("item descriptor '%s' not found"), *ItemQuery); return false; }
		NewRules.Add(FSplitterSortRule(Desc, OutIdx));
	}

	const float R2 = RadiusCm * RadiusCm;
	for (TActorIterator<AFGBuildableSplitterSmart> It(World); It; ++It)
	{
		AFGBuildableSplitterSmart* Spl = *It;
		if (!IsValid(Spl)) continue;
		if (FVector::DistSquared(Spl->GetActorLocation(), NearCm) > R2) continue;
		Spl->SetSortRules(NewRules);
		OutUpdated++;
	}
	if (OutUpdated == 0) { OutError = TEXT("no Smart/Programmable Splitter found in radius"); return false; }
	return true;
}

static int32 SetOverclockInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	const FString& ClassFilter, bool bSetPercent, float Percent,
	bool bSetBoost, float Boost, bool bInsertShards)
{
	if (!World) return 0;
	const float R2 = RadiusCm * RadiusCm;
	TSubclassOf<UFGItemDescriptor> ShardDesc = bInsertShards ? FindItemDescriptorByName(TEXT("Desc_CrystalShard_C")) : nullptr;
	TSubclassOf<UFGItemDescriptor> SloopDesc = bInsertShards ? FindItemDescriptorByName(TEXT("Desc_WAT1_C")) : nullptr;

	int32 Updated = 0;
	for (TActorIterator<AFGBuildableFactory> It(World); It; ++It)
	{
		AFGBuildableFactory* Fac = *It;
		if (!IsValid(Fac)) continue;
		if (FVector::DistSquared(Fac->GetActorLocation(), CenterCm) > R2) continue;
		if (!ClassFilter.IsEmpty() && !Fac->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;

		bool bDid = false;
		if (bSetPercent && Fac->GetCanChangePotential())
		{
			const float TargetPot = FMath::Clamp(Percent / 100.0f, 0.01f, 2.5f);
			if (bInsertShards && ShardDesc && TargetPot > 1.0f)
			{
				if (UFGInventoryComponent* PotInv = Fac->GetPotentialInventory())
				{
					const int32 NeedShards = FMath::Clamp(FMath::CeilToInt((TargetPot - 1.0f) / 0.5f), 0, 3);
					const int32 HaveShards = PotInv->GetNumItems(ShardDesc);
					if (NeedShards > HaveShards)
						PotInv->AddStack(FInventoryStack(NeedShards - HaveShards, ShardDesc), true);
				}
			}
			Fac->SetPendingPotential(TargetPot);
			bDid = true;
		}
		if (bSetBoost && Fac->CanChangeProductionBoost())
		{
			const float TargetBoost = FMath::Clamp(Boost, 1.0f, 2.0f);
			if (bInsertShards && SloopDesc && TargetBoost > 1.0f)
			{
				if (UFGInventoryComponent* PotInv = Fac->GetPotentialInventory())
				{
					const int32 NeedSloops = FMath::Clamp(FMath::CeilToInt((TargetBoost - 1.0f) * 4.0f), 1, 4);
					const int32 HaveSloops = PotInv->GetNumItems(SloopDesc);
					if (NeedSloops > HaveSloops)
						PotInv->AddStack(FInventoryStack(NeedSloops - HaveSloops, SloopDesc), true);
				}
			}
			Fac->SetPendingProductionBoost(TargetBoost);
			bDid = true;
		}
		if (bDid) Updated++;
	}
	return Updated;
}

static TSharedPtr<FJsonObject> InspectInventoryAt(
	UWorld* World, const FVector& CenterCm, float RadiusCm, const FString& ClassFilter)
{
	TSharedPtr<FJsonObject> Root = MakeShareable(new FJsonObject());
	if (!World) { Root->SetStringField(TEXT("error"), TEXT("no active game world")); return Root; }

	const float R2 = RadiusCm * RadiusCm;
	TArray<TSharedPtr<FJsonValue>> BuildablesArr;
	for (TActorIterator<AFGBuildable> It(World); It; ++It)
	{
		AFGBuildable* B = *It;
		if (!IsValid(B)) continue;
		if (FVector::DistSquared(B->GetActorLocation(), CenterCm) > R2) continue;
		if (!ClassFilter.IsEmpty() && !B->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;

		TInlineComponentArray<UFGInventoryComponent*> Invs;
		B->GetComponents<UFGInventoryComponent>(Invs);
		if (Invs.Num() == 0) continue;

		TMap<FString, int32> ItemCounts;
		int32 TotalSlots = 0;
		for (UFGInventoryComponent* Inv : Invs)
		{
			if (!IsValid(Inv)) continue;
			const int32 N = Inv->GetSizeLinear();
			TotalSlots += N;
			for (int32 i = 0; i < N; ++i)
			{
				FInventoryStack Stack;
				if (Inv->GetStackFromIndex(i, Stack) && Stack.HasItems() && Stack.Item.GetItemClass())
				{
					const FString Key = UFGItemDescriptor::GetItemName(Stack.Item.GetItemClass()).ToString();
					ItemCounts.FindOrAdd(Key) += Stack.NumItems;
				}
			}
		}
		TSharedPtr<FJsonObject> BObj = MakeShareable(new FJsonObject());
		BObj->SetStringField(TEXT("id"), B->GetName());
		BObj->SetStringField(TEXT("class"), B->GetClass()->GetName());
		const FVector Loc = B->GetActorLocation();
		BObj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		BObj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		BObj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		BObj->SetNumberField(TEXT("slots"), TotalSlots);
		TSharedPtr<FJsonObject> ItemsObj = MakeShareable(new FJsonObject());
		for (const auto& Pair : ItemCounts)
			ItemsObj->SetNumberField(Pair.Key, Pair.Value);
		BObj->SetObjectField(TEXT("items"), ItemsObj);
		BuildablesArr.Add(MakeShareable(new FJsonValueObject(BObj)));
	}
	Root->SetNumberField(TEXT("count"), BuildablesArr.Num());
	Root->SetArrayField(TEXT("inventories"), BuildablesArr);
	return Root;
}

static TSharedPtr<FJsonObject> HandleDronePorts(UWorld* World, const TSharedPtr<FJsonObject>& Json)
{
	TSharedPtr<FJsonObject> Root = MakeShareable(new FJsonObject());
	if (!World) { Root->SetStringField(TEXT("error"), TEXT("no active game world")); return Root; }

	FString Action = TEXT("list");
	if (Json.IsValid()) Json->TryGetStringField(TEXT("action"), Action);

	if (Action.Equals(TEXT("pair"), ESearchCase::IgnoreCase) && Json.IsValid())
	{
		FString HomeName, DestName;
		Json->TryGetStringField(TEXT("home"), HomeName);
		Json->TryGetStringField(TEXT("destination"), DestName);
		AFGDroneStationInfo* HomeInfo = nullptr;
		AFGDroneStationInfo* DestInfo = nullptr;
		for (TActorIterator<AFGDroneStationInfo> It(World); It; ++It)
		{
			AFGDroneStationInfo* Info = *It;
			if (!IsValid(Info)) continue;
			const FString Tag = IFGBuildingTagInterface::Execute_GetBuildingTag(Info);
			if (Tag.Equals(HomeName, ESearchCase::IgnoreCase)) HomeInfo = Info;
			if (Tag.Equals(DestName, ESearchCase::IgnoreCase)) DestInfo = Info;
		}
		if (!HomeInfo) { Root->SetBoolField(TEXT("ok"), false); Root->SetStringField(TEXT("error"), TEXT("home drone port not found")); return Root; }
		HomeInfo->PairStation(DestInfo); // nullptr unpairs if destination is empty
		Root->SetBoolField(TEXT("ok"), true);
		Root->SetStringField(TEXT("home"), HomeName);
		Root->SetStringField(TEXT("destination"), DestInfo ? DestName : TEXT("(unpaired)"));
		return Root;
	}

	if (Action.Equals(TEXT("rename"), ESearchCase::IgnoreCase) && Json.IsValid())
	{
		double X = 0, Y = 0, Z = 0, RadM = 30.0;
		FString NewName;
		Json->TryGetNumberField(TEXT("x"), X);
		Json->TryGetNumberField(TEXT("y"), Y);
		Json->TryGetNumberField(TEXT("z"), Z);
		Json->TryGetNumberField(TEXT("radius_m"), RadM);
		Json->TryGetStringField(TEXT("name"), NewName);
		const FVector CenterCm(X * 100.0, Y * 100.0, Z * 100.0);
		AFGDroneStationInfo* Best = nullptr;
		float BestD2 = static_cast<float>(RadM * 100.0 * RadM * 100.0);
		for (TActorIterator<AFGDroneStationInfo> It(World); It; ++It)
		{
			if (!IsValid(*It)) continue;
			const float D2 = FVector::DistSquared((*It)->GetStationLocation(), CenterCm);
			if (D2 < BestD2) { BestD2 = D2; Best = *It; }
		}
		if (!Best) { Root->SetBoolField(TEXT("ok"), false); Root->SetStringField(TEXT("error"), TEXT("no drone port in radius")); return Root; }
		IFGBuildingTagInterface::Execute_SetHasBuildingTag(Best, !NewName.IsEmpty());
		IFGBuildingTagInterface::Execute_SetBuildingTag(Best, NewName);
		Root->SetBoolField(TEXT("ok"), true);
		Root->SetStringField(TEXT("name"), NewName);
		return Root;
	}

	// Default: list all drone ports
	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGDroneStationInfo> It(World); It; ++It)
	{
		AFGDroneStationInfo* Info = *It;
		if (!IsValid(Info)) continue;
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), IFGBuildingTagInterface::Execute_GetBuildingTag(Info));
		const FVector Loc = Info->GetStationLocation();
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetStringField(TEXT("status"),
			StaticEnum<EDroneStatus>()->GetNameStringByValue(static_cast<int64>(Info->GetDroneStatus())));
		AFGDroneStationInfo* Paired = Info->GetPairedStation();
		Obj->SetStringField(TEXT("pairedTo"), IsValid(Paired) ? IFGBuildingTagInterface::Execute_GetBuildingTag(Paired) : TEXT(""));
		TSubclassOf<UFGItemDescriptor> Fuel = Info->GetDroneActiveFuelType();
		Obj->SetStringField(TEXT("activeFuel"), Fuel ? UFGItemDescriptor::GetItemName(Fuel).ToString() : TEXT(""));
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Root->SetNumberField(TEXT("count"), Arr.Num());
	Root->SetArrayField(TEXT("dronePorts"), Arr);
	return Root;
}

static TSharedPtr<FJsonObject> HandlePowerSwitches(UWorld* World, const TSharedPtr<FJsonObject>& Json)
{
	TSharedPtr<FJsonObject> Root = MakeShareable(new FJsonObject());
	if (!World) { Root->SetStringField(TEXT("error"), TEXT("no active game world")); return Root; }

	FString Action = TEXT("list");
	if (Json.IsValid()) Json->TryGetStringField(TEXT("action"), Action);

	if (Action.Equals(TEXT("set"), ESearchCase::IgnoreCase) && Json.IsValid())
	{
		FString NameFilter, NewTag;
		double X = 0, Y = 0, Z = 0, RadM = 25.0, PriorityNum = -1;
		bool bHasPos = Json->TryGetNumberField(TEXT("x"), X) && Json->TryGetNumberField(TEXT("y"), Y);
		Json->TryGetNumberField(TEXT("z"), Z);
		Json->TryGetNumberField(TEXT("radius_m"), RadM);
		Json->TryGetStringField(TEXT("name"), NameFilter);
		const bool bSetTag = Json->TryGetStringField(TEXT("tag"), NewTag);
		bool bOn = true;
		const bool bSetOn = Json->TryGetBoolField(TEXT("on"), bOn);
		const bool bSetPrio = Json->TryGetNumberField(TEXT("priority"), PriorityNum);
		const FVector CenterCm(X * 100.0, Y * 100.0, Z * 100.0);
		const float R2 = static_cast<float>(RadM * 100.0 * RadM * 100.0);

		int32 Updated = 0;
		for (TActorIterator<AFGBuildableCircuitSwitch> It(World); It; ++It)
		{
			AFGBuildableCircuitSwitch* Sw = *It;
			if (!IsValid(Sw)) continue;
			const FString Tag = IFGBuildingTagInterface::Execute_GetBuildingTag(Sw);
			if (!NameFilter.IsEmpty() && !Tag.Contains(NameFilter, ESearchCase::IgnoreCase)) continue;
			if (bHasPos && FVector::DistSquared(Sw->GetActorLocation(), CenterCm) > R2) continue;
			if (bSetOn) Sw->SetSwitchOn(bOn);
			if (bSetTag)
			{
				IFGBuildingTagInterface::Execute_SetHasBuildingTag(Sw, !NewTag.IsEmpty());
				IFGBuildingTagInterface::Execute_SetBuildingTag(Sw, NewTag);
			}
			if (bSetPrio)
			{
				if (AFGBuildablePriorityPowerSwitch* PSw = Cast<AFGBuildablePriorityPowerSwitch>(Sw))
					PSw->SetPriority(FMath::Clamp(static_cast<int32>(PriorityNum), 0, 8));
			}
			Updated++;
		}
		Root->SetBoolField(TEXT("ok"), Updated > 0);
		Root->SetNumberField(TEXT("updated"), Updated);
		return Root;
	}

	// Default: list all circuit/priority switches + power circuit stats
	TArray<TSharedPtr<FJsonValue>> SwArr;
	for (TActorIterator<AFGBuildableCircuitSwitch> It(World); It; ++It)
	{
		AFGBuildableCircuitSwitch* Sw = *It;
		if (!IsValid(Sw)) continue;
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("id"), Sw->GetName());
		Obj->SetStringField(TEXT("tag"), IFGBuildingTagInterface::Execute_GetBuildingTag(Sw));
		const FVector Loc = Sw->GetActorLocation();
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetBoolField(TEXT("isOn"), Sw->IsSwitchOn());
		if (AFGBuildablePriorityPowerSwitch* PSw = Cast<AFGBuildablePriorityPowerSwitch>(Sw))
			Obj->SetNumberField(TEXT("priority"), PSw->GetPriority());
		else
			Obj->SetNumberField(TEXT("priority"), -1);
		SwArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Root->SetArrayField(TEXT("switches"), SwArr);

	TArray<TSharedPtr<FJsonValue>> GridsArr;
	for (TObjectIterator<UFGPowerCircuit> It; It; ++It)
	{
		UFGPowerCircuit* PC = *It;
		if (!IsValid(PC) || PC->GetWorld() != World) continue;
		FPowerCircuitStats Stats;
		PC->GetStats(Stats);
		if (Stats.PowerProduced <= 0.01f && Stats.PowerConsumed <= 0.01f && PC->GetBatterySumPowerStoreCapacity() <= 0.01f) continue;
		TSharedPtr<FJsonObject> GObj = MakeShareable(new FJsonObject());
		GObj->SetNumberField(TEXT("circuitId"), PC->GetCircuitID());
		GObj->SetNumberField(TEXT("powerProducedMW"), Stats.PowerProduced);
		GObj->SetNumberField(TEXT("powerConsumedMW"), Stats.PowerConsumed);
		GObj->SetNumberField(TEXT("powerCapacityMW"), Stats.PowerProductionCapacity);
		GObj->SetNumberField(TEXT("powerMaxConsumedMW"), Stats.MaximumPowerConsumption);
		GObj->SetNumberField(TEXT("batteryStoreMWh"), PC->GetBatterySumPowerStore());
		GObj->SetNumberField(TEXT("batteryCapacityMWh"), PC->GetBatterySumPowerStoreCapacity());
		GridsArr.Add(MakeShareable(new FJsonValueObject(GObj)));
	}
	Root->SetArrayField(TEXT("powerGrids"), GridsArr);
	return Root;
}

// ============================================================================
// 19) CAPTURE VIEW SCREENSHOT (teleport/orient camera + RequestScreenshot)
// ============================================================================
static TSharedPtr<FJsonObject> CaptureViewScreenshot(
	UWorld* World,
	bool bHasPos, const FVector& PosCm,
	bool bHasRot, float YawDeg, float PitchDeg,
	const FString& FileName, bool bShowUI)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	APlayerController* PC = World->GetFirstPlayerController();
	bool bTeleported = false;
	if (PC)
	{
		if (bHasPos && PC->GetPawn())
		{
			PC->GetPawn()->SetActorLocation(PosCm, false, nullptr, ETeleportType::TeleportPhysics);
			bTeleported = true;
		}
		if (bHasRot)
		{
			const FRotator Rot(PitchDeg, YawDeg, 0.0f);
			PC->SetControlRotation(Rot);
			if (PC->GetPawn())
			{
				PC->GetPawn()->SetActorRotation(FRotator(0.0f, YawDeg, 0.0f));
			}
		}
	}

	FString CleanName = FileName.IsEmpty() ? TEXT("ag_capture") : FileName;
	CleanName = CleanName.Replace(TEXT(".."), TEXT("")).Replace(TEXT("/"), TEXT("_")).Replace(TEXT("\\"), TEXT("_"));
	if (!CleanName.EndsWith(TEXT(".png"), ESearchCase::IgnoreCase))
	{
		CleanName += TEXT(".png");
	}
	const FString FullPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ScreenShotDir(), CleanName));
	FScreenshotRequest::RequestScreenshot(FullPath, bShowUI, false);

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetBoolField(TEXT("teleported"), bTeleported);
	Resp->SetStringField(TEXT("path"), FullPath);
	return Resp;
}

// ============================================================================
// 20) FACTORY AUDIT & STANDBY CONTROL
// ============================================================================
static TSharedPtr<FJsonObject> AuditFactoriesInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZ, bool bOnlyIdle, int32 Limit)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;
	int32 Total = 0, Producing = 0, Paused = 0, Idle = 0;
	double ProdSum = 0.0;
	TArray<TSharedPtr<FJsonValue>> Arr;

	for (TActorIterator<AFGBuildableFactory> It(World); It; ++It)
	{
		AFGBuildableFactory* F = *It;
		if (!IsValid(F)) continue;
		const FVector Loc = F->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;

		const bool bProd = F->IsProducing();
		const bool bPaused = F->IsProductionPaused();
		const float Prod = F->GetProductivity();
		Total++;
		ProdSum += Prod;
		if (bPaused) Paused++;
		else if (bProd) Producing++;
		else Idle++;

		if (bOnlyIdle && bProd && !bPaused) continue;
		if (Arr.Num() >= Limit) continue;

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), F->GetName());
		Obj->SetStringField(TEXT("class"), F->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetBoolField(TEXT("isProducing"), bProd);
		Obj->SetBoolField(TEXT("isPaused"), bPaused);
		Obj->SetNumberField(TEXT("productivity"), Prod);
		Obj->SetNumberField(TEXT("potential"), F->GetCurrentPotential());
		if (AFGBuildableManufacturer* M = Cast<AFGBuildableManufacturer>(F))
		{
			TSubclassOf<UFGRecipe> R = M->GetCurrentRecipe();
			Obj->SetStringField(TEXT("recipe"), R ? R->GetName() : TEXT(""));
		}
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("total"), Total);
	Resp->SetNumberField(TEXT("producing"), Producing);
	Resp->SetNumberField(TEXT("paused"), Paused);
	Resp->SetNumberField(TEXT("idle"), Idle);
	Resp->SetNumberField(TEXT("avgProductivity"), Total > 0 ? (ProdSum / Total) : 0.0);
	Resp->SetArrayField(TEXT("factories"), Arr);
	return Resp;
}

static int32 SetStandbyInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZ, bool bPaused, const FString& ClassFilter)
{
	if (!World) return 0;
	const float R2 = RadiusCm * RadiusCm;
	int32 Updated = 0;
	for (TActorIterator<AFGBuildableFactory> It(World); It; ++It)
	{
		AFGBuildableFactory* F = *It;
		if (!IsValid(F)) continue;
		if (!ClassFilter.IsEmpty() && !F->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;
		const FVector Loc = F->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;
		F->SetIsProductionPaused(bPaused);
		Updated++;
	}
	return Updated;
}

// ============================================================================
// 21) PIPE NETWORK INSPECTION & VALVE FLOW LIMIT
// ============================================================================
static TSharedPtr<FJsonObject> InspectPipeNetworkInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZ, int32 Limit)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;
	TArray<TSharedPtr<FJsonValue>> PipesArr;
	TArray<TSharedPtr<FJsonValue>> PumpsArr;

	for (TActorIterator<AFGBuildablePipeline> It(World); It; ++It)
	{
		AFGBuildablePipeline* P = *It;
		if (!IsValid(P)) continue;
		const FVector Loc = P->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;
		if (PipesArr.Num() >= Limit) break;

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), P->GetName());
		Obj->SetStringField(TEXT("class"), P->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		TSubclassOf<UFGItemDescriptor> Fluid = P->GetFluidDescriptor();
		Obj->SetStringField(TEXT("fluid"), Fluid ? UFGItemDescriptor::GetItemName(Fluid).ToString() : TEXT("None"));
		Obj->SetNumberField(TEXT("flowLimitM3Min"), P->GetFlowLimit() * 60.0f);
		PipesArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	for (TActorIterator<AFGBuildablePipelinePump> It(World); It; ++It)
	{
		AFGBuildablePipelinePump* Pump = *It;
		if (!IsValid(Pump)) continue;
		const FVector Loc = Pump->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;
		if (PumpsArr.Num() >= Limit) break;

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), Pump->GetName());
		Obj->SetStringField(TEXT("class"), Pump->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetNumberField(TEXT("flowM3Min"), Pump->GetIndicatorFlow() * 60.0f);
		Obj->SetNumberField(TEXT("flowPct"), Pump->GetIndicatorFlowPct());
		Obj->SetNumberField(TEXT("flowLimitM3Min"), Pump->GetFlowLimit() * 60.0f);
		Obj->SetNumberField(TEXT("userFlowLimitM3Min"), Pump->GetUserFlowLimit() * 60.0f);
		Obj->SetNumberField(TEXT("headLiftM"), Pump->GetIndicatorHeadLift());
		Obj->SetNumberField(TEXT("maxHeadLiftM"), Pump->GetMaxHeadLift());
		Obj->SetNumberField(TEXT("headLiftPct"), Pump->GetIndicatorHeadLiftPct());
		PumpsArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("pipeCount"), PipesArr.Num());
	Resp->SetNumberField(TEXT("pumpValveCount"), PumpsArr.Num());
	Resp->SetArrayField(TEXT("pipes"), PipesArr);
	Resp->SetArrayField(TEXT("pumpsAndValves"), PumpsArr);
	return Resp;
}

static int32 SetValveFlowLimitInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm, float RateM3Sec)
{
	if (!World) return 0;
	const float R2 = RadiusCm * RadiusCm;
	int32 Updated = 0;
	for (TActorIterator<AFGBuildablePipelinePump> It(World); It; ++It)
	{
		AFGBuildablePipelinePump* Pump = *It;
		if (!IsValid(Pump)) continue;
		if (FVector::DistSquared(Pump->GetActorLocation(), CenterCm) > R2) continue;
		Pump->SetUserFlowLimit(RateM3Sec);
		Updated++;
	}
	return Updated;
}

// ============================================================================
// 22) BUILD RESOURCE EXTRACTOR (Miner Mk.1-3, Oil, Water, Pressurizer)
// ============================================================================
static TSharedPtr<FJsonObject> BuildResourceExtractorAt(
	UWorld* World, const FString& ExtractorType, const FVector& TargetCm,
	float YawDeg, float SearchRadiusCm)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	FString RecipeName = ExtractorType;
	if (ExtractorType.Equals(TEXT("miner_mk1"), ESearchCase::IgnoreCase) || ExtractorType.Equals(TEXT("mk1"), ESearchCase::IgnoreCase))
		RecipeName = TEXT("Recipe_MinerMk1_C");
	else if (ExtractorType.Equals(TEXT("miner_mk2"), ESearchCase::IgnoreCase) || ExtractorType.Equals(TEXT("mk2"), ESearchCase::IgnoreCase))
		RecipeName = TEXT("Recipe_MinerMk2_C");
	else if (ExtractorType.Equals(TEXT("miner_mk3"), ESearchCase::IgnoreCase) || ExtractorType.Equals(TEXT("mk3"), ESearchCase::IgnoreCase))
		RecipeName = TEXT("Recipe_MinerMk3_C");
	else if (ExtractorType.Equals(TEXT("oil"), ESearchCase::IgnoreCase) || ExtractorType.Equals(TEXT("oil_extractor"), ESearchCase::IgnoreCase))
		RecipeName = TEXT("Recipe_OilPump_C");
	else if (ExtractorType.Equals(TEXT("water"), ESearchCase::IgnoreCase) || ExtractorType.Equals(TEXT("water_extractor"), ESearchCase::IgnoreCase))
		RecipeName = TEXT("Recipe_WaterPump_C");
	else if (ExtractorType.Equals(TEXT("pressurizer"), ESearchCase::IgnoreCase) || ExtractorType.Equals(TEXT("fracking"), ESearchCase::IgnoreCase))
		RecipeName = TEXT("Recipe_FrackingSmasher_C");

	TSubclassOf<UFGRecipe> RecipeClass = FindRecipeClassByName(RecipeName);
	if (!RecipeClass)
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Extractor recipe not found: %s"), *RecipeName));
		return Resp;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* InstigatorPawn = PC ? PC->GetPawn() : nullptr;

	// Find nearest true resource node (skip hand-mineable AFGResourceDeposit boulders!) unless water extractor
	AFGResourceNode* BestNode = nullptr;
	const bool bIsWater = RecipeName.Contains(TEXT("WaterPump"), ESearchCase::IgnoreCase);
	if (!bIsWater)
	{
		float BestDistSq = SearchRadiusCm * SearchRadiusCm;
		for (TActorIterator<AFGResourceNode> It(World); It; ++It)
		{
			AFGResourceNode* Node = *It;
			if (!IsValid(Node)) continue;
			if (Node->GetClass()->GetName().Contains(TEXT("Deposit"), ESearchCase::IgnoreCase)) continue;
			const float D2 = FVector::DistSquared(Node->GetActorLocation(), TargetCm);
			if (D2 < BestDistSq)
			{
				BestDistSq = D2;
				BestNode = Node;
			}
		}
	}

	const FVector PlaceLoc = BestNode ? BestNode->GetActorLocation() : TargetCm;
	if (!PC || !InstigatorPawn)
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("No active PlayerController/Pawn for hologram owner"));
		return Resp;
	}
	AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(RecipeClass, PC, PlaceLoc, InstigatorPawn);
	if (!Holo)
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("Failed to spawn extractor hologram"));
		return Resp;
	}

	FHitResult Hit;
	Hit.bBlockingHit = true;
	Hit.Location = PlaceLoc;
	Hit.ImpactPoint = PlaceLoc;
	Hit.Normal = FVector::UpVector;
	Hit.ImpactNormal = FVector::UpVector;
	if (BestNode)
	{
		Hit.HitObjectHandle = FActorInstanceHandle(BestNode);
		Hit.Component = BestNode->GetRootComponent() ? Cast<UPrimitiveComponent>(BestNode->GetRootComponent()) : nullptr;
	}

	const bool bSnapped = Holo->TrySnapToActor(Hit);
	if (!bSnapped)
	{
		Holo->SetHologramLocationAndRotation(Hit);
	}
	const int32 ScrollSteps = FMath::RoundToInt(FMath::UnwindDegrees(YawDeg) / 15.0f);
	if (ScrollSteps != 0)
	{
		Holo->ScrollRotate(ScrollSteps, 15);
		if (!Holo->TrySnapToActor(Hit))
		{
			Holo->SetHologramLocationAndRotation(Hit);
		}
	}

	TArray<TSubclassOf<UFGConstructDisqualifier>> Disqs;
	Holo->GetConstructDisqualifiers(Disqs);
	TArray<TSharedPtr<FJsonValue>> DisqArr;
	for (auto& D : Disqs)
	{
		if (D) DisqArr.Add(MakeShareable(new FJsonValueString(D->GetName())));
	}

	if (!bIsWater && !bSnapped)
	{
		Holo->Destroy();
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("Extractor hologram failed to snap to a valid resource node (clear any deposit boulder on top first or check coordinates)"));
		if (BestNode) Resp->SetStringField(TEXT("node"), BestNode->GetName());
		Resp->SetArrayField(TEXT("disqualifiers"), DisqArr);
		return Resp;
	}

	TArray<AActor*> Children;
	FNetConstructionID NetId;
	AActor* Built = Holo->Construct(Children, NetId);
	Holo->Destroy();

	if (!IsValid(Built))
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("Extractor Construct() returned null"));
		Resp->SetArrayField(TEXT("disqualifiers"), DisqArr);
		return Resp;
	}

	const FVector BuiltLoc = Built->GetActorLocation();
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetStringField(TEXT("actor"), Built->GetName());
	Resp->SetStringField(TEXT("class"), Built->GetClass()->GetName());
	Resp->SetNumberField(TEXT("x"), BuiltLoc.X / 100.0);
	Resp->SetNumberField(TEXT("y"), BuiltLoc.Y / 100.0);
	Resp->SetNumberField(TEXT("z"), BuiltLoc.Z / 100.0);
	if (BestNode) Resp->SetStringField(TEXT("node"), BestNode->GetName());
	Resp->SetArrayField(TEXT("disqualifiers"), DisqArr);
	return Resp;
}

// ============================================================================
// 23) CLEAR FOLIAGE IN REGION
// ============================================================================
static TSharedPtr<FJsonObject> ClearFoliageInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZ)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGFoliageRemovalSubsystem* FoliageSub = AFGFoliageRemovalSubsystem::Get(World);
	if (!FoliageSub) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("FoliageRemovalSubsystem unavailable")); return Resp; }

	APlayerController* PC = World->GetFirstPlayerController();
	const float R2 = RadiusCm * RadiusCm;
	int32 TotalRemoved = 0;
	int32 CompsAffected = 0;

	TArray<UHierarchicalInstancedStaticMeshComponent*> FoliageComps;
	for (TObjectIterator<UHierarchicalInstancedStaticMeshComponent> It; It; ++It)
	{
		UHierarchicalInstancedStaticMeshComponent* Hism = *It;
		if (!IsValid(Hism) || Hism->GetWorld() != World) continue;
		AActor* Owner = Hism->GetOwner();
		if (!IsValid(Owner)) continue;
		if (!Owner->GetClass()->GetName().Contains(TEXT("Foliage"), ESearchCase::IgnoreCase)) continue;
		FoliageComps.Add(Hism);
	}

	for (UHierarchicalInstancedStaticMeshComponent* Hism : FoliageComps)
	{
		if (!IsValid(Hism)) continue;
		const int32 Count = Hism->GetInstanceCount();
		if (Count <= 0) continue;
		TArray<int32> ToRemove;
		for (int32 i = 0; i < Count; ++i)
		{
			FTransform Xf;
			if (!Hism->GetInstanceTransform(i, Xf, true)) continue;
			const FVector Loc = Xf.GetLocation();
			if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
			if (FVector::DistSquared(Loc, CenterCm) <= R2)
			{
				ToRemove.Add(i);
			}
		}
		if (ToRemove.Num() > 0)
		{
			if (FoliageSub->RemoveFoliageInstances(PC, Hism, ToRemove))
			{
				TotalRemoved += ToRemove.Num();
				CompsAffected++;
			}
		}
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("removed"), TotalRemoved);
	Resp->SetNumberField(TEXT("componentsAffected"), CompsAffected);
	return Resp;
}

// ============================================================================
// 24) TRAIN PER-STOP DOCKING RULES
// ============================================================================
static TSharedPtr<FJsonObject> SetTrainDockingRules(
	UWorld* World, const FString& TrainQuery, int32 StopIndex, const FString& StationFilter,
	const FString& ModeStr, float DurationSec, bool bIsAndRule, bool bIgnoreBlocked,
	const TArray<FString>& LoadFilterNames, const TArray<FString>& UnloadFilterNames)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGRailroadSubsystem* RailSub = AFGRailroadSubsystem::Get(World);
	if (!RailSub) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("RailroadSubsystem unavailable")); return Resp; }

	TArray<AFGTrain*> Trains;
	RailSub->GetTrains(0, Trains);
	if (Trains.Num() == 0)
	{
		for (TActorIterator<AFGTrain> It(World); It; ++It)
		{
			if (IsValid(*It)) Trains.Add(*It);
		}
	}

	AFGTrain* MatchedTrain = nullptr;
	for (AFGTrain* T : Trains)
	{
		if (!IsValid(T)) continue;
		const FString TName = T->GetTrainName().ToString();
		if (TName.Equals(TrainQuery, ESearchCase::IgnoreCase) || TName.Contains(TrainQuery, ESearchCase::IgnoreCase))
		{
			MatchedTrain = T;
			if (TName.Equals(TrainQuery, ESearchCase::IgnoreCase)) break;
		}
	}
	if (!MatchedTrain)
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Train not found: %s"), *TrainQuery));
		return Resp;
	}

	AFGRailroadTimeTable* TT = MatchedTrain->GetTimeTable();
	if (!IsValid(TT))
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("Train has no timetable"));
		return Resp;
	}

	TArray<FTimeTableStop> Stops;
	TT->GetStops(Stops);

	FTrainDockingRuleSet RuleSet;
	RuleSet.DockingDefinition = ModeStr.Contains(TEXT("full"), ESearchCase::IgnoreCase)
		? ETrainDockingDefinition::TDD_FullyLoadUnload
		: ETrainDockingDefinition::TDD_LoadUnloadOnce;
	RuleSet.DockForDuration = DurationSec;
	RuleSet.IsDurationAndRule = bIsAndRule;
	RuleSet.IgnoreFullLoadUnloadIfTransferBlockedByFilters = bIgnoreBlocked;

	for (const FString& ItemName : LoadFilterNames)
	{
		TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemName);
		if (Desc) RuleSet.LoadFilterDescriptors.Add(Desc);
	}
	for (const FString& ItemName : UnloadFilterNames)
	{
		TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemName);
		if (Desc) RuleSet.UnloadFilterDescriptors.Add(Desc);
	}

	int32 UpdatedStops = 0;
	for (int32 i = 0; i < Stops.Num(); ++i)
	{
		bool bMatch = false;
		if (StopIndex >= 0)
		{
			bMatch = (i == StopIndex);
		}
		else if (!StationFilter.IsEmpty())
		{
			const FString SName = IsValid(Stops[i].Station) ? Stops[i].Station->GetStationName().ToString() : TEXT("");
			bMatch = SName.Contains(StationFilter, ESearchCase::IgnoreCase);
		}
		else
		{
			bMatch = true;
		}
		if (bMatch)
		{
			Stops[i].DockingRuleSet = RuleSet;
			UpdatedStops++;
		}
	}

	if (UpdatedStops > 0)
	{
		TT->SetStops(Stops);
	}

	Resp->SetBoolField(TEXT("ok"), UpdatedStops > 0);
	Resp->SetStringField(TEXT("train"), MatchedTrain->GetTrainName().ToString());
	Resp->SetNumberField(TEXT("updatedStops"), UpdatedStops);
	Resp->SetNumberField(TEXT("totalStops"), Stops.Num());
	return Resp;
}

// ============================================================================
// 25) CRASH-SAFE INVENTORY TRANSFER (ADD / REMOVE / CLEAR)
// ============================================================================
static TSharedPtr<FJsonObject> TransferInventoryAt(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	const FString& Action, const FString& ItemName, int32 Count, int32 InvIndex)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGBuildable* Best = nullptr;
	float BestDistSq = RadiusCm * RadiusCm;
	for (TActorIterator<AFGBuildable> It(World); It; ++It)
	{
		AFGBuildable* B = *It;
		if (!IsValid(B)) continue;
		const float D2 = FVector::DistSquared(B->GetActorLocation(), CenterCm);
		if (D2 >= BestDistSq) continue;
		TArray<UFGInventoryComponent*> Invs;
		B->GetComponents<UFGInventoryComponent>(Invs);
		if (Invs.Num() == 0) continue;
		BestDistSq = D2;
		Best = B;
	}
	if (!Best)
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("No buildable with inventory found in radius"));
		return Resp;
	}

	TArray<UFGInventoryComponent*> Invs;
	Best->GetComponents<UFGInventoryComponent>(Invs);
	const int32 ClampedIdx = FMath::Clamp(InvIndex, 0, Invs.Num() - 1);
	UFGInventoryComponent* Inv = Invs[ClampedIdx];
	if (!IsValid(Inv))
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("Invalid inventory component"));
		return Resp;
	}

	if (Action.Equals(TEXT("clear"), ESearchCase::IgnoreCase))
	{
		const int32 Size = Inv->GetSizeLinear();
		for (int32 i = 0; i < Size; ++i)
		{
			Inv->RemoveAllFromIndex(i);
		}
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetStringField(TEXT("actor"), Best->GetName());
		Resp->SetStringField(TEXT("inventory"), Inv->GetName());
		Resp->SetStringField(TEXT("action"), TEXT("clear"));
		return Resp;
	}

	TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemName);
	if (!Desc)
	{
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Item descriptor not found: %s"), *ItemName));
		return Resp;
	}

	if (Action.Equals(TEXT("add"), ESearchCase::IgnoreCase))
	{
		int32 Remaining = FMath::Max(1, Count);
		int32 TotalAdded = 0;
		const int32 StackMax = FMath::Max(1, UFGItemDescriptor::GetStackSize(Desc));
		while (Remaining > 0)
		{
			const int32 Chunk = FMath::Min(Remaining, StackMax);
			const int32 Added = Inv->AddStack(FInventoryStack(Chunk, Desc), true);
			TotalAdded += Added;
			Remaining -= Chunk;
			if (Added < Chunk) break; // inventory full
		}
		Resp->SetBoolField(TEXT("ok"), TotalAdded > 0);
		Resp->SetStringField(TEXT("actor"), Best->GetName());
		Resp->SetStringField(TEXT("inventory"), Inv->GetName());
		Resp->SetStringField(TEXT("action"), TEXT("add"));
		Resp->SetStringField(TEXT("item"), UFGItemDescriptor::GetItemName(Desc).ToString());
		Resp->SetNumberField(TEXT("added"), TotalAdded);
		return Resp;
	}

	if (Action.Equals(TEXT("remove"), ESearchCase::IgnoreCase))
	{
		Inv->Remove(Desc, FMath::Max(1, Count));
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetStringField(TEXT("actor"), Best->GetName());
		Resp->SetStringField(TEXT("inventory"), Inv->GetName());
		Resp->SetStringField(TEXT("action"), TEXT("remove"));
		Resp->SetStringField(TEXT("item"), UFGItemDescriptor::GetItemName(Desc).ToString());
		Resp->SetNumberField(TEXT("requested"), Count);
		return Resp;
	}

	Resp->SetBoolField(TEXT("ok"), false);
	Resp->SetStringField(TEXT("error"), TEXT("Unknown action (use add, remove, or clear)"));
	return Resp;
}

// ============================================================================
// 26) PROGRESSION (HUB / SPACE ELEVATOR / AWESOME SINK) & DIMENSIONAL DEPOT
// ============================================================================
static TSharedPtr<FJsonObject> BuildProgressionJson(UWorld* World)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	Resp->SetBoolField(TEXT("ok"), true);

	if (AFGGamePhaseManager* PhaseMgr = AFGGamePhaseManager::Get(World))
	{
		UFGGamePhase* Phase = PhaseMgr->GetCurrentGamePhase();
		if (IsValid(Phase))
		{
			Resp->SetStringField(TEXT("gamePhase"), Phase->mDisplayName.ToString());
			Resp->SetNumberField(TEXT("lastTierOfPhase"), Phase->mLastTierOfPhase);
			TArray<TSharedPtr<FJsonValue>> CostArr;
			for (const FItemAmount& Amt : Phase->mCosts)
			{
				TSharedPtr<FJsonObject> CObj = MakeShareable(new FJsonObject());
				CObj->SetStringField(TEXT("item"), Amt.ItemClass ? UFGItemDescriptor::GetItemName(Amt.ItemClass).ToString() : TEXT(""));
				CObj->SetNumberField(TEXT("amount"), Amt.Amount);
				CostArr.Add(MakeShareable(new FJsonValueObject(CObj)));
			}
			Resp->SetArrayField(TEXT("phaseCosts"), CostArr);
		}
	}

	if (AFGSchematicManager* SchemMgr = AFGSchematicManager::Get(World))
	{
		TSubclassOf<UFGSchematic> Active = SchemMgr->GetActiveSchematic();
		Resp->SetStringField(TEXT("activeSchematic"), Active ? UFGSchematic::GetSchematicDisplayName(Active).ToString() : TEXT("None"));
		if (Active) Resp->SetNumberField(TEXT("activeSchematicTier"), UFGSchematic::GetTechTier(Active));

		TArray<TSubclassOf<UFGSchematic>> Purchased;
		SchemMgr->GetAllPurchasedSchematics(Purchased);
		Resp->SetNumberField(TEXT("purchasedSchematicsCount"), Purchased.Num());
		int32 MaxTier = 0;
		for (auto& S : Purchased)
		{
			if (S) MaxTier = FMath::Max(MaxTier, UFGSchematic::GetTechTier(S));
		}
		Resp->SetNumberField(TEXT("highestPurchasedTier"), MaxTier);
	}

	if (AFGResourceSinkSubsystem* Sink = AFGResourceSinkSubsystem::Get(World))
	{
		Resp->SetNumberField(TEXT("awesomeCoupons"), Sink->GetNumCoupons());
	}

	return Resp;
}

static TSharedPtr<FJsonObject> BuildDimensionalDepotJson(UWorld* World)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGCentralStorageSubsystem* Central = AFGCentralStorageSubsystem::Get(World);
	if (!Central) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("CentralStorageSubsystem unavailable")); return Resp; }

	TArray<FItemAmount> AllItems;
	Central->GetAllItemsFromCentralStorage(AllItems);
	int64 TotalCount = 0;
	TArray<TSharedPtr<FJsonValue>> ItemsArr;
	for (const FItemAmount& Amt : AllItems)
	{
		if (!Amt.ItemClass || Amt.Amount <= 0) continue;
		TotalCount += Amt.Amount;
		TSharedPtr<FJsonObject> IObj = MakeShareable(new FJsonObject());
		IObj->SetStringField(TEXT("item"), UFGItemDescriptor::GetItemName(Amt.ItemClass).ToString());
		IObj->SetStringField(TEXT("class"), Amt.ItemClass->GetName());
		IObj->SetNumberField(TEXT("count"), Amt.Amount);
		ItemsArr.Add(MakeShareable(new FJsonValueObject(IObj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("itemTypes"), ItemsArr.Num());
	Resp->SetNumberField(TEXT("totalItems"), static_cast<double>(TotalCount));
	Resp->SetArrayField(TEXT("items"), ItemsArr);
	return Resp;
}

// ============================================================================
// 27) WHEELED VEHICLES & TRUCK STATIONS
// ============================================================================
static TSharedPtr<FJsonObject> BuildWheeledVehiclesJson(UWorld* World)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	auto CountInvItems = [](UFGInventoryComponent* Inv) -> int32
	{
		if (!IsValid(Inv)) return 0;
		int32 Sum = 0;
		const int32 Sz = Inv->GetSizeLinear();
		for (int32 i = 0; i < Sz; ++i)
		{
			FInventoryStack St;
			if (Inv->GetStackFromIndex(i, St) && St.HasItems()) Sum += St.NumItems;
		}
		return Sum;
	};

	TArray<TSharedPtr<FJsonValue>> VehArr;
	for (TActorIterator<AFGWheeledVehicle> It(World); It; ++It)
	{
		AFGWheeledVehicle* V = *It;
		if (!IsValid(V)) continue;
		const FVector Loc = V->GetActorLocation();
		TSharedPtr<FJsonObject> VObj = MakeShareable(new FJsonObject());
		VObj->SetStringField(TEXT("name"), V->GetName());
		VObj->SetStringField(TEXT("class"), V->GetClass()->GetName());
		VObj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		VObj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		VObj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		VObj->SetNumberField(TEXT("speedKmh"), V->GetSpeedInKMH());
		VObj->SetNumberField(TEXT("fuelItems"), CountInvItems(V->GetFuelInventory()));
		VObj->SetNumberField(TEXT("storageItems"), CountInvItems(V->GetStorageInventory()));
		VehArr.Add(MakeShareable(new FJsonValueObject(VObj)));
	}

	TArray<TSharedPtr<FJsonValue>> StationArr;
	for (TActorIterator<AFGBuildableDockingStation> It(World); It; ++It)
	{
		AFGBuildableDockingStation* S = *It;
		if (!IsValid(S)) continue;
		const FVector Loc = S->GetActorLocation();
		TSharedPtr<FJsonObject> SObj = MakeShareable(new FJsonObject());
		SObj->SetStringField(TEXT("name"), S->GetName());
		SObj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		SObj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		SObj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		SObj->SetBoolField(TEXT("isLoadMode"), S->GetIsInLoadMode());
		SObj->SetNumberField(TEXT("inventoryItems"), CountInvItems(S->GetInventory()));
		SObj->SetNumberField(TEXT("fuelItems"), CountInvItems(S->GetFuelInventory()));
		StationArr.Add(MakeShareable(new FJsonValueObject(SObj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("vehicleCount"), VehArr.Num());
	Resp->SetNumberField(TEXT("truckStationCount"), StationArr.Num());
	Resp->SetArrayField(TEXT("vehicles"), VehArr);
	Resp->SetArrayField(TEXT("truckStations"), StationArr);
	return Resp;
}

// ============================================================================
// 28) SOMERSLOOP PRODUCTION BOOST
// ============================================================================
static TSharedPtr<FJsonObject> SetProductionBoostInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZ,
	float BoostValue, bool bAddSomersloops, const FString& ClassFilter)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;
	const float ClampedBoost = FMath::Clamp(BoostValue, 1.0f, 2.0f);
	int32 Updated = 0;

	for (TActorIterator<AFGBuildableFactory> It(World); It; ++It)
	{
		AFGBuildableFactory* F = *It;
		if (!IsValid(F) || !F->CanChangeProductionBoost()) continue;
		if (!ClassFilter.IsEmpty() && !F->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;
		const FVector Loc = F->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;

		(void)bAddSomersloops;
		F->SetPendingProductionBoost(ClampedBoost);
		Updated++;
	}

	Resp->SetBoolField(TEXT("ok"), Updated > 0);
	Resp->SetNumberField(TEXT("updated"), Updated);
	Resp->SetNumberField(TEXT("productionBoost"), ClampedBoost);
	return Resp;
}

// ============================================================================
// 29) ACTIVE PROGRESSION (HUB / SPACE ELEVATOR / SCHEMATICS)
// ============================================================================
static TSubclassOf<UFGSchematic> FindSchematicByName(const FString& Query)
{
	if (Query.IsEmpty()) return nullptr;
	TSubclassOf<UFGSchematic> BestPartial = nullptr;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Cls = *It;
		if (!Cls || !Cls->IsChildOf(UFGSchematic::StaticClass()) || Cls->HasAnyClassFlags(CLASS_Abstract)) continue;
		const FString CName = Cls->GetName();
		const FString DName = UFGSchematic::GetSchematicDisplayName(Cls).ToString();
		if (CName.Equals(Query, ESearchCase::IgnoreCase) || DName.Equals(Query, ESearchCase::IgnoreCase))
		{
			return Cls;
		}
		if (!BestPartial && (CName.Contains(Query, ESearchCase::IgnoreCase) || DName.Contains(Query, ESearchCase::IgnoreCase)))
		{
			BestPartial = Cls;
		}
	}
	return BestPartial;
}

static TSharedPtr<FJsonObject> HandleProgressionAction(
	UWorld* World, const FString& Action, const FString& SchematicQuery,
	int32 PhaseIndex, const FString& ItemName, int32 Amount)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	APlayerController* PC = World->GetFirstPlayerController();
	AFGCharacterPlayer* Player = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;

	if (Action.Equals(TEXT("set_active_schematic"), ESearchCase::IgnoreCase) ||
		Action.Equals(TEXT("unlock_schematic"), ESearchCase::IgnoreCase))
	{
		AFGSchematicManager* Mgr = AFGSchematicManager::Get(World);
		if (!Mgr) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("SchematicManager unavailable")); return Resp; }
		TSubclassOf<UFGSchematic> Schem = FindSchematicByName(SchematicQuery);
		if (!Schem) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Schematic not found: %s"), *SchematicQuery)); return Resp; }
		if (Action.Equals(TEXT("set_active_schematic"), ESearchCase::IgnoreCase))
		{
			const bool bOk = Mgr->SetActiveSchematic(Schem);
			Resp->SetBoolField(TEXT("ok"), bOk);
		}
		else
		{
			Mgr->GiveAccessToSchematic(Schem, Player);
			Resp->SetBoolField(TEXT("ok"), true);
		}
		Resp->SetStringField(TEXT("schematic"), UFGSchematic::GetSchematicDisplayName(Schem).ToString());
		Resp->SetStringField(TEXT("class"), Schem->GetName());
		return Resp;
	}

	if (Action.Equals(TEXT("launch_pod"), ESearchCase::IgnoreCase))
	{
		AFGSchematicManager* Mgr = AFGSchematicManager::Get(World);
		if (!Mgr) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("SchematicManager unavailable")); return Resp; }
		Mgr->LaunchShip(Player);
		Resp->SetBoolField(TEXT("ok"), true);
		return Resp;
	}

	if (Action.Equals(TEXT("set_game_phase"), ESearchCase::IgnoreCase))
	{
		AFGGamePhaseManager* PM = AFGGamePhaseManager::Get(World);
		if (!PM) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("GamePhaseManager unavailable")); return Resp; }
		const bool bOk = PM->SetGamePhaseFromGamePhaseIndex(PhaseIndex);
		Resp->SetBoolField(TEXT("ok"), bOk);
		Resp->SetNumberField(TEXT("phaseIndex"), PhaseIndex);
		return Resp;
	}

	if (Action.Equals(TEXT("payoff_phase"), ESearchCase::IgnoreCase))
	{
		AFGGamePhaseManager* PM = AFGGamePhaseManager::Get(World);
		if (!PM) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("GamePhaseManager unavailable")); return Resp; }
		TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemName);
		if (!Desc) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Item not found: %s"), *ItemName)); return Resp; }
		const int32 Paid = PM->PayOffOnTargetGamePhase(FItemAmount(Desc, FMath::Max(1, Amount)));
		Resp->SetBoolField(TEXT("ok"), Paid > 0);
		Resp->SetNumberField(TEXT("paid"), Paid);
		return Resp;
	}

	Resp->SetBoolField(TEXT("ok"), false);
	Resp->SetStringField(TEXT("error"), TEXT("Unknown action (set_active_schematic, unlock_schematic, launch_pod, set_game_phase, payoff_phase)"));
	return Resp;
}

// ============================================================================
// 30) POWER GENERATORS, UNPOWERED MACHINES & WIRES DIAGNOSTICS
// ============================================================================
static TSharedPtr<FJsonObject> BuildPowerDiagnosticsJson(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	bool bIncludeWires, bool bDisconnectWires, int32 Limit)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	auto CountInv = [](UFGInventoryComponent* Inv) -> int32
	{
		if (!IsValid(Inv)) return 0;
		int32 Sum = 0;
		for (int32 i = 0; i < Inv->GetSizeLinear(); ++i)
		{
			FInventoryStack St;
			if (Inv->GetStackFromIndex(i, St) && St.HasItems()) Sum += St.NumItems;
		}
		return Sum;
	};

	const float R2 = RadiusCm * RadiusCm;
	TArray<TSharedPtr<FJsonValue>> GenArr;
	for (TActorIterator<AFGBuildableGenerator> It(World); It; ++It)
	{
		AFGBuildableGenerator* G = *It;
		if (!IsValid(G)) continue;
		const FVector Loc = G->GetActorLocation();
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, CenterCm) > R2) continue;
		if (GenArr.Num() >= Limit) break;

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), G->GetName());
		Obj->SetStringField(TEXT("class"), G->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetNumberField(TEXT("powerCapacityMW"), G->GetPowerProductionCapacity());
		Obj->SetNumberField(TEXT("loadPct"), G->GetLoadPercentage());
		Obj->SetBoolField(TEXT("isProducing"), G->IsProducing());
		Obj->SetBoolField(TEXT("isPaused"), G->IsProductionPaused());
		if (AFGBuildableGeneratorFuel* GF = Cast<AFGBuildableGeneratorFuel>(G))
		{
			TSubclassOf<UFGItemDescriptor> FuelCls = GF->GetCurrentFuelClass();
			Obj->SetStringField(TEXT("fuel"), FuelCls ? UFGItemDescriptor::GetItemName(FuelCls).ToString() : TEXT("None"));
			Obj->SetNumberField(TEXT("fuelItems"), CountInv(GF->GetFuelInventory()));
			Obj->SetNumberField(TEXT("supplementalAmount"), GF->GetSupplementalAmount());
		}
		if (AFGBuildableGeneratorNuclear* GN = Cast<AFGBuildableGeneratorNuclear>(G))
		{
			Obj->SetNumberField(TEXT("nuclearWasteItems"), CountInv(GN->GetWasteInventory()));
		}
		GenArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	TArray<TSharedPtr<FJsonValue>> UnpoweredArr;
	int32 UnpoweredTotal = 0;
	for (TActorIterator<AFGBuildableFactory> It(World); It; ++It)
	{
		AFGBuildableFactory* F = *It;
		if (!IsValid(F) || F->HasPower()) continue;
		const FVector Loc = F->GetActorLocation();
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, CenterCm) > R2) continue;
		UnpoweredTotal++;
		if (UnpoweredArr.Num() >= Limit) continue;
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), F->GetName());
		Obj->SetStringField(TEXT("class"), F->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		UnpoweredArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("generatorCount"), GenArr.Num());
	Resp->SetArrayField(TEXT("generators"), GenArr);
	Resp->SetNumberField(TEXT("unpoweredCount"), UnpoweredTotal);
	Resp->SetArrayField(TEXT("unpoweredMachines"), UnpoweredArr);

	if (bIncludeWires || bDisconnectWires)
	{
		TArray<TSharedPtr<FJsonValue>> WireArr;
		int32 Disconnected = 0;
		TArray<AFGBuildableWire*> ToDisconnect;
		for (TActorIterator<AFGBuildableWire> It(World); It; ++It)
		{
			AFGBuildableWire* WActor = *It;
			if (!IsValid(WActor)) continue;
			const FVector P0 = WActor->GetConnectionLocation(0);
			const FVector P1 = WActor->GetConnectionLocation(1);
			if (RadiusCm > 0.0f && FVector::DistSquared(P0, CenterCm) > R2 && FVector::DistSquared(P1, CenterCm) > R2) continue;
			if (bDisconnectWires)
			{
				ToDisconnect.Add(WActor);
			}
			else if (WireArr.Num() < Limit)
			{
				TSharedPtr<FJsonObject> WObj = MakeShareable(new FJsonObject());
				WObj->SetStringField(TEXT("name"), WActor->GetName());
				WObj->SetNumberField(TEXT("x0"), P0.X / 100.0);
				WObj->SetNumberField(TEXT("y0"), P0.Y / 100.0);
				WObj->SetNumberField(TEXT("z0"), P0.Z / 100.0);
				WObj->SetNumberField(TEXT("x1"), P1.X / 100.0);
				WObj->SetNumberField(TEXT("y1"), P1.Y / 100.0);
				WObj->SetNumberField(TEXT("z1"), P1.Z / 100.0);
				WireArr.Add(MakeShareable(new FJsonValueObject(WObj)));
			}
		}
		for (AFGBuildableWire* WActor : ToDisconnect)
		{
			if (!IsValid(WActor)) continue;
			WActor->Disconnect();
			WActor->Destroy();
			Disconnected++;
		}
		if (bDisconnectWires) Resp->SetNumberField(TEXT("disconnectedWires"), Disconnected);
		else Resp->SetArrayField(TEXT("wires"), WireArr);
	}
	return Resp;
}

// ============================================================================
// 31) CONVEYOR BELT ITEM & JAM INSPECTION
// ============================================================================
static TSharedPtr<FJsonObject> InspectBeltsInRegion(
	UWorld* World, const FVector& CenterCm, float RadiusCm,
	float ZMinCm, float ZMaxCm, bool bUseZ, bool bOnlyMixed, int32 Limit)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;
	int32 TotalBelts = 0, MixedBelts = 0, EmptyBelts = 0;
	TArray<TSharedPtr<FJsonValue>> Arr;

	for (TActorIterator<AFGBuildableConveyorBase> It(World); It; ++It)
	{
		AFGBuildableConveyorBase* Belt = *It;
		if (!IsValid(Belt)) continue;
		const FVector Loc = Belt->GetActorLocation();
		if (bUseZ && (Loc.Z < ZMinCm || Loc.Z > ZMaxCm)) continue;
		if (FVector::DistSquared(Loc, CenterCm) > R2) continue;

		TotalBelts++;
		TMap<FString, int32> ItemCounts;
		int32 ItemTotal = 0;
		if (AFGConveyorChainActor* Chain = Belt->GetConveyorChainActor())
		{
			TArray<FConveyorBeltItem*> Items;
			Chain->GetItemsForSegment(Belt, Items);
			for (FConveyorBeltItem* ItPtr : Items)
			{
				if (!ItPtr) continue;
				TSubclassOf<UFGItemDescriptor> Cls = ItPtr->Item.GetItemClass();
				const FString Name = Cls ? UFGItemDescriptor::GetItemName(Cls).ToString() : TEXT("Unknown");
				ItemCounts.FindOrAdd(Name)++;
				ItemTotal++;
			}
		}

		const bool bMixed = ItemCounts.Num() > 1;
		if (bMixed) MixedBelts++;
		if (ItemTotal == 0) EmptyBelts++;
		if (bOnlyMixed && !bMixed) continue;
		if (Arr.Num() >= Limit) continue;

		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), Belt->GetName());
		Obj->SetStringField(TEXT("class"), Belt->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetNumberField(TEXT("itemCount"), ItemTotal);
		Obj->SetBoolField(TEXT("isMixed"), bMixed);
		TSharedPtr<FJsonObject> CountsObj = MakeShareable(new FJsonObject());
		for (const auto& KV : ItemCounts) CountsObj->SetNumberField(KV.Key, KV.Value);
		Obj->SetObjectField(TEXT("items"), CountsObj);
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("totalBelts"), TotalBelts);
	Resp->SetNumberField(TEXT("mixedBelts"), MixedBelts);
	Resp->SetNumberField(TEXT("emptyBelts"), EmptyBelts);
	Resp->SetArrayField(TEXT("belts"), Arr);
	return Resp;
}

// ============================================================================
// 32) 1.0 PORTALS & SATELLITES
// ============================================================================
static TSharedPtr<FJsonObject> HandlePortalsRequest(
	UWorld* World, const FString& Action, const FString& PortalQuery,
	const FString& TargetQuery, const FString& NewName)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	auto FindPortal = [&](const FString& Q) -> AFGBuildablePortalBase*
	{
		if (Q.IsEmpty()) return nullptr;
		for (TActorIterator<AFGBuildablePortalBase> It(World); It; ++It)
		{
			AFGBuildablePortalBase* P = *It;
			if (!IsValid(P)) continue;
			if (P->GetName().Equals(Q, ESearchCase::IgnoreCase) ||
				P->GetPortalName().ToString().Equals(Q, ESearchCase::IgnoreCase) ||
				P->GetPortalName().ToString().Contains(Q, ESearchCase::IgnoreCase))
			{
				return P;
			}
		}
		return nullptr;
	};

	if (Action.Equals(TEXT("rename"), ESearchCase::IgnoreCase))
	{
		AFGBuildablePortalBase* P = FindPortal(PortalQuery);
		if (!P) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Portal not found")); return Resp; }
		P->SetPortalName(FText::FromString(NewName));
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetStringField(TEXT("portalName"), P->GetPortalName().ToString());
		return Resp;
	}
	if (Action.Equals(TEXT("link"), ESearchCase::IgnoreCase))
	{
		AFGBuildablePortalBase* A = FindPortal(PortalQuery);
		AFGBuildablePortalBase* B = FindPortal(TargetQuery);
		if (!A || !B) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Portal or target satellite not found")); return Resp; }
		A->MakeLinkToPortal(B);
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetStringField(TEXT("portal"), A->GetPortalName().ToString());
		Resp->SetStringField(TEXT("linkedTo"), B->GetPortalName().ToString());
		return Resp;
	}
	if (Action.Equals(TEXT("disconnect"), ESearchCase::IgnoreCase))
	{
		AFGBuildablePortalBase* P = FindPortal(PortalQuery);
		if (!P) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Portal not found")); return Resp; }
		P->DisconnectLinkedPortal();
		Resp->SetBoolField(TEXT("ok"), true);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGBuildablePortalBase> It(World); It; ++It)
	{
		AFGBuildablePortalBase* P = *It;
		if (!IsValid(P)) continue;
		const FVector Loc = P->GetActorLocation();
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("actor"), P->GetName());
		Obj->SetStringField(TEXT("portalName"), P->GetPortalName().ToString());
		Obj->SetBoolField(TEXT("isMainPortal"), P->IsA<AFGBuildablePortal>());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		AFGBuildablePortalBase* Linked = P->GetLinkedPortal();
		Obj->SetStringField(TEXT("linkedPortal"), IsValid(Linked) ? Linked->GetPortalName().ToString() : TEXT(""));
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("count"), Arr.Num());
	Resp->SetArrayField(TEXT("portals"), Arr);
	return Resp;
}

// ============================================================================
// 33) LIGHTS & LIGHT CONTROL PANELS
// ============================================================================
static TSharedPtr<FJsonObject> HandleLightsRequest(
	UWorld* World, const FString& Action, const FVector& CenterCm, float RadiusCm,
	bool bHasEnabled, bool bEnabled,
	bool bHasColorSlot, int32 ColorSlot,
	bool bHasIntensity, float Intensity,
	bool bHasNightOnly, bool bNightOnly)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;
	if (Action.Equals(TEXT("set"), ESearchCase::IgnoreCase))
	{
		int32 PanelsUpdated = 0, LightsUpdated = 0;
		for (TActorIterator<AFGBuildableLightsControlPanel> It(World); It; ++It)
		{
			AFGBuildableLightsControlPanel* Panel = *It;
			if (!IsValid(Panel)) continue;
			if (RadiusCm > 0.0f && FVector::DistSquared(Panel->GetActorLocation(), CenterCm) > R2) continue;
			if (bHasEnabled) Panel->SetLightEnabled(bEnabled);
			if (bHasColorSlot || bHasIntensity || bHasNightOnly)
			{
				FLightSourceControlData Data = Panel->GetLightControlData();
				if (bHasColorSlot) Data.ColorSlotIndex = ColorSlot;
				if (bHasIntensity) Data.Intensity = Intensity;
				if (bHasNightOnly) Data.IsTimeOfDayAware = bNightOnly;
				Panel->SetLightControlData(Data);
			}
			PanelsUpdated++;
		}
		for (TActorIterator<AFGBuildableLightSource> It(World); It; ++It)
		{
			AFGBuildableLightSource* Light = *It;
			if (!IsValid(Light)) continue;
			if (RadiusCm > 0.0f && FVector::DistSquared(Light->GetActorLocation(), CenterCm) > R2) continue;
			if (bHasEnabled) Light->SetLightEnabled(bEnabled);
			if (bHasColorSlot || bHasIntensity || bHasNightOnly)
			{
				FLightSourceControlData Data = Light->GetLightControlData();
				if (bHasColorSlot) Data.ColorSlotIndex = ColorSlot;
				if (bHasIntensity) Data.Intensity = Intensity;
				if (bHasNightOnly) Data.IsTimeOfDayAware = bNightOnly;
				Light->SetLightControlData(Data);
			}
			LightsUpdated++;
		}
		Resp->SetBoolField(TEXT("ok"), (PanelsUpdated + LightsUpdated) > 0);
		Resp->SetNumberField(TEXT("panelsUpdated"), PanelsUpdated);
		Resp->SetNumberField(TEXT("lightsUpdated"), LightsUpdated);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> PanelArr;
	for (TActorIterator<AFGBuildableLightsControlPanel> It(World); It; ++It)
	{
		AFGBuildableLightsControlPanel* Panel = *It;
		if (!IsValid(Panel)) continue;
		const FVector Loc = Panel->GetActorLocation();
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, CenterCm) > R2) continue;
		const FLightSourceControlData Data = Panel->GetLightControlData();
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), Panel->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetBoolField(TEXT("isEnabled"), Panel->IsLightEnabled());
		Obj->SetNumberField(TEXT("colorSlot"), Data.ColorSlotIndex);
		Obj->SetNumberField(TEXT("intensity"), Data.Intensity);
		Obj->SetBoolField(TEXT("nightOnly"), Data.IsTimeOfDayAware);
		PanelArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("panelCount"), PanelArr.Num());
	Resp->SetArrayField(TEXT("panels"), PanelArr);
	return Resp;
}

// ============================================================================
// 34) WHEELED VEHICLE UNSTUCK / AUTOPILOT RESET
// ============================================================================
static TSharedPtr<FJsonObject> HandleVehicleControl(
	UWorld* World, const FString& VehicleName, const FString& Action,
	const FVector& SearchCenterCm, float SearchRadiusCm,
	bool bHasTarget, const FVector& TargetCm)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGWheeledVehicle* Target = nullptr;
	float BestDistSq = SearchRadiusCm * SearchRadiusCm;
	for (TActorIterator<AFGWheeledVehicle> It(World); It; ++It)
	{
		AFGWheeledVehicle* V = *It;
		if (!IsValid(V)) continue;
		if (!VehicleName.IsEmpty())
		{
			if (V->GetName().Equals(VehicleName, ESearchCase::IgnoreCase) || V->GetName().Contains(VehicleName, ESearchCase::IgnoreCase))
			{
				Target = V;
				break;
			}
		}
		else
		{
			const float D2 = FVector::DistSquared(V->GetActorLocation(), SearchCenterCm);
			if (D2 < BestDistSq) { BestDistSq = D2; Target = V; }
		}
	}
	if (!Target) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Wheeled vehicle not found")); return Resp; }

	if (Action.Equals(TEXT("unstuck"), ESearchCase::IgnoreCase) || Action.Equals(TEXT("teleport"), ESearchCase::IgnoreCase))
	{
		const FVector Dest = bHasTarget ? TargetCm : (Target->GetActorLocation() + FVector(0.0f, 0.0f, 250.0f));
		const FRotator Upright(0.0f, Target->GetActorRotation().Yaw, 0.0f);
		Target->SetActorLocationAndRotation(Dest, Upright, false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (UFGVehicleAutopilotComponent* AP = Target->GetVehicleAutopilotComponent())
	{
		AP->ResetAutopilotStateOnServer();
	}

	const FVector NewLoc = Target->GetActorLocation();
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetStringField(TEXT("vehicle"), Target->GetName());
	Resp->SetNumberField(TEXT("x"), NewLoc.X / 100.0);
	Resp->SetNumberField(TEXT("y"), NewLoc.Y / 100.0);
	Resp->SetNumberField(TEXT("z"), NewLoc.Z / 100.0);
	return Resp;
}

// ============================================================================
// 35) DIMENSIONAL DEPOT TRANSFER & PLAYER INVENTORY / EQUIPMENT
// ============================================================================
static TSharedPtr<FJsonObject> HandleDepotTransfer(
	UWorld* World, const FString& Action, const FString& ItemName, int32 Count, int32 PlayerSlotIndex)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGCentralStorageSubsystem* Central = AFGCentralStorageSubsystem::Get(World);
	if (!Central) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("CentralStorageSubsystem unavailable")); return Resp; }

	APlayerController* PC = World->GetFirstPlayerController();
	AFGCharacterPlayer* Player = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
	UFGInventoryComponent* PlayerInv = Player ? Player->GetInventory() : nullptr;

	if (Action.Equals(TEXT("withdraw"), ESearchCase::IgnoreCase))
	{
		TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemName);
		if (!Desc) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Item not found: %s"), *ItemName)); return Resp; }
		const int32 Removed = Central->TryRemoveItemsFromCentralStorage(Desc, FMath::Max(1, Count));
		int32 AddedToPlayer = 0;
		if (Removed > 0 && IsValid(PlayerInv))
		{
			AddedToPlayer = PlayerInv->AddStack(FInventoryStack(Removed, Desc), true);
		}
		Resp->SetBoolField(TEXT("ok"), Removed > 0);
		Resp->SetStringField(TEXT("item"), UFGItemDescriptor::GetItemName(Desc).ToString());
		Resp->SetNumberField(TEXT("withdrawn"), Removed);
		Resp->SetNumberField(TEXT("addedToPlayer"), AddedToPlayer);
		return Resp;
	}
	if (Action.Equals(TEXT("upload"), ESearchCase::IgnoreCase))
	{
		if (!IsValid(PlayerInv)) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Player inventory unavailable")); return Resp; }
		const bool bOk = Central->UploadItemFromInventoryToCentralStorage(PlayerInv, PlayerSlotIndex);
		Resp->SetBoolField(TEXT("ok"), bOk);
		Resp->SetNumberField(TEXT("slotIndex"), PlayerSlotIndex);
		return Resp;
	}

	Resp->SetBoolField(TEXT("ok"), false);
	Resp->SetStringField(TEXT("error"), TEXT("Unknown action (use withdraw or upload)"));
	return Resp;
}

static TSharedPtr<FJsonObject> HandlePlayerInventory(
	UWorld* World, const FString& Action, const FString& ItemName, int32 Count)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	APlayerController* PC = World->GetFirstPlayerController();
	AFGCharacterPlayer* Player = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
	UFGInventoryComponent* Inv = Player ? Player->GetInventory() : nullptr;
	if (!IsValid(Inv)) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Player inventory unavailable")); return Resp; }

	if (Action.Equals(TEXT("add"), ESearchCase::IgnoreCase) || Action.Equals(TEXT("remove"), ESearchCase::IgnoreCase))
	{
		TSubclassOf<UFGItemDescriptor> Desc = FindItemDescriptorByName(ItemName);
		if (!Desc) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Item not found: %s"), *ItemName)); return Resp; }
		if (Action.Equals(TEXT("add"), ESearchCase::IgnoreCase))
		{
			const int32 Added = Inv->AddStack(FInventoryStack(FMath::Max(1, Count), Desc), true);
			Resp->SetBoolField(TEXT("ok"), Added > 0);
			Resp->SetNumberField(TEXT("added"), Added);
		}
		else
		{
			Inv->Remove(Desc, FMath::Max(1, Count));
			Resp->SetBoolField(TEXT("ok"), true);
			Resp->SetNumberField(TEXT("removed"), Count);
		}
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> SlotsArr;
	for (int32 i = 0; i < Inv->GetSizeLinear(); ++i)
	{
		FInventoryStack St;
		if (Inv->GetStackFromIndex(i, St) && St.HasItems())
		{
			TSubclassOf<UFGItemDescriptor> Cls = St.Item.GetItemClass();
			TSharedPtr<FJsonObject> SObj = MakeShareable(new FJsonObject());
			SObj->SetNumberField(TEXT("slot"), i);
			SObj->SetStringField(TEXT("item"), Cls ? UFGItemDescriptor::GetItemName(Cls).ToString() : TEXT("Unknown"));
			SObj->SetNumberField(TEXT("count"), St.NumItems);
			SlotsArr.Add(MakeShareable(new FJsonValueObject(SObj)));
		}
	}

	auto ReadEquip = [&](EEquipmentSlot Slot, const TCHAR* SlotLabel)
	{
		TSharedPtr<FJsonObject> EObj = MakeShareable(new FJsonObject());
		EObj->SetStringField(TEXT("slot"), SlotLabel);
		if (UFGInventoryComponentEquipment* EqInv = Player->GetEquipmentSlot(Slot))
		{
			FInventoryStack St;
			if (EqInv->GetSizeLinear() > 0 && EqInv->GetStackFromIndex(0, St) && St.HasItems())
			{
				TSubclassOf<UFGItemDescriptor> Cls = St.Item.GetItemClass();
				EObj->SetStringField(TEXT("item"), Cls ? UFGItemDescriptor::GetItemName(Cls).ToString() : TEXT("Unknown"));
			}
		}
		return EObj;
	};
	TArray<TSharedPtr<FJsonValue>> EquipArr;
	EquipArr.Add(MakeShareable(new FJsonValueObject(ReadEquip(EEquipmentSlot::ES_ARMS, TEXT("arms")))));
	EquipArr.Add(MakeShareable(new FJsonValueObject(ReadEquip(EEquipmentSlot::ES_BACK, TEXT("back")))));
	EquipArr.Add(MakeShareable(new FJsonValueObject(ReadEquip(EEquipmentSlot::ES_HEAD, TEXT("head")))));
	EquipArr.Add(MakeShareable(new FJsonValueObject(ReadEquip(EEquipmentSlot::ES_BODY, TEXT("body")))));
	EquipArr.Add(MakeShareable(new FJsonValueObject(ReadEquip(EEquipmentSlot::ES_LEGS, TEXT("legs")))));

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("totalSlots"), Inv->GetSizeLinear());
	Resp->SetArrayField(TEXT("items"), SlotsArr);
	Resp->SetArrayField(TEXT("equipment"), EquipArr);
	return Resp;
}

// ============================================================================
// 36) MAP MARKERS, RADAR TOWERS & TIME OF DAY
// ============================================================================
static TSharedPtr<FJsonObject> HandleMapMarkers(
	UWorld* World, const FString& Action, const FString& Name, const FString& Category,
	const FVector& LocCm, const FLinearColor& Color, int32 IconID)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGMapManager* MapMgr = AFGMapManager::Get(World);
	if (!MapMgr) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("MapManager unavailable")); return Resp; }

	if (Action.Equals(TEXT("add"), ESearchCase::IgnoreCase))
	{
		FMapMarker NewM;
		NewM.MarkerGUID = FGuid::NewGuid();
		NewM.Location = LocCm;
		NewM.Name = Name.IsEmpty() ? TEXT("Marker") : Name;
		NewM.CategoryName = Category;
		NewM.Color = Color;
		NewM.IconID = IconID;
		NewM.Scale = 1.0f;
		NewM.CompassViewDistance = ECompassViewDistance::CVD_Far;
		FMapMarker OutM;
		const bool bOk = MapMgr->AddNewMapMarker(NewM, OutM);
		Resp->SetBoolField(TEXT("ok"), bOk);
		Resp->SetStringField(TEXT("guid"), OutM.MarkerGUID.ToString());
		Resp->SetStringField(TEXT("name"), OutM.Name);
		return Resp;
	}
	if (Action.Equals(TEXT("remove"), ESearchCase::IgnoreCase))
	{
		TArray<FMapMarker> Markers;
		MapMgr->GetMapMarkers(Markers);
		int32 Removed = 0;
		for (const FMapMarker& M : Markers)
		{
			if ((!Name.IsEmpty() && (M.Name.Equals(Name, ESearchCase::IgnoreCase) || M.MarkerGUID.ToString().Equals(Name, ESearchCase::IgnoreCase))))
			{
				MapMgr->RemoveMapMarker(M);
				Removed++;
			}
		}
		Resp->SetBoolField(TEXT("ok"), Removed > 0);
		Resp->SetNumberField(TEXT("removed"), Removed);
		return Resp;
	}

	TArray<FMapMarker> Markers;
	MapMgr->GetMapMarkers(Markers);
	TArray<TSharedPtr<FJsonValue>> Arr;
	for (const FMapMarker& M : Markers)
	{
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("guid"), M.MarkerGUID.ToString());
		Obj->SetStringField(TEXT("name"), M.Name);
		Obj->SetStringField(TEXT("category"), M.CategoryName);
		Obj->SetNumberField(TEXT("x"), M.Location.X / 100.0);
		Obj->SetNumberField(TEXT("y"), M.Location.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), M.Location.Z / 100.0);
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("count"), Arr.Num());
	Resp->SetArrayField(TEXT("markers"), Arr);
	return Resp;
}

static TSharedPtr<FJsonObject> BuildRadarTowersJson(UWorld* World)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGBuildableRadarTower> It(World); It; ++It)
	{
		AFGBuildableRadarTower* R = *It;
		if (!IsValid(R)) continue;
		const FVector Loc = R->GetActorLocation();
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), R->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetNumberField(TEXT("revealRadiusM"), R->GetRevealRadius() / 100.0);
		Obj->SetBoolField(TEXT("hasPower"), R->HasPower());
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("count"), Arr.Num());
	Resp->SetArrayField(TEXT("radarTowers"), Arr);
	return Resp;
}

static TSharedPtr<FJsonObject> HandleTimeOfDay(UWorld* World, bool bSetHours, float Hours)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGTimeOfDaySubsystem* TOD = AFGTimeOfDaySubsystem::Get(World);
	if (!TOD) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("TimeOfDaySubsystem unavailable")); return Resp; }

	if (bSetHours)
	{
		const float ClampedHours = FMath::Fmod(FMath::Max(0.0f, Hours), 24.0f);
		TOD->SetDaySeconds(ClampedHours * 3600.0f);
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("hours"), TOD->GetTimeOfDayHours());
	Resp->SetNumberField(TEXT("daySeconds"), TOD->GetDaySeconds());
	Resp->SetNumberField(TEXT("normalized"), TOD->GetNormalizedTimeOfDay());
	return Resp;
}

// ============================================================================
// 37) MAM RESEARCH & HARD DRIVES
// ============================================================================
static TSharedPtr<FJsonObject> HandleMamResearch(
	UWorld* World, const FString& Action, int32 DriveIndex, const FString& SchematicQuery)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGResearchManager* RM = AFGResearchManager::Get(World);
	if (!RM) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("ResearchManager unavailable")); return Resp; }

	TArray<UFGHardDrive*> Drives;
	RM->GetUnclaimedHardDrives(Drives);

	if (Action.Equals(TEXT("claim_hard_drive"), ESearchCase::IgnoreCase))
	{
		if (!Drives.IsValidIndex(DriveIndex) || !IsValid(Drives[DriveIndex]))
		{
			Resp->SetBoolField(TEXT("ok"), false);
			Resp->SetStringField(TEXT("error"), TEXT("Invalid drive_index"));
			return Resp;
		}
		TArray<TSubclassOf<UFGSchematic>> Schems;
		Drives[DriveIndex]->GetSchematics(Schems);
		TSubclassOf<UFGSchematic> Chosen = nullptr;
		for (auto& S : Schems)
		{
			if (!S) continue;
			const FString DName = UFGSchematic::GetSchematicDisplayName(S).ToString();
			if (SchematicQuery.IsEmpty() || DName.Contains(SchematicQuery, ESearchCase::IgnoreCase) || S->GetName().Contains(SchematicQuery, ESearchCase::IgnoreCase))
			{
				Chosen = S;
				break;
			}
		}
		if (!Chosen) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Matching schematic not found on hard drive")); return Resp; }
		AFGPlayerController* FGPC = Cast<AFGPlayerController>(World->GetFirstPlayerController());
		RM->ClaimHardDrive(FGPC, Drives[DriveIndex], Chosen);
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetStringField(TEXT("claimed"), UFGSchematic::GetSchematicDisplayName(Chosen).ToString());
		return Resp;
	}

	TArray<TSubclassOf<UFGResearchTree>> Trees;
	RM->GetAllResearchTrees(Trees);
	TArray<TSharedPtr<FJsonValue>> TreeArr;
	for (auto& T : Trees)
	{
		if (T) TreeArr.Add(MakeShareable(new FJsonValueString(T->GetName())));
	}

	TArray<TSharedPtr<FJsonValue>> DriveArr;
	for (int32 i = 0; i < Drives.Num(); ++i)
	{
		if (!IsValid(Drives[i])) continue;
		TSharedPtr<FJsonObject> DObj = MakeShareable(new FJsonObject());
		DObj->SetNumberField(TEXT("index"), i);
		TArray<TSubclassOf<UFGSchematic>> Schems;
		Drives[i]->GetSchematics(Schems);
		TArray<TSharedPtr<FJsonValue>> Opts;
		for (auto& S : Schems)
		{
			if (S) Opts.Add(MakeShareable(new FJsonValueString(UFGSchematic::GetSchematicDisplayName(S).ToString())));
		}
		DObj->SetArrayField(TEXT("options"), Opts);
		DriveArr.Add(MakeShareable(new FJsonValueObject(DObj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("treeCount"), TreeArr.Num());
	Resp->SetArrayField(TEXT("researchTrees"), TreeArr);
	Resp->SetNumberField(TEXT("unclaimedHardDrives"), DriveArr.Num());
	Resp->SetArrayField(TEXT("hardDrives"), DriveArr);
	return Resp;
}

// ============================================================================
// 38) AWESOME SINK POINTS & SHOP
// ============================================================================
static TSharedPtr<FJsonObject> HandleAwesomeSink(
	UWorld* World, const FString& Action, const FString& SchematicQuery)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGResourceSinkSubsystem* Sink = AFGResourceSinkSubsystem::Get(World);
	if (!Sink) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("ResourceSinkSubsystem unavailable")); return Resp; }

	if (Action.Equals(TEXT("unlock_shop_schematic"), ESearchCase::IgnoreCase))
	{
		return HandleProgressionAction(World, TEXT("unlock_schematic"), SchematicQuery, 0, TEXT(""), 0);
	}
	if (Action.Equals(TEXT("unlock_all"), ESearchCase::IgnoreCase))
	{
		if (AFGGameRulesSubsystem* GR = AFGGameRulesSubsystem::Get(World))
		{
			GR->UnlockAllResourceSinkSchematics();
			Resp->SetBoolField(TEXT("ok"), true);
			return Resp;
		}
	}

	TArray<int32> Hist = Sink->GetGlobalPointHistory(EResourceSinkTrack::RST_Default);
	const int32 LastPPM = Hist.Num() > 0 ? Hist.Last() : 0;

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("coupons"), Sink->GetNumCoupons());
	Resp->SetNumberField(TEXT("pointsToNextCouponDefault"), static_cast<double>(Sink->GetNumPointsToNextCoupon(EResourceSinkTrack::RST_Default)));
	Resp->SetNumberField(TEXT("pointsToNextCouponExploration"), static_cast<double>(Sink->GetNumPointsToNextCoupon(EResourceSinkTrack::RST_Exploration)));
	Resp->SetNumberField(TEXT("recentPointsPerMin"), LastPPM);
	return Resp;
}

// ============================================================================
// 39) WORLD COLLECTIBLES (SLUGS, SPHERES, SOMERSLOOPS, DROP PODS)
// ============================================================================
static TSharedPtr<FJsonObject> FindWorldCollectibles(
	UWorld* World, const FVector& CenterCm, const FString& TypeFilter, int32 Limit)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	struct FEntry { double DistM; FString Kind; FString Name; FVector Loc; };
	TArray<FEntry> Entries;

	const bool bWantPods = TypeFilter.IsEmpty() || TypeFilter.Equals(TEXT("all"), ESearchCase::IgnoreCase) || TypeFilter.Contains(TEXT("pod"), ESearchCase::IgnoreCase) || TypeFilter.Contains(TEXT("crash"), ESearchCase::IgnoreCase);
	const bool bWantPickups = TypeFilter.IsEmpty() || TypeFilter.Equals(TEXT("all"), ESearchCase::IgnoreCase) || !bWantPods;

	if (bWantPickups)
	{
		for (TActorIterator<AFGItemPickup> It(World); It; ++It)
		{
			AFGItemPickup* P = *It;
			if (!IsValid(P) || P->IsPickedUp()) continue;
			TSubclassOf<UFGItemDescriptor> Cls = P->GetPickupItemClass();
			const FString CName = Cls ? Cls->GetName() : P->GetClass()->GetName();
			const FString DName = Cls ? UFGItemDescriptor::GetItemName(Cls).ToString() : CName;
			FString Kind = TEXT("other");
			if (CName.Contains(TEXT("Crystal"), ESearchCase::IgnoreCase) || DName.Contains(TEXT("Slug"), ESearchCase::IgnoreCase)) Kind = TEXT("slug");
			else if (CName.Contains(TEXT("WAT2"), ESearchCase::IgnoreCase) || DName.Contains(TEXT("Mercer"), ESearchCase::IgnoreCase)) Kind = TEXT("sphere");
			else if (CName.Contains(TEXT("WAT1"), ESearchCase::IgnoreCase) || DName.Contains(TEXT("Somersloop"), ESearchCase::IgnoreCase)) Kind = TEXT("somersloop");
			else continue; // skip mundane leaves/berries

			if (!TypeFilter.IsEmpty() && !TypeFilter.Equals(TEXT("all"), ESearchCase::IgnoreCase) && !Kind.Contains(TypeFilter, ESearchCase::IgnoreCase)) continue;
			const FVector Loc = P->GetActorLocation();
			Entries.Add({ FVector::Dist(Loc, CenterCm) / 100.0f, Kind, DName, Loc });
		}
	}

	if (bWantPods)
	{
		for (TActorIterator<AFGDropPod> It(World); It; ++It)
		{
			AFGDropPod* Pod = *It;
			if (!IsValid(Pod) || Pod->HasBeenOpened()) continue;
			const FVector Loc = Pod->GetActorLocation();
			Entries.Add({ FVector::Dist(Loc, CenterCm) / 100.0f, TEXT("drop_pod"), Pod->GetName(), Loc });
		}
	}

	Entries.Sort([](const FEntry& A, const FEntry& B) { return A.DistM < B.DistM; });
	TArray<TSharedPtr<FJsonValue>> Arr;
	for (int32 i = 0; i < FMath::Min(Entries.Num(), Limit); ++i)
	{
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("kind"), Entries[i].Kind);
		Obj->SetStringField(TEXT("name"), Entries[i].Name);
		Obj->SetNumberField(TEXT("distanceM"), Entries[i].DistM);
		Obj->SetNumberField(TEXT("x"), Entries[i].Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Entries[i].Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Entries[i].Loc.Z / 100.0);
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}

	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("totalFound"), Entries.Num());
	Resp->SetArrayField(TEXT("collectibles"), Arr);
	return Resp;
}

// ============================================================================
// 40) GLOBAL COLOR SWATCHES & BUILDING MATERIALS
// ============================================================================
static TSharedPtr<FJsonObject> HandleSwatchesAndMaterials(
	UWorld* World, const FString& Action, int32 SlotIndex,
	const FLinearColor& Primary, const FLinearColor& Secondary,
	const FVector& CenterCm, float RadiusCm, const FString& MaterialQuery)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	AFGBuildableSubsystem* BSub = AFGBuildableSubsystem::Get(World);
	if (!BSub) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("BuildableSubsystem unavailable")); return Resp; }

	if (Action.Equals(TEXT("set_swatch"), ESearchCase::IgnoreCase))
	{
		const uint8 Idx = static_cast<uint8>(FMath::Clamp(SlotIndex, 0, 15));
		FFactoryCustomizationColorSlot SlotData = BSub->GetColorSlot_Data(Idx);
		SlotData.PrimaryColor = Primary;
		SlotData.SecondaryColor = Secondary;
		BSub->SetColorSlot_Data(Idx, SlotData);
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetNumberField(TEXT("slot"), Idx);
		return Resp;
	}

	if (Action.Equals(TEXT("set_material"), ESearchCase::IgnoreCase))
	{
		TSubclassOf<UFGFactoryCustomizationDescriptor_Material> MatCls = nullptr;
		for (TObjectIterator<UClass> It; It; ++It)
		{
			UClass* C = *It;
			if (!C || !C->IsChildOf(UFGFactoryCustomizationDescriptor_Material::StaticClass()) || C->HasAnyClassFlags(CLASS_Abstract)) continue;
			if (C->GetName().Contains(MaterialQuery, ESearchCase::IgnoreCase))
			{
				MatCls = C;
				break;
			}
		}
		if (!MatCls)
		{
			Resp->SetBoolField(TEXT("ok"), false);
			Resp->SetStringField(TEXT("error"), FString::Printf(TEXT("Material descriptor not found: %s"), *MaterialQuery));
			return Resp;
		}
		const float R2 = RadiusCm * RadiusCm;
		int32 Updated = 0;
		for (TActorIterator<AFGBuildable> It(World); It; ++It)
		{
			AFGBuildable* B = *It;
			if (!IsValid(B) || !B->Implements<UFGColorInterface>()) continue;
			if (FVector::DistSquared(B->GetActorLocation(), CenterCm) > R2) continue;
			FFactoryCustomizationData Data = IFGColorInterface::Execute_GetCustomizationData(B);
			Data.MaterialDesc = MatCls;
			IFGColorInterface::Execute_ApplyCustomizationData(B, Data);
			Updated++;
		}
		Resp->SetBoolField(TEXT("ok"), Updated > 0);
		Resp->SetStringField(TEXT("material"), MatCls->GetName());
		Resp->SetNumberField(TEXT("updated"), Updated);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (uint8 i = 0; i < 16; ++i)
	{
		const FFactoryCustomizationColorSlot& S = BSub->GetColorSlot_Data(i);
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetNumberField(TEXT("slot"), i);
		Obj->SetNumberField(TEXT("pr"), S.PrimaryColor.R);
		Obj->SetNumberField(TEXT("pg"), S.PrimaryColor.G);
		Obj->SetNumberField(TEXT("pb"), S.PrimaryColor.B);
		Obj->SetNumberField(TEXT("sr"), S.SecondaryColor.R);
		Obj->SetNumberField(TEXT("sg"), S.SecondaryColor.G);
		Obj->SetNumberField(TEXT("sb"), S.SecondaryColor.B);
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetArrayField(TEXT("swatches"), Arr);
	return Resp;
}

// ============================================================================
// 41) FLUID BUFFERS & PIPE NETWORK FLUSHING
// ============================================================================
static TSharedPtr<FJsonObject> HandleFluidBuffers(
	UWorld* World, const FString& Action, const FVector& CenterCm, float RadiusCm, int32 Limit)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;

	if (Action.Equals(TEXT("flush_buffer"), ESearchCase::IgnoreCase) || Action.Equals(TEXT("flush_network"), ESearchCase::IgnoreCase))
	{
		AFGPipeSubsystem* PipeSub = AFGPipeSubsystem::Get(World);
		if (!PipeSub) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("PipeSubsystem unavailable")); return Resp; }
		int32 Flushed = 0;
		for (TActorIterator<AFGBuildablePipeReservoir> It(World); It; ++It)
		{
			AFGBuildablePipeReservoir* Res = *It;
			if (!IsValid(Res)) continue;
			if (RadiusCm > 0.0f && FVector::DistSquared(Res->GetActorLocation(), CenterCm) > R2) continue;
			if (Action.Equals(TEXT("flush_network"), ESearchCase::IgnoreCase))
				PipeSub->FlushPipeNetworkFromIntegrant(Res);
			else
				PipeSub->FlushIntegrant(Res);
			Flushed++;
		}
		if (Flushed == 0 && Action.Equals(TEXT("flush_network"), ESearchCase::IgnoreCase))
		{
			for (TActorIterator<AFGBuildablePipeline> It(World); It; ++It)
			{
				AFGBuildablePipeline* P = *It;
				if (!IsValid(P)) continue;
				if (RadiusCm > 0.0f && FVector::DistSquared(P->GetActorLocation(), CenterCm) > R2) continue;
				PipeSub->FlushPipeNetworkFromIntegrant(P);
				Flushed++;
				break;
			}
		}
		Resp->SetBoolField(TEXT("ok"), Flushed > 0);
		Resp->SetNumberField(TEXT("flushed"), Flushed);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGBuildablePipeReservoir> It(World); It; ++It)
	{
		AFGBuildablePipeReservoir* Res = *It;
		if (!IsValid(Res)) continue;
		const FVector Loc = Res->GetActorLocation();
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, CenterCm) > R2) continue;
		if (Arr.Num() >= Limit) break;
		const float Cur = Res->GetFluidContent();
		const float Max = Res->GetFluidContentMax();
		TSubclassOf<UFGItemDescriptor> Fluid = Res->GetFluidDescriptor();
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), Res->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetStringField(TEXT("fluid"), Fluid ? UFGItemDescriptor::GetItemName(Fluid).ToString() : TEXT("None"));
		Obj->SetNumberField(TEXT("contentM3"), Cur);
		Obj->SetNumberField(TEXT("maxContentM3"), Max);
		Obj->SetNumberField(TEXT("fillPct"), Max > 0.001f ? (Cur / Max) * 100.0f : 0.0f);
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("count"), Arr.Num());
	Resp->SetArrayField(TEXT("buffers"), Arr);
	return Resp;
}

// ============================================================================
// 42) PLAYER VITALS, CREATURES & ADVANCED GAME RULES
// ============================================================================
static TSharedPtr<FJsonObject> HandlePlayerAndRules(
	UWorld* World, const FString& Action, float CreatureRadiusCm,
	bool bHasNoPower, bool bNoPower,
	bool bHasNoFuel, bool bNoFuel,
	bool bHasNoUnlockCost, bool bNoUnlockCost,
	bool bHasInstantAlt, bool bInstantAlt,
	bool bHasDisableArachnids, bool bDisableArachnids)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	APlayerController* PC = World->GetFirstPlayerController();
	AFGCharacterPlayer* Player = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;

	if (Action.Equals(TEXT("heal"), ESearchCase::IgnoreCase))
	{
		if (Player && Player->GetHealthComponent())
		{
			Player->GetHealthComponent()->Heal(Player->GetHealthComponent()->GetMaxHealth());
			Resp->SetBoolField(TEXT("ok"), true);
			Resp->SetNumberField(TEXT("health"), Player->GetHealthComponent()->GetCurrentHealth());
			return Resp;
		}
		Resp->SetBoolField(TEXT("ok"), false);
		Resp->SetStringField(TEXT("error"), TEXT("Player health component unavailable"));
		return Resp;
	}

	if (Action.Equals(TEXT("set_rules"), ESearchCase::IgnoreCase))
	{
		AFGGameRulesSubsystem* GR = AFGGameRulesSubsystem::Get(World);
		if (!GR) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("GameRulesSubsystem unavailable")); return Resp; }
		if (bHasNoPower) GR->SetNoPower(bNoPower);
		if (bHasNoFuel) GR->SetNoFuelCost(bNoFuel);
		if (bHasNoUnlockCost) GR->SetNoUnlockCost(bNoUnlockCost);
		if (bHasInstantAlt) GR->UnlockInstantAltRecipes(bInstantAlt);
		if (bHasDisableArachnids) GR->SetArachnidCreaturesDisabled(bDisableArachnids);
		Resp->SetBoolField(TEXT("ok"), true);
		return Resp;
	}

	Resp->SetBoolField(TEXT("ok"), true);
	FVector PlayerLoc = FVector::ZeroVector;
	if (Player)
	{
		PlayerLoc = Player->GetActorLocation();
		if (UFGHealthComponent* HC = Player->GetHealthComponent())
		{
			Resp->SetNumberField(TEXT("health"), HC->GetCurrentHealth());
			Resp->SetNumberField(TEXT("maxHealth"), HC->GetMaxHealth());
		}
	}
	if (AFGGameRulesSubsystem* GR = AFGGameRulesSubsystem::Get(World))
	{
		Resp->SetBoolField(TEXT("noUnlockCost"), GR->GetNoUnlockCost());
	}

	const float R2 = CreatureRadiusCm * CreatureRadiusCm;
	TArray<TSharedPtr<FJsonValue>> CreatArr;
	for (TActorIterator<AFGCreature> It(World); It; ++It)
	{
		AFGCreature* C = *It;
		if (!IsValid(C)) continue;
		const FVector Loc = C->GetActorLocation();
		if (FVector::DistSquared(Loc, PlayerLoc) > R2) continue;
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), C->GetName());
		Obj->SetStringField(TEXT("class"), C->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		Obj->SetNumberField(TEXT("distanceM"), FVector::Dist(Loc, PlayerLoc) / 100.0);
		CreatArr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetNumberField(TEXT("nearbyCreaturesCount"), CreatArr.Num());
	Resp->SetArrayField(TEXT("nearbyCreatures"), CreatArr);
	return Resp;
}

// ============================================================================
// 43) CREATURES (LIST / KILL / CLEAR)
// ============================================================================
static TSharedPtr<FJsonObject> HandleCreatures(
	UWorld* World, const FString& Action, const FVector& CenterCm, float RadiusCm,
	const FString& ClassFilter, bool bDestroy)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	const float R2 = RadiusCm * RadiusCm;
	if (Action.Equals(TEXT("kill"), ESearchCase::IgnoreCase) || Action.Equals(TEXT("clear"), ESearchCase::IgnoreCase))
	{
		int32 Affected = 0;
		TArray<AFGCreature*> Targets;
		for (TActorIterator<AFGCreature> It(World); It; ++It)
		{
			AFGCreature* C = *It;
			if (!IsValid(C)) continue;
			if (!ClassFilter.IsEmpty() && !C->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;
			if (RadiusCm > 0.0f && FVector::DistSquared(C->GetActorLocation(), CenterCm) > R2) continue;
			Targets.Add(C);
		}
		for (AFGCreature* C : Targets)
		{
			if (!IsValid(C)) continue;
			if (bDestroy)
			{
				C->Destroy();
				Affected++;
			}
			else if (UFGHealthComponent* HC = C->GetHealthComponent())
			{
				if (!HC->IsDead())
				{
					HC->Kill();
					Affected++;
				}
			}
		}
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetNumberField(TEXT("affected"), Affected);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGCreature> It(World); It; ++It)
	{
		AFGCreature* C = *It;
		if (!IsValid(C)) continue;
		if (!ClassFilter.IsEmpty() && !C->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;
		const FVector Loc = C->GetActorLocation();
		if (RadiusCm > 0.0f && FVector::DistSquared(Loc, CenterCm) > R2) continue;
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), C->GetName());
		Obj->SetStringField(TEXT("class"), C->GetClass()->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		if (UFGHealthComponent* HC = C->GetHealthComponent())
		{
			Obj->SetNumberField(TEXT("health"), HC->GetCurrentHealth());
			Obj->SetBoolField(TEXT("isDead"), HC->IsDead());
		}
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("count"), Arr.Num());
	Resp->SetArrayField(TEXT("creatures"), Arr);
	return Resp;
}

// ============================================================================
// 44) TRUCK AUTOPILOT & PATH NODES
// ============================================================================
static TSharedPtr<FJsonObject> HandleTruckAutopilot(
	UWorld* World, const FString& Action, const FString& VehicleQuery,
	const FVector& PosCm, float RadiusCm, bool bEnabled)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	if (Action.Equals(TEXT("create_path_node"), ESearchCase::IgnoreCase))
	{
		AFGVehicleSubsystem* VSub = AFGVehicleSubsystem::Get(World);
		if (!VSub) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("VehicleSubsystem unavailable")); return Resp; }
		AFGVehiclePathNode* Node = VSub->CreateNewVehiclePathNode(PosCm, nullptr);
		Resp->SetBoolField(TEXT("ok"), IsValid(Node));
		if (IsValid(Node)) Resp->SetStringField(TEXT("node"), Node->GetName());
		return Resp;
	}

	if (Action.Equals(TEXT("set_autopilot"), ESearchCase::IgnoreCase))
	{
		const float R2 = RadiusCm * RadiusCm;
		int32 Updated = 0;
		for (TActorIterator<AFGWheeledVehicle> It(World); It; ++It)
		{
			AFGWheeledVehicle* V = *It;
			if (!IsValid(V)) continue;
			bool bMatch = false;
			if (!VehicleQuery.IsEmpty())
				bMatch = V->GetName().Contains(VehicleQuery, ESearchCase::IgnoreCase);
			else
				bMatch = (RadiusCm <= 0.0f) || (FVector::DistSquared(V->GetActorLocation(), PosCm) <= R2);
			if (!bMatch) continue;
			if (AFGWheeledVehicleIdentifier* Id = V->GetVehicleIdentifier())
			{
				Id->SetAutopilotEnabled(bEnabled);
				Updated++;
			}
		}
		Resp->SetBoolField(TEXT("ok"), Updated > 0);
		Resp->SetNumberField(TEXT("updated"), Updated);
		Resp->SetBoolField(TEXT("autopilotEnabled"), bEnabled);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (TActorIterator<AFGWheeledVehicle> It(World); It; ++It)
	{
		AFGWheeledVehicle* V = *It;
		if (!IsValid(V)) continue;
		const FVector Loc = V->GetActorLocation();
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("name"), V->GetName());
		Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
		Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
		Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
		if (AFGWheeledVehicleIdentifier* Id = V->GetVehicleIdentifier())
		{
			Obj->SetBoolField(TEXT("isAutopilotEnabled"), Id->IsAutopilotEnabled());
			Obj->SetStringField(TEXT("fromNodeGuid"), Id->GetCurrentFromPathNodeGUID().ToString());
			Obj->SetStringField(TEXT("toNodeGuid"), Id->GetCurrentToPathNodeGUID().ToString());
		}
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	int32 PathNodeCount = 0;
	for (TActorIterator<AFGVehiclePathNode> It(World); It; ++It) { if (IsValid(*It)) PathNodeCount++; }
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("vehicleCount"), Arr.Num());
	Resp->SetNumberField(TEXT("pathNodeCount"), PathNodeCount);
	Resp->SetArrayField(TEXT("vehicles"), Arr);
	return Resp;
}

// ============================================================================
// 45) MULTIPLAYER / CONNECTED PLAYERS & SESSION ADMIN
// ============================================================================
static TSharedPtr<FJsonObject> HandlePlayersRequest(
	UWorld* World, const FString& Action, const FString& PlayerQuery,
	const FVector& PosCm, bool bHasYaw, float YawDeg, const FString& KickReason)
{
	TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
	if (!World) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("No active world")); return Resp; }

	auto FindPC = [&](const FString& Q) -> APlayerController*
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (!IsValid(PC)) continue;
			const FString PName = PC->PlayerState ? PC->PlayerState->GetPlayerName() : PC->GetName();
			if (Q.IsEmpty() || PName.Contains(Q, ESearchCase::IgnoreCase) || PC->GetName().Contains(Q, ESearchCase::IgnoreCase))
			{
				return PC;
			}
		}
		return nullptr;
	};

	if (Action.Equals(TEXT("teleport"), ESearchCase::IgnoreCase))
	{
		APlayerController* PC = FindPC(PlayerQuery);
		if (!PC || !PC->GetPawn()) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Player not found")); return Resp; }
		PC->GetPawn()->SetActorLocation(PosCm, false, nullptr, ETeleportType::TeleportPhysics);
		if (bHasYaw)
		{
			PC->SetControlRotation(FRotator(0.0f, YawDeg, 0.0f));
			PC->GetPawn()->SetActorRotation(FRotator(0.0f, YawDeg, 0.0f));
		}
		Resp->SetBoolField(TEXT("ok"), true);
		Resp->SetStringField(TEXT("player"), PC->PlayerState ? PC->PlayerState->GetPlayerName() : PC->GetName());
		return Resp;
	}

	if (Action.Equals(TEXT("kick"), ESearchCase::IgnoreCase))
	{
		APlayerController* PC = FindPC(PlayerQuery);
		AGameModeBase* GM = World->GetAuthGameMode();
		if (!PC || !GM || !GM->GameSession) { Resp->SetBoolField(TEXT("ok"), false); Resp->SetStringField(TEXT("error"), TEXT("Player or GameSession unavailable")); return Resp; }
		const bool bOk = GM->GameSession->KickPlayer(PC, FText::FromString(KickReason.IsEmpty() ? TEXT("Kicked by AIConsole") : KickReason));
		Resp->SetBoolField(TEXT("ok"), bOk);
		return Resp;
	}

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!IsValid(PC)) continue;
		TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
		Obj->SetStringField(TEXT("controller"), PC->GetName());
		Obj->SetStringField(TEXT("playerName"), PC->PlayerState ? PC->PlayerState->GetPlayerName() : TEXT(""));
		Obj->SetBoolField(TEXT("isLocal"), PC->IsLocalController());
		if (PC->PlayerState) Obj->SetNumberField(TEXT("pingMs"), PC->PlayerState->GetPingInMilliseconds());
		if (APawn* P = PC->GetPawn())
		{
			const FVector Loc = P->GetActorLocation();
			Obj->SetNumberField(TEXT("x"), Loc.X / 100.0);
			Obj->SetNumberField(TEXT("y"), Loc.Y / 100.0);
			Obj->SetNumberField(TEXT("z"), Loc.Z / 100.0);
			if (AFGCharacterPlayer* FGP = Cast<AFGCharacterPlayer>(P))
			{
				if (UFGHealthComponent* HC = FGP->GetHealthComponent())
				{
					Obj->SetNumberField(TEXT("health"), HC->GetCurrentHealth());
					Obj->SetNumberField(TEXT("maxHealth"), HC->GetMaxHealth());
				}
			}
		}
		Arr.Add(MakeShareable(new FJsonValueObject(Obj)));
	}
	Resp->SetBoolField(TEXT("ok"), true);
	Resp->SetNumberField(TEXT("count"), Arr.Num());
	Resp->SetArrayField(TEXT("players"), Arr);
	return Resp;
}

// ============================================================================
// 46) AI PIONEER COMPANION AVATAR & SMOOTH PLAYER MOVEMENT
// ============================================================================
struct FAiPioneerState
{
	TWeakObjectPtr<AActor> AvatarActor;
	TWeakObjectPtr<UTextRenderComponent> LabelComp;
	TWeakObjectPtr<UPointLightComponent> LightComp;
	FString Mode = TEXT("idle"); // "idle", "move", "follow"
	FString BaseName = TEXT("AI");
	FString StatusText = TEXT("Ready");
	TArray<FVector> WaypointsCm;
	float SpeedCmPerSec = 2500.0f;
	float FollowDistCm = 600.0f;
	float FollowHeightCm = 250.0f;
	float BobTime = 0.0f;
};

struct FSmoothPlayerMoveState
{
	bool bActive = false;
	bool bLookAtTarget = true;
	TArray<FVector> WaypointsCm;
	float SpeedCmPerSec = 2000.0f;
};

static FAiPioneerState GAiPioneer;
static FSmoothPlayerMoveState GPlayerMove;

static void UpdateAiPioneerLabel()
{
	if (UTextRenderComponent* Txt = GAiPioneer.LabelComp.Get())
	{
		const FString Display = GAiPioneer.StatusText.IsEmpty()
			? GAiPioneer.BaseName
			: FString::Printf(TEXT("%s\n[%s]"), *GAiPioneer.BaseName, *GAiPioneer.StatusText);
		Txt->SetText(FText::FromString(Display));
	}
}

static void DespawnAiPioneer()
{
	if (AActor* A = GAiPioneer.AvatarActor.Get())
	{
		A->Destroy();
	}
	GAiPioneer.AvatarActor.Reset();
	GAiPioneer.LabelComp.Reset();
	GAiPioneer.LightComp.Reset();
	GAiPioneer.Mode = TEXT("idle");
	GAiPioneer.WaypointsCm.Reset();
}

static bool SpawnAiPioneerAt(UWorld* World, const FVector& SpawnCm, const FString& LabelName, const FLinearColor& GlowColor, FString& OutErr)
{
	if (!World) { OutErr = TEXT("No active world"); return false; }
	DespawnAiPioneer();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags = RF_Transient;
	AActor* Avatar = World->SpawnActor<AActor>(AActor::StaticClass(), SpawnCm, FRotator::ZeroRotator, Params);
	if (!IsValid(Avatar)) { OutErr = TEXT("Failed to spawn transient avatar actor"); return false; }

	USceneComponent* Root = NewObject<USceneComponent>(Avatar, TEXT("AiPioneerRoot"));
	Root->SetMobility(EComponentMobility::Movable);
	Avatar->SetRootComponent(Root);
	Root->RegisterComponent();
	Avatar->SetActorLocation(SpawnCm);

	// Copy the live Pioneer 3P skeletal mesh, anim class, and materials from the local player
	APlayerController* PC = World->GetFirstPlayerController();
	AFGCharacterPlayer* Player = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
	USkeletalMeshComponent* SrcMesh = Player ? Player->GetMesh3P() : nullptr;

	USkeletalMeshComponent* Skel = NewObject<USkeletalMeshComponent>(Avatar, TEXT("AiPioneerMesh"));
	Skel->SetMobility(EComponentMobility::Movable);
	Skel->SetupAttachment(Root);
	Skel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (IsValid(SrcMesh))
	{
		Skel->SetSkeletalMesh(SrcMesh->GetSkeletalMeshAsset());
		const int32 NumMats = SrcMesh->GetNumMaterials();
		for (int32 i = 0; i < NumMats; ++i)
		{
			if (UMaterialInterface* Mat = SrcMesh->GetMaterial(i))
			{
				Skel->SetMaterial(i, Mat);
			}
		}
		if (SrcMesh->GetAnimClass())
		{
			Skel->SetAnimInstanceClass(SrcMesh->GetAnimClass());
		}
		// Match Pioneer mesh local offset/rotation (typically Z = -90, Yaw = -90)
		Skel->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
		Skel->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}
	Skel->RegisterComponent();

	// Subtle glow light so the AI Pioneer is easy to spot day or night
	UPointLightComponent* Light = NewObject<UPointLightComponent>(Avatar, TEXT("AiPioneerGlow"));
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	Light->SetLightColor(GlowColor);
	Light->SetIntensity(3500.0f);
	Light->SetAttenuationRadius(700.0f);
	Light->SetCastShadows(false);
	Light->RegisterComponent();

	// Overhead floating status nameplate
	UTextRenderComponent* Txt = NewObject<UTextRenderComponent>(Avatar, TEXT("AiPioneerLabel"));
	Txt->SetMobility(EComponentMobility::Movable);
	Txt->SetupAttachment(Root);
	Txt->SetRelativeLocation(FVector(0.0f, 0.0f, 135.0f));
	Txt->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	Txt->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);
	Txt->SetWorldSize(24.0f);
	Txt->SetTextRenderColor(GlowColor.ToFColor(true));
	Txt->RegisterComponent();

	GAiPioneer.AvatarActor = Avatar;
	GAiPioneer.LabelComp = Txt;
	GAiPioneer.LightComp = Light;
	GAiPioneer.BaseName = LabelName.IsEmpty() ? TEXT("AI") : LabelName;
	GAiPioneer.StatusText = TEXT("Online");
	GAiPioneer.Mode = TEXT("idle");
	GAiPioneer.WaypointsCm.Reset();
	UpdateAiPioneerLabel();
	return true;
}

static bool TickAiPioneerAndPlayerMove(float DeltaTime)
{
	UWorld* W = GetActiveGameWorld();
	if (!W) return true;
	const float Dt = FMath::Clamp(DeltaTime, 0.001f, 0.1f);

	// 1) Tick AI Pioneer companion
	if (AActor* Avatar = GAiPioneer.AvatarActor.Get())
	{
		if (Avatar->GetWorld() != W)
		{
			GAiPioneer.AvatarActor.Reset();
		}
		else
		{
			GAiPioneer.BobTime += Dt;
			FVector Loc = Avatar->GetActorLocation();
			FVector TargetLoc = Loc;
			bool bHasTarget = false;

			if (GAiPioneer.Mode == TEXT("follow"))
			{
				if (APlayerController* PC = W->GetFirstPlayerController())
				{
					if (APawn* P = PC->GetPawn())
					{
						const FVector Forward = P->GetActorForwardVector();
						const FVector Right = P->GetActorRightVector();
						TargetLoc = P->GetActorLocation() - Forward * GAiPioneer.FollowDistCm + Right * 220.0f + FVector(0.0f, 0.0f, GAiPioneer.FollowHeightCm + FMath::Sin(GAiPioneer.BobTime * 2.2f) * 22.0f);
						bHasTarget = true;
					}
				}
			}
			else if (GAiPioneer.Mode == TEXT("move") && GAiPioneer.WaypointsCm.Num() > 0)
			{
				TargetLoc = GAiPioneer.WaypointsCm[0];
				bHasTarget = true;
			}

			if (bHasTarget)
			{
				const FVector Delta = TargetLoc - Loc;
				const float Dist = Delta.Size();
				const float Step = GAiPioneer.SpeedCmPerSec * Dt;
				if (Dist <= FMath::Max(Step, 25.0f))
				{
					Avatar->SetActorLocation(TargetLoc);
					if (GAiPioneer.Mode == TEXT("move"))
					{
						GAiPioneer.WaypointsCm.RemoveAt(0);
						if (GAiPioneer.WaypointsCm.Num() == 0)
						{
							GAiPioneer.Mode = TEXT("idle");
						}
					}
				}
				else
				{
					const FVector Dir = Delta / Dist;
					Avatar->SetActorLocation(Loc + Dir * Step);
					const FRotator DesiredRot(0.0f, Dir.Rotation().Yaw, 0.0f);
					Avatar->SetActorRotation(FMath::RInterpTo(Avatar->GetActorRotation(), DesiredRot, Dt, 6.0f));
				}
			}

			// Billboard overhead nameplate toward local player camera
			if (UTextRenderComponent* Txt = GAiPioneer.LabelComp.Get())
			{
				if (APlayerController* PC = W->GetFirstPlayerController())
				{
					FVector CamLoc;
					FRotator CamRot;
					PC->GetPlayerViewPoint(CamLoc, CamRot);
					const FVector ToCam = CamLoc - Txt->GetComponentLocation();
					if (!ToCam.IsNearlyZero())
					{
						Txt->SetWorldRotation(FRotator(0.0f, ToCam.Rotation().Yaw, 0.0f));
					}
				}
			}
		}
	}

	// 2) Tick smooth player movement (if active)
	if (GPlayerMove.bActive)
	{
		APlayerController* PC = W->GetFirstPlayerController();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!IsValid(Pawn) || GPlayerMove.WaypointsCm.Num() == 0)
		{
			GPlayerMove.bActive = false;
			GPlayerMove.WaypointsCm.Reset();
		}
		else
		{
			const FVector Loc = Pawn->GetActorLocation();
			const FVector Target = GPlayerMove.WaypointsCm[0];
			const FVector Delta = Target - Loc;
			const float Dist = Delta.Size();
			const float Step = GPlayerMove.SpeedCmPerSec * Dt;
			if (Dist <= FMath::Max(Step, 30.0f))
			{
				Pawn->SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
				GPlayerMove.WaypointsCm.RemoveAt(0);
				if (GPlayerMove.WaypointsCm.Num() == 0)
				{
					GPlayerMove.bActive = false;
				}
			}
			else
			{
				const FVector Dir = Delta / Dist;
				Pawn->SetActorLocation(Loc + Dir * Step, false, nullptr, ETeleportType::TeleportPhysics);
				if (GPlayerMove.bLookAtTarget)
				{
					const FRotator Cur = PC->GetControlRotation();
					const FRotator Desired = Dir.Rotation();
					PC->SetControlRotation(FMath::RInterpTo(Cur, Desired, Dt, 5.0f));
				}
			}
		}
	}

	return true;
}

// ============================================================================
// MODULE
// ============================================================================
class FAIConsoleModule : public IModuleInterface
{
	IConsoleCommand* CmdAgy = nullptr;
	IConsoleCommand* CmdStatus = nullptr;
	IConsoleCommand* CmdNew = nullptr;
	IConsoleCommand* CmdSetRecipe = nullptr;
	IConsoleCommand* CmdBpList = nullptr;
	IConsoleCommand* CmdBpSave = nullptr;
	IConsoleCommand* CmdBpPlace = nullptr;

	FHttpRouteHandle SetRecipeRoute;
	FHttpRouteHandle BpListRoute;
	FHttpRouteHandle BpCreateRoute;
	FHttpRouteHandle BpPlaceRoute;
	FHttpRouteHandle BuildStationRoute;
	FHttpRouteHandle SetTimetableRoute;
	FHttpRouteHandle BuildSignalRoute;
	FHttpRouteHandle BuildCurvedTrackRoute;
	FHttpRouteHandle RailStatusRoute;
	FHttpRouteHandle RerailTrainRoute;
	FHttpRouteHandle RemoveTrainsRoute;
	FHttpRouteHandle BuildStraightTrackRoute;
	FHttpRouteHandle BuildTurnaroundRoute;
	FHttpRouteHandle SetPlatformModeRoute;
	FHttpRouteHandle AddCargoRoute;
	FHttpRouteHandle SpawnTrainRoute;
	FHttpRouteHandle SetSignRoute;
	FHttpRouteHandle RenameStationRoute;
	FHttpRouteHandle SetColorRoute;
	FHttpRouteHandle TracksRoute;
	FHttpRouteHandle DismantleByIdRoute;
	FHttpRouteHandle RebuildRailGraphRoute;
	FHttpRouteHandle TrainControlRoute;
	FHttpRouteHandle BuildPipeRoute;
	FHttpRouteHandle BuildHypertubeRoute;
	FHttpRouteHandle BuildLiftRoute;
	FHttpRouteHandle SetSplitterRulesRoute;
	FHttpRouteHandle SetOverclockRoute;
	FHttpRouteHandle InventoryAtRoute;
	FHttpRouteHandle DronePortsRoute;
	FHttpRouteHandle PowerSwitchesRoute;
	FHttpRouteHandle SaveGameRoute;
	FHttpRouteHandle CaptureViewRoute;
	FHttpRouteHandle FactoryAuditRoute;
	FHttpRouteHandle SetStandbyRoute;
	FHttpRouteHandle PipeNetworkRoute;
	FHttpRouteHandle SetValveFlowRoute;
	FHttpRouteHandle BuildExtractorRoute;
	FHttpRouteHandle ClearFoliageRoute;
	FHttpRouteHandle SetDockingRulesRoute;
	FHttpRouteHandle TransferInventoryRoute;
	FHttpRouteHandle ProgressionRoute;
	FHttpRouteHandle DimensionalDepotRoute;
	FHttpRouteHandle WheeledVehiclesRoute;
	FHttpRouteHandle SetProductionBoostRoute;
	FHttpRouteHandle ProgressionActionRoute;
	FHttpRouteHandle PowerDiagnosticsRoute;
	FHttpRouteHandle InspectBeltsRoute;
	FHttpRouteHandle PortalsRoute;
	FHttpRouteHandle LightsRoute;
	FHttpRouteHandle VehicleControlRoute;
	FHttpRouteHandle DepotTransferRoute;
	FHttpRouteHandle PlayerInventoryRoute;
	FHttpRouteHandle MapMarkersRoute;
	FHttpRouteHandle RadarTowersRoute;
	FHttpRouteHandle TimeOfDayRoute;
	FHttpRouteHandle MamResearchRoute;
	FHttpRouteHandle AwesomeSinkRoute;
	FHttpRouteHandle WorldCollectiblesRoute;
	FHttpRouteHandle SwatchesMaterialsRoute;
	FHttpRouteHandle FluidBuffersRoute;
	FHttpRouteHandle PlayerAndRulesRoute;
	FHttpRouteHandle CreaturesRoute;
	FHttpRouteHandle TruckAutopilotRoute;
	FHttpRouteHandle PlayersRoute;
	FHttpRouteHandle ExecConsoleRoute;
	FHttpRouteHandle AiPioneerRoute;
	FHttpRouteHandle MovePlayerRoute;
	FHttpRouteHandle HelpRoute;
	FTSTicker::FDelegateHandle CompanionTickerHandle;

	void SendBridgeRequest(UWorld* World, const FString& Endpoint, const FString& Method, const FString& JsonBody)
	{
		TWeakObjectPtr<UWorld> WeakWorld(World);
		TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
		Req->SetURL(BridgeBaseUrl + Endpoint);
		Req->SetVerb(Method);
		Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
		Req->SetTimeout(600.0f);
		if (!JsonBody.IsEmpty())
		{
			Req->SetContentAsString(JsonBody);
		}

		Req->OnProcessRequestComplete().BindLambda(
			[WeakWorld](FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
			{
				UWorld* W = WeakWorld.Get();
				if (!bConnectedSuccessfully || !Response.IsValid())
				{
					PrintToConsoleAndChat(W, TEXT("Bridge unreachable at http://127.0.0.1:8899 — make sure agy-satisfactory-bridge is running."));
					return;
				}
				const FString Body = Response->GetContentAsString();
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
				if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
				{
					FString Reply;
					if (Json->TryGetStringField(TEXT("reply"), Reply))
					{
						PrintToConsoleAndChat(W, Reply);
						return;
					}
					FString Err;
					if (Json->TryGetStringField(TEXT("error"), Err))
					{
						PrintToConsoleAndChat(W, FString::Printf(TEXT("Error: %s"), *Err));
						return;
					}
				}
				PrintToConsoleAndChat(W, Body);
			});

		Req->ProcessRequest();
	}

	void StartLocalApiServer()
	{
		TSharedPtr<IHttpRouter> Router = FHttpServerModule::Get().GetHttpRouter(LocalApiPort);
		if (!Router.IsValid())
		{
			UE_LOG(LogAIConsole, Warning, TEXT("Could not bind local HTTP router on port %u"), LocalApiPort);
			return;
		}

		// 1) POST /set_recipe
		SetRecipeRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_recipe")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				FString RecipeQuery;
				if (!Json->TryGetStringField(TEXT("recipe"), RecipeQuery) || RecipeQuery.IsEmpty())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"recipe required\"}"), TEXT("application/json")));
					return true;
				}

				double Xm = 0, Ym = 0, Zm = 0, Rm = 50.0;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);

				double ZMinM = -1e9, ZMaxM = 1e9;
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMinM) | Json->TryGetNumberField(TEXT("z_max"), ZMaxM);

				UWorld* World = GetActiveGameWorld();
				FString MatchedName;
				const int32 Count = SetRecipeInRegion(
					World, RecipeQuery,
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0),
					static_cast<float>(ZMinM * 100.0),
					static_cast<float>(ZMaxM * 100.0),
					bUseZ, MatchedName);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetNumberField(TEXT("updated"), Count);
				RespObj->SetStringField(TEXT("matchedRecipe"), MatchedName);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 2) GET /blueprints
		BpListRoute = Router->BindRoute(
			FHttpPath(TEXT("/blueprints")),
			EHttpServerRequestVerbs::VERB_GET,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				UWorld* World = GetActiveGameWorld();
				AFGBlueprintSubsystem* Sub = World ? AFGBlueprintSubsystem::Get(World) : nullptr;
				if (!Sub)
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"AFGBlueprintSubsystem not found\"}"), TEXT("application/json")));
					return true;
				}
				Sub->RefreshBlueprintsAndDescriptors();
				TArray<UFGBlueprintDescriptor*> Descs;
				AFGBlueprintSubsystem::GetBlueprintDescriptors(Descs, World);

				TArray<TSharedPtr<FJsonValue>> Arr;
				for (UFGBlueprintDescriptor* D : Descs)
				{
					if (!IsValid(D)) continue;
					Arr.Add(MakeShareable(new FJsonValueString(D->GetBlueprintNameAsString())));
				}

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetNumberField(TEXT("count"), Arr.Num());
				RespObj->SetArrayField(TEXT("blueprints"), Arr);
				RespObj->SetStringField(TEXT("sessionPath"), Sub->GetSessionBlueprintPath());
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 3) POST /blueprints/create
		BpCreateRoute = Router->BindRoute(
			FHttpPath(TEXT("/blueprints/create")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				FString Name, Desc;
				if (!Json->TryGetStringField(TEXT("name"), Name) || Name.IsEmpty())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"name required\"}"), TEXT("application/json")));
					return true;
				}
				Json->TryGetStringField(TEXT("description"), Desc);

				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0, Rm = 20.0;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("yaw"), Yaw);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);

				double ZMinM = -1e9, ZMaxM = 1e9;
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMinM) | Json->TryGetNumberField(TEXT("z_max"), ZMaxM);

				int32 DimX = 4, DimY = 4, DimZ = 4;
				Json->TryGetNumberField(TEXT("dim_x"), DimX);
				Json->TryGetNumberField(TEXT("dim_y"), DimY);
				Json->TryGetNumberField(TEXT("dim_z"), DimZ);

				int32 Count = 0;
				FString Err;
				const bool bOk = CreateBlueprintFromRegion(
					GetActiveGameWorld(), Name, Desc,
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Yaw),
					static_cast<float>(Rm * 100.0),
					static_cast<float>(ZMinM * 100.0),
					static_cast<float>(ZMaxM * 100.0),
					bUseZ, FIntVector(DimX, DimY, DimZ), Count, Err);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("saved"), bOk);
				RespObj->SetStringField(TEXT("name"), Name);
				RespObj->SetNumberField(TEXT("buildableCount"), Count);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 4) POST /blueprints/place
		BpPlaceRoute = Router->BindRoute(
			FHttpPath(TEXT("/blueprints/place")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				FString Name;
				if (!Json->TryGetStringField(TEXT("name"), Name) || Name.IsEmpty())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"name required\"}"), TEXT("application/json")));
					return true;
				}

				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("yaw"), Yaw);

				int32 Spawned = 0;
				FString MatchedName, Err;
				const bool bOk = PlaceBlueprintByName(
					GetActiveGameWorld(), Name,
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Yaw),
					Spawned, MatchedName, Err);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("placed"), bOk);
				RespObj->SetStringField(TEXT("matchedName"), MatchedName);
				RespObj->SetNumberField(TEXT("spawnedCount"), Spawned);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 5) POST /build_station
		BuildStationRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_station")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0;
				int32 Engines = 2, Cars = 4;
				bool bFlipFreight = false, bSpawnTrains = true, bLoadMode = true;
				FString StationName;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("yaw"), Yaw);
				Json->TryGetNumberField(TEXT("engines"), Engines);
				Json->TryGetNumberField(TEXT("cars"), Cars);
				Json->TryGetBoolField(TEXT("flip_freight"), bFlipFreight);
				Json->TryGetBoolField(TEXT("spawn_trains"), bSpawnTrains);
				Json->TryGetBoolField(TEXT("load_mode"), bLoadMode);
				Json->TryGetStringField(TEXT("name"), StationName);

				int32 Plats = 0, Vehs = 0;
				FString FwdStr, Err;
				const bool bOk = BuildCompleteTrainStation(
					GetActiveGameWorld(),
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Yaw),
					Engines, Cars, bFlipFreight, bSpawnTrains, bLoadMode, StationName,
					Plats, Vehs, FwdStr, Err);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), bOk);
				RespObj->SetNumberField(TEXT("platforms"), Plats);
				RespObj->SetNumberField(TEXT("vehicles"), Vehs);
				RespObj->SetStringField(TEXT("stationOrientation"), FwdStr);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 6) POST /set_timetable
		SetTimetableRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_timetable")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				double Xm = 0, Ym = 0, Zm = 0, Rm = 40.0;
				bool bSelfDriving = true;
				FString TrainName;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				Json->TryGetBoolField(TEXT("self_driving"), bSelfDriving);
				Json->TryGetStringField(TEXT("train_name"), TrainName);

				TArray<FString> Stops;
				const TArray<TSharedPtr<FJsonValue>>* StopsArr = nullptr;
				if (Json->TryGetArrayField(TEXT("stops"), StopsArr) && StopsArr)
				{
					for (const TSharedPtr<FJsonValue>& Val : *StopsArr)
					{
						FString S;
						if (Val.IsValid() && Val->TryGetString(S)) Stops.Add(S);
					}
				}

				int32 Added = 0;
				FString Err;
				const bool bOk = SetTrainTimetableAndAutopilot(
					GetActiveGameWorld(),
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0),
					Stops, bSelfDriving, TrainName, Added, Err);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), bOk);
				RespObj->SetNumberField(TEXT("stopsAdded"), Added);
				RespObj->SetBoolField(TEXT("selfDriving"), bSelfDriving);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 7) POST /build_signal
		BuildSignalRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_signal")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0;
				FString SigType;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("yaw"), Yaw);
				Json->TryGetStringField(TEXT("type"), SigType);
				const bool bPathSig = SigType.Equals(TEXT("path"), ESearchCase::IgnoreCase);

				FString Err;
				const bool bOk = BuildBlockSignalOnTrack(GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), static_cast<float>(Yaw), Err, bPathSig);
				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), bOk);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 8) POST /build_curved_track
		BuildCurvedTrackRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_curved_track")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());

				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}

				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0, SY = 0, EY = 0;
				Json->TryGetNumberField(TEXT("from_x"), X1);
				Json->TryGetNumberField(TEXT("from_y"), Y1);
				Json->TryGetNumberField(TEXT("from_z"), Z1);
				Json->TryGetNumberField(TEXT("to_x"), X2);
				Json->TryGetNumberField(TEXT("to_y"), Y2);
				Json->TryGetNumberField(TEXT("to_z"), Z2);
				const bool bUseSY = Json->TryGetNumberField(TEXT("start_yaw"), SY);
				const bool bUseEY = Json->TryGetNumberField(TEXT("end_yaw"), EY);

				FString Err;
				const bool bOk = BuildCurvedRailroadTrack(
					GetActiveGameWorld(),
					FVector(X1 * 100.0, Y1 * 100.0, Z1 * 100.0),
					FVector(X2 * 100.0, Y2 * 100.0, Z2 * 100.0),
					static_cast<float>(SY), static_cast<float>(EY), bUseSY, bUseEY, Err);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), bOk);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 9) GET /rail_status (or POST with {x,y,z,radius_m})
		RailStatusRoute = Router->BindRoute(
			FHttpPath(TEXT("/rail_status")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 0;
				bool bFilter = false;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						if (Json->TryGetNumberField(TEXT("radius_m"), Rm) && Rm > 0.0) bFilter = true;
					}
				}
				TSharedPtr<FJsonObject> RespObj = BuildRailStatusJson(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), static_cast<float>(Rm * 100.0), bFilter);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 10) POST /rerail_train
		RerailTrainRoute = Router->BindRoute(
			FHttpPath(TEXT("/rerail_train")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 250.0;
				bool bAll = true;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						const bool bHasPos = Json->TryGetNumberField(TEXT("x"), Xm) | Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						bAll = !bHasPos;
						Json->TryGetBoolField(TEXT("all"), bAll);
					}
				}
				TArray<FString> Rerailed;
				const int32 Count = RerailTrainsInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), static_cast<float>(Rm * 100.0), bAll, Rerailed);
				TArray<TSharedPtr<FJsonValue>> Arr;
				for (const FString& N : Rerailed) Arr.Add(MakeShareable(new FJsonValueString(N)));

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), true);
				RespObj->SetNumberField(TEXT("count"), Count);
				RespObj->SetArrayField(TEXT("rerailed"), Arr);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 11) POST /remove_trains
		RemoveTrainsRoute = Router->BindRoute(
			FHttpPath(TEXT("/remove_trains")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 200.0, ZMin = -1e9, ZMax = 1e9;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);

				int32 SkippedDocking = 0;
				const int32 Removed = RemoveRailroadVehiclesInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0), bUseZ, SkippedDocking);
				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), true);
				RespObj->SetNumberField(TEXT("vehiclesRemoved"), Removed);
				RespObj->SetNumberField(TEXT("skippedDocking"), SkippedDocking);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 12) POST /build_straight_track
		BuildStraightTrackRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_straight_track")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0;
				Json->TryGetNumberField(TEXT("from_x"), X1);
				Json->TryGetNumberField(TEXT("from_y"), Y1);
				Json->TryGetNumberField(TEXT("from_z"), Z1);
				Json->TryGetNumberField(TEXT("to_x"), X2);
				Json->TryGetNumberField(TEXT("to_y"), Y2);
				Json->TryGetNumberField(TEXT("to_z"), Z2);
				int32 Segs = 0;
				FString Err;
				const bool bOk = BuildStraightRailroadTrack(
					GetActiveGameWorld(), FVector(X1 * 100.0, Y1 * 100.0, Z1 * 100.0), FVector(X2 * 100.0, Y2 * 100.0, Z2 * 100.0), Segs, Err);
				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), bOk);
				RespObj->SetNumberField(TEXT("segments"), Segs);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 13) POST /build_turnaround
		BuildTurnaroundRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_turnaround")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0, ExitYaw = 0, RadiusM = 36.0;
				bool bMidSig = true;
				Json->TryGetNumberField(TEXT("from_x"), X1);
				Json->TryGetNumberField(TEXT("from_y"), Y1);
				Json->TryGetNumberField(TEXT("from_z"), Z1);
				Json->TryGetNumberField(TEXT("to_x"), X2);
				Json->TryGetNumberField(TEXT("to_y"), Y2);
				Json->TryGetNumberField(TEXT("to_z"), Z2);
				Json->TryGetNumberField(TEXT("exit_yaw"), ExitYaw);
				Json->TryGetNumberField(TEXT("radius_m"), RadiusM);
				Json->TryGetBoolField(TEXT("add_mid_signal"), bMidSig);
				int32 Segs = 0;
				bool bSigPlaced = false;
				FString Err;
				const bool bOk = BuildTrackTurnaround(
					GetActiveGameWorld(),
					FVector(X1 * 100.0, Y1 * 100.0, Z1 * 100.0),
					FVector(X2 * 100.0, Y2 * 100.0, Z2 * 100.0),
					static_cast<float>(ExitYaw), static_cast<float>(RadiusM * 100.0), bMidSig,
					Segs, bSigPlaced, Err);
				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), bOk);
				RespObj->SetNumberField(TEXT("segments"), Segs);
				RespObj->SetBoolField(TEXT("midSignalPlaced"), bSigPlaced);
				if (!Err.IsEmpty()) RespObj->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 14) POST /set_platform_mode
		SetPlatformModeRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_platform_mode")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 100.0, ZMin = -1e9, ZMax = 1e9;
				bool bLoadMode = true, bFlip180 = false;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				const bool bHasLoad = Json->TryGetBoolField(TEXT("load_mode"), bLoadMode);
				Json->TryGetBoolField(TEXT("flip_180"), bFlip180);
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);

				UWorld* W = GetActiveGameWorld();
				int32 Updated = 0;
				if (W)
				{
					const FVector CenterCm(Xm * 100.0, Ym * 100.0, Zm * 100.0);
					const float R2 = static_cast<float>((Rm * 100.0) * (Rm * 100.0));
					for (TActorIterator<AFGBuildableTrainPlatformCargo> It(W); It; ++It)
					{
						AFGBuildableTrainPlatformCargo* Cargo = *It;
						if (!IsValid(Cargo)) continue;
						const FVector Loc = Cargo->GetActorLocation();
						if (bUseZ && (Loc.Z < ZMin * 100.0 || Loc.Z > ZMax * 100.0)) continue;
						if (FVector::DistSquared(Loc, CenterCm) > R2) continue;
						if (bHasLoad) Cargo->SetIsInLoadMode(bLoadMode);
						if (bFlip180)
						{
							USceneComponent* Root = Cargo->GetRootComponent();
							const EComponentMobility::Type OldMob = Root ? Root->Mobility.GetValue() : EComponentMobility::Static;
							if (Root) Root->SetMobility(EComponentMobility::Movable);
							FRotator BRot = Cargo->GetActorRotation();
							BRot.Yaw = FRotator::NormalizeAxis(BRot.Yaw + 180.0f);
							Cargo->SetActorRotation(BRot);
							if (Root) Root->SetMobility(OldMob);
						}
						Updated++;
					}
				}
				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				RespObj->SetBoolField(TEXT("ok"), true);
				RespObj->SetNumberField(TEXT("updated"), Updated);
				RespObj->SetBoolField(TEXT("loadMode"), bLoadMode);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 15) POST /add_cargo — safely add items directly to AFGBuildableTrainPlatformCargo inventories in a region
		AddCargoRoute = Router->BindRoute(
			FHttpPath(TEXT("/add_cargo")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 50.0, ZMin = -1e9, ZMax = 1e9;
				int32 Count = 100;
				FString ItemQuery;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				Json->TryGetNumberField(TEXT("count"), Count);
				Json->TryGetStringField(TEXT("item"), ItemQuery);
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);

				TSubclassOf<UFGItemDescriptor> ItemClass = nullptr;
				FString MatchedItem;
				for (TObjectIterator<UClass> It; It; ++It)
				{
					UClass* Cls = *It;
					if (!Cls || !Cls->IsChildOf(UFGItemDescriptor::StaticClass()) || Cls->HasAnyClassFlags(CLASS_Abstract)) continue;
					const FString ClsName = Cls->GetName();
					const FString DispName = UFGItemDescriptor::GetItemName(Cls).ToString();
					if (ClsName.Equals(ItemQuery, ESearchCase::IgnoreCase) || DispName.Equals(ItemQuery, ESearchCase::IgnoreCase))
					{
						ItemClass = Cls;
						MatchedItem = DispName.IsEmpty() ? ClsName : DispName;
						break;
					}
				}
				if (!ItemClass)
				{
					for (TObjectIterator<UClass> It; It; ++It)
					{
						UClass* Cls = *It;
						if (!Cls || !Cls->IsChildOf(UFGItemDescriptor::StaticClass()) || Cls->HasAnyClassFlags(CLASS_Abstract)) continue;
						const FString ClsName = Cls->GetName();
						const FString DispName = UFGItemDescriptor::GetItemName(Cls).ToString();
						if (ClsName.Contains(ItemQuery, ESearchCase::IgnoreCase) || DispName.Contains(ItemQuery, ESearchCase::IgnoreCase))
						{
							ItemClass = Cls;
							MatchedItem = DispName.IsEmpty() ? ClsName : DispName;
							break;
						}
					}
				}

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				if (!ItemClass)
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), FString::Printf(TEXT("item not found: %s"), *ItemQuery));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}

				UWorld* W = GetActiveGameWorld();
				int32 PlatformsUpdated = 0, TotalAdded = 0;
				if (W)
				{
					const FVector CenterCm(Xm * 100.0, Ym * 100.0, Zm * 100.0);
					const float R2 = static_cast<float>((Rm * 100.0) * (Rm * 100.0));
					for (TActorIterator<AFGBuildableTrainPlatformCargo> It(W); It; ++It)
					{
						AFGBuildableTrainPlatformCargo* Cargo = *It;
						if (!IsValid(Cargo)) continue;
						const FVector Loc = Cargo->GetActorLocation();
						if (bUseZ && (Loc.Z < ZMin * 100.0 || Loc.Z > ZMax * 100.0)) continue;
						if (FVector::DistSquared(Loc, CenterCm) > R2) continue;
						UFGInventoryComponent* Inv = Cargo->FindComponentByClass<UFGInventoryComponent>();
						if (!IsValid(Inv)) Inv = Cargo->GetInventory();
						if (!IsValid(Inv)) continue;
						const int32 Added = Inv->AddStack(FInventoryStack(Count, ItemClass), true);
						TotalAdded += Added;
						PlatformsUpdated++;
					}
				}
				RespObj->SetBoolField(TEXT("ok"), true);
				RespObj->SetStringField(TEXT("item"), MatchedItem);
				RespObj->SetNumberField(TEXT("platforms"), PlatformsUpdated);
				RespObj->SetNumberField(TEXT("totalAdded"), TotalAdded);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 16) POST /spawn_train — spawn a NumEngines+NumCars train onto an existing station's integrated tracks
		SpawnTrainRoute = Router->BindRoute(
			FHttpPath(TEXT("/spawn_train")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				FString StationQuery;
				int32 NumEngines = 2, NumCars = 4;
				Json->TryGetStringField(TEXT("station"), StationQuery);
				Json->TryGetNumberField(TEXT("engines"), NumEngines);
				Json->TryGetNumberField(TEXT("cars"), NumCars);

				UWorld* W = GetActiveGameWorld();
				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				AFGRailroadSubsystem* RR = W ? AFGRailroadSubsystem::Get(W) : nullptr;
				if (!W || !RR)
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), TEXT("world or railroad subsystem unavailable"));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}

				AFGBuildableRailroadStation* TargetSt = nullptr;
				FString MatchedName;
				TArray<AFGTrainStationIdentifier*> AllSts;
				RR->GetAllTrainStations(AllSts);
				for (AFGTrainStationIdentifier* St : AllSts)
				{
					if (!IsValid(St)) continue;
					const FString Nm = St->GetStationName().ToString();
					if (Nm.Equals(StationQuery, ESearchCase::IgnoreCase))
					{
						TargetSt = St->GetStation();
						MatchedName = Nm;
						break;
					}
				}
				if (!IsValid(TargetSt))
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), FString::Printf(TEXT("station not found: %s"), *StationQuery));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}

				TSubclassOf<UFGRecipe> RecLoco = FindRecipeClassByName(TEXT("Recipe_Locomotive_C"));
				TSubclassOf<UFGRecipe> RecCar  = FindRecipeClassByName(TEXT("Recipe_FreightWagon_C"));
				if (!RecLoco || !RecCar)
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), TEXT("locomotive or freight wagon recipe not found"));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}

				// Station's travel forward is -ActorForwardVector (station faces opposite of travel direction)
				const FVector StLoc = TargetSt->GetActorLocation();
				const FVector TravelFwd = (-TargetSt->GetActorForwardVector()).GetSafeNormal2D();
				const int32 TotalSlots = NumEngines + NumCars;
				int32 BuiltCount = 0;
				AFGRailroadVehicle* FirstVeh = nullptr;
				AFGRailroadVehicle* PrevVeh = nullptr;
				TArray<FString> SlotErrors;

				for (int32 i = 0; i < TotalSlots; ++i)
				{
					// Anchor each subsequent car at PrevVeh->GetLength() (16.0m) behind PrevVeh's actual snapped position so AFGRailroadVehicleHologram couples natively!
					const float StepCm = IsValid(PrevVeh) ? FMath::Max(1600.0f, PrevVeh->GetLength()) : 1600.0f;
					const FVector SlotCenter = IsValid(PrevVeh)
						? (PrevVeh->GetActorLocation() - TravelFwd * StepCm)
						: StLoc;
					AFGBuildableRailroadTrack* BestTrk = nullptr;
					float BestD2 = 1200.0f * 1200.0f;
					for (TActorIterator<AFGBuildableRailroadTrack> It(W); It; ++It)
					{
						AFGBuildableRailroadTrack* Trk = *It;
						if (!IsValid(Trk)) continue;
						// Use exact track MIDPOINT (not GetActorLocation, which is at one end and duplicates on flipped freight platforms!)
						FVector TrkCenter = Trk->GetActorLocation();
						if (UFGRailroadTrackConnectionComponent* C0 = Trk->GetConnection(0))
						{
							if (UFGRailroadTrackConnectionComponent* C1 = Trk->GetConnection(1))
							{
								TrkCenter = 0.5f * (C0->GetConnectorLocation() + C1->GetConnectorLocation());
							}
						}
						const float D2 = FVector::DistSquared(TrkCenter, SlotCenter);
						if (D2 < BestD2)
						{
							BestD2 = D2;
							BestTrk = Trk;
						}
					}
					if (!BestTrk)
					{
						SlotErrors.Add(FString::Printf(TEXT("slot %d: no track found"), i));
						continue;
					}

					const bool bIsEngine = (i < NumEngines);
					TSubclassOf<UFGRecipe> VehRec = bIsEngine ? RecLoco : RecCar;
					const FVector VehLoc = FVector(SlotCenter.X, SlotCenter.Y, StLoc.Z + 50.0f);

					FHitResult TrackHit;
					TrackHit.bBlockingHit = true;
					TrackHit.HitObjectHandle = FActorInstanceHandle(BestTrk);
					TrackHit.Location = VehLoc;
					TrackHit.ImpactPoint = VehLoc;
					TrackHit.ImpactNormal = FVector::UpVector;

					TArray<AActor*> VehKids;
					FString VehErr;
					if (AActor* BuiltVeh = ConstructHologramAt(W, VehRec, TrackHit, 0, TravelFwd, bIsEngine, false, VehKids, VehErr))
					{
						if (AFGRailroadVehicle* NewVeh = Cast<AFGRailroadVehicle>(BuiltVeh))
						{
							if (!FirstVeh) FirstVeh = NewVeh;
							PrevVeh = NewVeh;
						}
						BuiltCount++;
					}
					else
					{
						SlotErrors.Add(FString::Printf(TEXT("slot %d: %s"), i, *VehErr));
					}
				}

				int32 CoupledCount = 0;
				if (IsValid(FirstVeh) && IsValid(FirstVeh->GetTrain()))
				{
					CoupledCount = FirstVeh->GetTrain()->mConsistData.Vehicles.Num();
				}

				RespObj->SetBoolField(TEXT("ok"), BuiltCount == TotalSlots && CoupledCount == TotalSlots);
				RespObj->SetStringField(TEXT("station"), MatchedName);
				RespObj->SetNumberField(TEXT("vehicles"), BuiltCount);
				RespObj->SetNumberField(TEXT("coupledCount"), CoupledCount);
				if (SlotErrors.Num() > 0) RespObj->SetStringField(TEXT("error"), FString::Join(SlotErrors, TEXT("; ")));
				RespObj->SetNumberField(TEXT("x"), StLoc.X / 100.0);
				RespObj->SetNumberField(TEXT("y"), StLoc.Y / 100.0);
				RespObj->SetNumberField(TEXT("z"), StLoc.Z / 100.0);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		SetSignRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_sign")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X = 0, Y = 0, Z = 0, RadM = 180.0, Emissive = 2.0;
				Json->TryGetNumberField(TEXT("x"), X);
				Json->TryGetNumberField(TEXT("y"), Y);
				Json->TryGetNumberField(TEXT("z"), Z);
				Json->TryGetNumberField(TEXT("radius_m"), RadM);
				Json->TryGetNumberField(TEXT("emissive"), Emissive);
				FString TextStr, IconQuery;
				Json->TryGetStringField(TEXT("text"), TextStr);
				Json->TryGetStringField(TEXT("icon"), IconQuery);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				UWorld* W = GetActiveGameWorld();
				if (!W)
				{
					RespObj->SetStringField(TEXT("error"), TEXT("no game world"));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}

				int32 MatchedIconId = -1;
				FString MatchedIconName;
				if (!IconQuery.IsEmpty())
				{
					if (AFGIconDatabaseSubsystem* IconSub = AFGIconDatabaseSubsystem::Get(W))
					{
						const TArray<FIconData>& AllIcons = IconSub->GetAllIconData();
						for (const FIconData& Ic : AllIcons)
						{
							const FString Nm = UFGIconLibrary::GetIconNameFromIconData(Ic).ToString();
							if (Nm.Equals(IconQuery, ESearchCase::IgnoreCase))
							{
								MatchedIconId = UFGIconLibrary::GetIDFromIconData(Ic);
								MatchedIconName = Nm;
								break;
							}
						}
						if (MatchedIconId < 0)
						{
							for (const FIconData& Ic : AllIcons)
							{
								const FString Nm = UFGIconLibrary::GetIconNameFromIconData(Ic).ToString();
								if (Nm.Contains(IconQuery, ESearchCase::IgnoreCase))
								{
									MatchedIconId = UFGIconLibrary::GetIDFromIconData(Ic);
									MatchedIconName = Nm;
									break;
								}
							}
						}
					}
				}

				const FVector CenterCm(X * 100.0, Y * 100.0, Z * 100.0);
				const float RadCm = static_cast<float>(RadM * 100.0);
				int32 Updated = 0;
				for (TActorIterator<AFGBuildableWidgetSign> It(W); It; ++It)
				{
					AFGBuildableWidgetSign* Sign = *It;
					if (!IsValid(Sign)) continue;
					if (FVector::Dist(Sign->GetActorLocation(), CenterCm) > RadCm) continue;
					FPrefabSignData Data;
					Sign->GetSignPrefabData(Data);
					if (Data.TextElementData.Num() == 0 && Data.IconElementData.Num() == 0)
					{
						Sign->GetDefaultSignMaps(Data.TextElementData, Data.IconElementData);
					}
					if (!TextStr.IsEmpty())
					{
						if (Data.TextElementData.Num() == 0)
						{
							Data.TextElementData.Add(TEXT("Name"), TextStr);
						}
						else
						{
							for (auto& Pair : Data.TextElementData)
							{
								Pair.Value = TextStr;
							}
						}
					}
					if (MatchedIconId >= 0)
					{
						if (Data.IconElementData.Num() == 0)
						{
							Data.IconElementData.Add(TEXT("Icon"), MatchedIconId);
						}
						else
						{
							for (auto& Pair : Data.IconElementData)
							{
								Pair.Value = MatchedIconId;
							}
						}
					}
					Data.Emissive = static_cast<float>(Emissive);
					Sign->SetPrefabSignData(Data);
					Updated++;
				}

				RespObj->SetBoolField(TEXT("ok"), Updated > 0);
				RespObj->SetNumberField(TEXT("updated"), Updated);
				RespObj->SetNumberField(TEXT("iconId"), MatchedIconId);
				RespObj->SetStringField(TEXT("iconName"), MatchedIconName);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 18) POST /rename_station — rename nearest train station in-place without dismantling!
		RenameStationRoute = Router->BindRoute(
			FHttpPath(TEXT("/rename_station")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X = 0, Y = 0, Z = 0, RadM = 15.0;
				FString NewName;
				Json->TryGetNumberField(TEXT("x"), X);
				Json->TryGetNumberField(TEXT("y"), Y);
				Json->TryGetNumberField(TEXT("z"), Z);
				Json->TryGetNumberField(TEXT("radius_m"), RadM);
				Json->TryGetStringField(TEXT("new_name"), NewName);

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				UWorld* W = GetActiveGameWorld();
				if (!W || NewName.IsEmpty())
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), TEXT("missing world or new_name"));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}
				const FVector CenterCm(X * 100.0, Y * 100.0, Z * 100.0);
				float BestD2 = static_cast<float>(RadM * 100.0 * RadM * 100.0);
				AFGBuildableRailroadStation* BestSt = nullptr;
				for (TActorIterator<AFGBuildableRailroadStation> It(W); It; ++It)
				{
					AFGBuildableRailroadStation* St = *It;
					if (!IsValid(St)) continue;
					const float D2 = FVector::DistSquared(St->GetActorLocation(), CenterCm);
					if (D2 < BestD2) { BestD2 = D2; BestSt = St; }
				}
				if (BestSt && BestSt->GetStationIdentifier())
				{
					const FString OldName = BestSt->GetStationIdentifier()->GetStationName().ToString();
					BestSt->GetStationIdentifier()->SetStationName(FText::FromString(NewName));
					RespObj->SetBoolField(TEXT("ok"), true);
					RespObj->SetStringField(TEXT("old_name"), OldName);
					RespObj->SetStringField(TEXT("new_name"), NewName);
				}
				else
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), TEXT("no train station found within radius"));
				}
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 19) POST /set_color — apply custom primary/secondary RGB colors to a named train or buildables in a region!
		SetColorRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_color")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				auto ParseColor = [&](const TCHAR* Field, FLinearColor DefaultCol) -> FLinearColor
				{
					const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
					if (Json->TryGetArrayField(Field, Arr) && Arr && Arr->Num() >= 3)
					{
						float R = static_cast<float>((*Arr)[0]->AsNumber());
						float G = static_cast<float>((*Arr)[1]->AsNumber());
						float B = static_cast<float>((*Arr)[2]->AsNumber());
						if (R > 1.0f || G > 1.0f || B > 1.0f) { R /= 255.0f; G /= 255.0f; B /= 255.0f; }
						return FLinearColor(R, G, B, 1.0f);
					}
					return DefaultCol;
				};
				const FLinearColor PrimaryCol   = ParseColor(TEXT("primary"),   FLinearColor(0.95f, 0.45f, 0.05f, 1.0f));
				const FLinearColor SecondaryCol = ParseColor(TEXT("secondary"), FLinearColor(0.15f, 0.15f, 0.18f, 1.0f));

				TSharedPtr<FJsonObject> RespObj = MakeShareable(new FJsonObject());
				UWorld* W = GetActiveGameWorld();
				if (!W)
				{
					RespObj->SetBoolField(TEXT("ok"), false);
					RespObj->SetStringField(TEXT("error"), TEXT("no game world"));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
					return true;
				}

				// Locate Custom Swatch descriptor class dynamically
				TSubclassOf<UFGFactoryCustomizationDescriptor_Swatch> CustomSwatch = nullptr;
				for (TObjectIterator<UClass> It; It; ++It)
				{
					UClass* C = *It;
					if (C && C->IsChildOf(UFGFactoryCustomizationDescriptor_Swatch::StaticClass()) && !C->HasAnyClassFlags(CLASS_Abstract))
					{
						if (C->GetName().Contains(TEXT("Custom")))
						{
							CustomSwatch = C;
							break;
						}
					}
				}

				auto ApplyCustomColor = [&](IFGColorInterface* ColorObj)
				{
					if (!ColorObj) return;
					FFactoryCustomizationData Data = ColorObj->GetCustomizationData_Native();
					if (CustomSwatch) Data.SwatchDesc = CustomSwatch;
					Data.ColorSlot = INDEX_CUSTOM_COLOR_SLOT;
					Data.OverrideColorData = FFactoryCustomizationColorSlot(PrimaryCol, SecondaryCol);
					ColorObj->SetCustomizationData_Native(Data, false);
					ColorObj->ApplyCustomizationData_Native(Data);
				};

				FString TrainName;
				int32 Colored = 0;
				if (Json->TryGetStringField(TEXT("train_name"), TrainName) && !TrainName.IsEmpty())
				{
					for (TActorIterator<AFGRailroadVehicle> It(W); It; ++It)
					{
						AFGRailroadVehicle* V = *It;
						if (!IsValid(V)) continue;
						AFGTrain* T = V->GetTrain();
						if (!IsValid(T)) continue;
						if (T->GetTrainName().ToString().Equals(TrainName, ESearchCase::IgnoreCase))
						{
							if (IFGColorInterface* CI = Cast<IFGColorInterface>(V))
							{
								ApplyCustomColor(CI);
								Colored++;
							}
						}
					}
				}
				else
				{
					double X = 0, Y = 0, Z = 0, RadM = 50.0, ZMin = -1e9, ZMax = 1e9;
					FString ClassFilter;
					Json->TryGetNumberField(TEXT("x"), X);
					Json->TryGetNumberField(TEXT("y"), Y);
					Json->TryGetNumberField(TEXT("z"), Z);
					Json->TryGetNumberField(TEXT("radius_m"), RadM);
					const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
					Json->TryGetStringField(TEXT("class_filter"), ClassFilter);
					const FVector CenterCm(X * 100.0, Y * 100.0, Z * 100.0);
					const float Rad2 = static_cast<float>(RadM * 100.0 * RadM * 100.0);
					for (TActorIterator<AFGBuildable> It(W); It; ++It)
					{
						AFGBuildable* B = *It;
						if (!IsValid(B)) continue;
						const FVector Loc = B->GetActorLocation();
						if (bUseZ && (Loc.Z < ZMin * 100.0 || Loc.Z > ZMax * 100.0)) continue;
						if (FVector::DistSquared(Loc, CenterCm) > Rad2) continue;
						if (!ClassFilter.IsEmpty() && !B->GetClass()->GetName().Contains(ClassFilter, ESearchCase::IgnoreCase)) continue;
						if (IFGColorInterface* CI = Cast<IFGColorInterface>(B))
						{
							ApplyCustomColor(CI);
							Colored++;
						}
					}
				}

				RespObj->SetBoolField(TEXT("ok"), Colored > 0);
				RespObj->SetNumberField(TEXT("colored"), Colored);
				RespObj->SetStringField(TEXT("swatch"), CustomSwatch ? CustomSwatch->GetName() : TEXT("none"));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(RespObj), TEXT("application/json")));
				return true;
			}));

		// 20) GET/POST /tracks — Full track graph geometry + neighbors + signal block pointers
		TracksRoute = Router->BindRoute(
			FHttpPath(TEXT("/tracks")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 0, ZMin = -1e9, ZMax = 1e9;
				bool bFilterR = false, bUseZ = false;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						bFilterR = Json->TryGetNumberField(TEXT("radius_m"), Rm) && Rm > 0.0;
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
					}
				}
				TSharedPtr<FJsonObject> Out = BuildTracksJson(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), bFilterR,
					static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0), bUseZ);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Out), TEXT("application/json")));
				return true;
			}));

		// 21) POST /dismantle_by_id — Dismantle exact actor IDs or exact track start/end endpoints
		DismantleByIdRoute = Router->BindRoute(
			FHttpPath(TEXT("/dismantle_by_id")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				TArray<FString> Ids;
				const TArray<TSharedPtr<FJsonValue>>* IdsArr = nullptr;
				if (Json->TryGetArrayField(TEXT("ids"), IdsArr) && IdsArr)
				{
					for (const auto& V : *IdsArr) { FString S; if (V.IsValid() && V->TryGetString(S)) Ids.Add(S); }
				}
				FString SingleId;
				if (Json->TryGetStringField(TEXT("id"), SingleId) && !SingleId.IsEmpty()) Ids.AddUnique(SingleId);

				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0, TolM = 1.5;
				const bool bByEp =
					Json->TryGetNumberField(TEXT("from_x"), X1) && Json->TryGetNumberField(TEXT("from_y"), Y1) && Json->TryGetNumberField(TEXT("from_z"), Z1) &&
					Json->TryGetNumberField(TEXT("to_x"), X2)   && Json->TryGetNumberField(TEXT("to_y"), Y2)   && Json->TryGetNumberField(TEXT("to_z"), Z2);
				Json->TryGetNumberField(TEXT("tol_m"), TolM);

				TArray<FString> Dismantled;
				const int32 N = DismantleActorsByIdsOrEndpoints(
					GetActiveGameWorld(), Ids, bByEp,
					FVector(X1 * 100.0, Y1 * 100.0, Z1 * 100.0),
					FVector(X2 * 100.0, Y2 * 100.0, Z2 * 100.0),
					static_cast<float>(TolM * 100.0), Dismantled);

				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), N > 0);
				Resp->SetNumberField(TEXT("dismantled"), N);
				TArray<TSharedPtr<FJsonValue>> OutArr;
				for (const FString& S : Dismantled) OutArr.Add(MakeShareable(new FJsonValueString(S)));
				Resp->SetArrayField(TEXT("ids"), OutArr);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 22) POST /rebuild_rail_graph — Force AFGRailroadSubsystem track/signal block graph rebuild
		RebuildRailGraphRoute = Router->BindRoute(
			FHttpPath(TEXT("/rebuild_rail_graph")),
			EHttpServerRequestVerbs::VERB_POST | EHttpServerRequestVerbs::VERB_GET,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				int32 Graphs = 0;
				const bool bOk = RebuildAllRailGraphs(GetActiveGameWorld(), Graphs);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), bOk);
				Resp->SetNumberField(TEXT("graphs"), Graphs);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 23) POST /train_control — Autopilot toggle, dock/cancel_dock, or reverse/forward nudge
		TrainControlRoute = Router->BindRoute(
			FHttpPath(TEXT("/train_control")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				FString TrainName, Action = TEXT("set_autopilot");
				bool bEnabled = true;
				double Throttle = -0.5;
				Json->TryGetStringField(TEXT("name"), TrainName);
				Json->TryGetStringField(TEXT("action"), Action);
				Json->TryGetBoolField(TEXT("enabled"), bEnabled);
				Json->TryGetNumberField(TEXT("throttle"), Throttle);

				FString Matched, Err;
				const bool bOk = ControlTrainByName(GetActiveGameWorld(), TrainName, Action, bEnabled, static_cast<float>(Throttle), Matched, Err);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), bOk);
				Resp->SetStringField(TEXT("train"), Matched);
				if (!Err.IsEmpty()) Resp->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 24) POST /build_pipe — Native spline pipeline builder (Mk.1 or Mk.2)
		BuildPipeRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_pipe")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0, Mk = 2;
				Json->TryGetNumberField(TEXT("from_x"), X1); Json->TryGetNumberField(TEXT("from_y"), Y1); Json->TryGetNumberField(TEXT("from_z"), Z1);
				Json->TryGetNumberField(TEXT("to_x"), X2);   Json->TryGetNumberField(TEXT("to_y"), Y2);   Json->TryGetNumberField(TEXT("to_z"), Z2);
				Json->TryGetNumberField(TEXT("mk"), Mk);
				const FString RecName = (static_cast<int32>(Mk) <= 1) ? TEXT("Recipe_Pipe_C") : TEXT("Recipe_PipeMk2_C");
				FString Err;
				const bool bOk = BuildSplinePipeOrTube(GetActiveGameWorld(), RecName, FVector(X1*100.0, Y1*100.0, Z1*100.0), FVector(X2*100.0, Y2*100.0, Z2*100.0), Err);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), bOk);
				if (!Err.IsEmpty()) Resp->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 25) POST /build_hypertube — Native spline hypertube builder
		BuildHypertubeRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_hypertube")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0;
				Json->TryGetNumberField(TEXT("from_x"), X1); Json->TryGetNumberField(TEXT("from_y"), Y1); Json->TryGetNumberField(TEXT("from_z"), Z1);
				Json->TryGetNumberField(TEXT("to_x"), X2);   Json->TryGetNumberField(TEXT("to_y"), Y2);   Json->TryGetNumberField(TEXT("to_z"), Z2);
				FString Err;
				const bool bOk = BuildSplinePipeOrTube(GetActiveGameWorld(), TEXT("Recipe_PipeHyper_C"), FVector(X1*100.0, Y1*100.0, Z1*100.0), FVector(X2*100.0, Y2*100.0, Z2*100.0), Err);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), bOk);
				if (!Err.IsEmpty()) Resp->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 26) POST /build_lift — Native 2-step Conveyor Lift builder (Mk.1-Mk.6)
		BuildLiftRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_lift")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X1 = 0, Y1 = 0, Z1 = 0, X2 = 0, Y2 = 0, Z2 = 0, Yaw = 0, Mk = 6;
				Json->TryGetNumberField(TEXT("from_x"), X1); Json->TryGetNumberField(TEXT("from_y"), Y1); Json->TryGetNumberField(TEXT("from_z"), Z1);
				Json->TryGetNumberField(TEXT("to_x"), X2);   Json->TryGetNumberField(TEXT("to_y"), Y2);   Json->TryGetNumberField(TEXT("to_z"), Z2);
				Json->TryGetNumberField(TEXT("yaw"), Yaw);   Json->TryGetNumberField(TEXT("mk"), Mk);
				FString Err;
				const bool bOk = BuildConveyorLift(GetActiveGameWorld(), static_cast<int32>(Mk), FVector(X1*100.0, Y1*100.0, Z1*100.0), FVector(X2*100.0, Y2*100.0, Z2*100.0), static_cast<float>(Yaw), Err);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), bOk);
				if (!Err.IsEmpty()) Resp->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 27) POST /set_splitter_rules — Configure Smart / Programmable Splitter rules
		SetSplitterRulesRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_splitter_rules")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X = 0, Y = 0, Z = 0, RadM = 10.0;
				Json->TryGetNumberField(TEXT("x"), X); Json->TryGetNumberField(TEXT("y"), Y); Json->TryGetNumberField(TEXT("z"), Z);
				Json->TryGetNumberField(TEXT("radius_m"), RadM);
				const TArray<TSharedPtr<FJsonValue>>* RulesArr = nullptr;
				if (!Json->TryGetArrayField(TEXT("rules"), RulesArr) || !RulesArr)
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"rules array required\"}"), TEXT("application/json")));
					return true;
				}
				int32 Updated = 0;
				FString Err;
				const bool bOk = SetSmartSplitterRulesNear(GetActiveGameWorld(), FVector(X*100.0, Y*100.0, Z*100.0), static_cast<float>(RadM*100.0), *RulesArr, Updated, Err);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), bOk);
				Resp->SetNumberField(TEXT("updated"), Updated);
				if (!Err.IsEmpty()) Resp->SetStringField(TEXT("error"), Err);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 28) POST /set_overclock — Set clock speed (1-250%) and/or Somersloop boost (1.0-2.0) on machines
		SetOverclockRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_overclock")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Converter.Length(), Converter.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double X = 0, Y = 0, Z = 0, RadM = 50.0, Percent = 100.0, Boost = 1.0;
				FString ClassFilter;
				bool bInsertShards = true;
				Json->TryGetNumberField(TEXT("x"), X); Json->TryGetNumberField(TEXT("y"), Y); Json->TryGetNumberField(TEXT("z"), Z);
				Json->TryGetNumberField(TEXT("radius_m"), RadM);
				Json->TryGetStringField(TEXT("class_filter"), ClassFilter);
				const bool bSetPct = Json->TryGetNumberField(TEXT("percent"), Percent);
				const bool bSetBoost = Json->TryGetNumberField(TEXT("boost"), Boost);
				Json->TryGetBoolField(TEXT("insert_shards"), bInsertShards);

				const int32 N = SetOverclockInRegion(
					GetActiveGameWorld(), FVector(X*100.0, Y*100.0, Z*100.0), static_cast<float>(RadM*100.0),
					ClassFilter, bSetPct, static_cast<float>(Percent), bSetBoost, static_cast<float>(Boost), bInsertShards);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), N > 0);
				Resp->SetNumberField(TEXT("updated"), N);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 29) GET/POST /inventory_at — Safe read-only inventory inspection for containers/stations/machines
		InventoryAtRoute = Router->BindRoute(
			FHttpPath(TEXT("/inventory_at")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double X = 0, Y = 0, Z = 0, RadM = 25.0;
				FString ClassFilter;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), X); Json->TryGetNumberField(TEXT("y"), Y); Json->TryGetNumberField(TEXT("z"), Z);
						Json->TryGetNumberField(TEXT("radius_m"), RadM);
						Json->TryGetStringField(TEXT("class_filter"), ClassFilter);
					}
				}
				TSharedPtr<FJsonObject> Out = InspectInventoryAt(GetActiveGameWorld(), FVector(X*100.0, Y*100.0, Z*100.0), static_cast<float>(RadM*100.0), ClassFilter);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Out), TEXT("application/json")));
				return true;
			}));

		// 30) GET/POST /drone_ports — List, pair, or rename Drone Ports
		DronePortsRoute = Router->BindRoute(
			FHttpPath(TEXT("/drone_ports")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Json;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					FJsonSerializer::Deserialize(Reader, Json);
				}
				TSharedPtr<FJsonObject> Out = HandleDronePorts(GetActiveGameWorld(), Json);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Out), TEXT("application/json")));
				return true;
			}));

		// 31) GET/POST /power_switches — List/toggle Priority & Circuit Power Switches + Power Grid stats
		PowerSwitchesRoute = Router->BindRoute(
			FHttpPath(TEXT("/power_switches")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Json;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					FJsonSerializer::Deserialize(Reader, Json);
				}
				TSharedPtr<FJsonObject> Out = HandlePowerSwitches(GetActiveGameWorld(), Json);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Out), TEXT("application/json")));
				return true;
			}));

		// 32) POST /save_game — Trigger a native save snapshot before risky builds
		SaveGameRoute = Router->BindRoute(
			FHttpPath(TEXT("/save_game")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString SaveName = TEXT("agy_quicksave");
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Converter.Length(), Converter.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
						Json->TryGetStringField(TEXT("name"), SaveName);
				}
				UWorld* W = GetActiveGameWorld();
				UFGSaveSession* Sess = W ? UFGSaveSession::Get(W) : nullptr;
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				if (!Sess)
				{
					Resp->SetBoolField(TEXT("ok"), false);
					Resp->SetStringField(TEXT("error"), TEXT("UFGSaveSession unavailable"));
				}
				else
				{
					Sess->SaveGame(SaveName, FOnSaveGameComplete(), nullptr);
					Resp->SetBoolField(TEXT("ok"), true);
					Resp->SetStringField(TEXT("name"), SaveName);
				}
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 33) POST /capture_view
		CaptureViewRoute = Router->BindRoute(
			FHttpPath(TEXT("/capture_view")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				FJsonSerializer::Deserialize(Reader, Json);
				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0, Pitch = 0;
				bool bHasPos = false, bHasRot = false, bShowUI = false;
				FString Filename;
				if (Json.IsValid())
				{
					bHasPos = Json->TryGetNumberField(TEXT("x"), Xm) & Json->TryGetNumberField(TEXT("y"), Ym) & Json->TryGetNumberField(TEXT("z"), Zm);
					bHasRot = Json->TryGetNumberField(TEXT("yaw"), Yaw) | Json->TryGetNumberField(TEXT("pitch"), Pitch);
					Json->TryGetStringField(TEXT("filename"), Filename);
					Json->TryGetBoolField(TEXT("show_ui"), bShowUI);
				}
				TSharedPtr<FJsonObject> Resp = CaptureViewScreenshot(
					GetActiveGameWorld(), bHasPos, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					bHasRot, static_cast<float>(Yaw), static_cast<float>(Pitch), Filename, bShowUI);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 34) GET/POST /factory_audit
		FactoryAuditRoute = Router->BindRoute(
			FHttpPath(TEXT("/factory_audit")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 150.0, ZMin = -1e9, ZMax = 1e9;
				bool bUseZ = false, bOnlyIdle = false;
				int32 Limit = 100;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
						Json->TryGetBoolField(TEXT("only_idle"), bOnlyIdle);
						Json->TryGetNumberField(TEXT("limit"), Limit);
					}
				}
				TSharedPtr<FJsonObject> Resp = AuditFactoriesInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0),
					bUseZ, bOnlyIdle, FMath::Clamp(Limit, 1, 2000));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 35) POST /set_standby
		SetStandbyRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_standby")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 50.0, ZMin = -1e9, ZMax = 1e9;
				bool bPaused = true;
				FString ClassFilter;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
				Json->TryGetBoolField(TEXT("paused"), bPaused);
				Json->TryGetStringField(TEXT("class_filter"), ClassFilter);
				const int32 Updated = SetStandbyInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0),
					bUseZ, bPaused, ClassFilter);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), true);
				Resp->SetNumberField(TEXT("updated"), Updated);
				Resp->SetBoolField(TEXT("paused"), bPaused);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 36) GET/POST /pipe_network
		PipeNetworkRoute = Router->BindRoute(
			FHttpPath(TEXT("/pipe_network")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 100.0, ZMin = -1e9, ZMax = 1e9;
				bool bUseZ = false;
				int32 Limit = 100;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
						Json->TryGetNumberField(TEXT("limit"), Limit);
					}
				}
				TSharedPtr<FJsonObject> Resp = InspectPipeNetworkInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0),
					bUseZ, FMath::Clamp(Limit, 1, 2000));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 37) POST /set_valve_flow
		SetValveFlowRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_valve_flow")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 15.0, FlowM3Min = 300.0, RawRate = -1.0;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				Json->TryGetNumberField(TEXT("flow_limit_m3_min"), FlowM3Min);
				const bool bHasRaw = Json->TryGetNumberField(TEXT("raw_rate"), RawRate);
				const float RateM3Sec = bHasRaw ? static_cast<float>(RawRate) : static_cast<float>(FlowM3Min / 60.0);
				const int32 Updated = SetValveFlowLimitInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), RateM3Sec);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), Updated > 0);
				Resp->SetNumberField(TEXT("updated"), Updated);
				Resp->SetNumberField(TEXT("rateM3Sec"), RateM3Sec);
				Resp->SetNumberField(TEXT("flowLimitM3Min"), RateM3Sec * 60.0f);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 38) POST /build_extractor
		BuildExtractorRoute = Router->BindRoute(
			FHttpPath(TEXT("/build_extractor")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0, SearchRm = 25.0;
				FString Type = TEXT("miner_mk3");
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("yaw"), Yaw);
				Json->TryGetNumberField(TEXT("search_radius_m"), SearchRm);
				Json->TryGetStringField(TEXT("type"), Type);
				TSharedPtr<FJsonObject> Resp = BuildResourceExtractorAt(
					GetActiveGameWorld(), Type, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Yaw), static_cast<float>(SearchRm * 100.0));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 39) POST /clear_foliage
		ClearFoliageRoute = Router->BindRoute(
			FHttpPath(TEXT("/clear_foliage")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 30.0, ZMin = -1e9, ZMax = 1e9;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
				Rm = FMath::Clamp(Rm, 1.0, 250.0);
				TSharedPtr<FJsonObject> Resp = ClearFoliageInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0), bUseZ);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 40) POST /set_docking_rules
		SetDockingRulesRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_docking_rules")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				FString TrainName, StationFilter, ModeStr = TEXT("once");
				int32 StopIndex = -1;
				double Duration = 15.0;
				bool bAndRule = false, bIgnoreBlocked = false;
				Json->TryGetStringField(TEXT("train"), TrainName);
				Json->TryGetNumberField(TEXT("stop_index"), StopIndex);
				Json->TryGetStringField(TEXT("station"), StationFilter);
				Json->TryGetStringField(TEXT("mode"), ModeStr);
				Json->TryGetNumberField(TEXT("duration"), Duration);
				Json->TryGetBoolField(TEXT("and_rule"), bAndRule);
				Json->TryGetBoolField(TEXT("ignore_if_blocked"), bIgnoreBlocked);
				TArray<FString> LoadFilters, UnloadFilters;
				const TArray<TSharedPtr<FJsonValue>>* LoadArr = nullptr;
				if (Json->TryGetArrayField(TEXT("load_filter"), LoadArr) && LoadArr)
				{
					for (const auto& V : *LoadArr) { FString S; if (V->TryGetString(S)) LoadFilters.Add(S); }
				}
				const TArray<TSharedPtr<FJsonValue>>* UnloadArr = nullptr;
				if (Json->TryGetArrayField(TEXT("unload_filter"), UnloadArr) && UnloadArr)
				{
					for (const auto& V : *UnloadArr) { FString S; if (V->TryGetString(S)) UnloadFilters.Add(S); }
				}
				TSharedPtr<FJsonObject> Resp = SetTrainDockingRules(
					GetActiveGameWorld(), TrainName, StopIndex, StationFilter, ModeStr,
					static_cast<float>(Duration), bAndRule, bIgnoreBlocked, LoadFilters, UnloadFilters);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 41) POST /transfer_inventory
		TransferInventoryRoute = Router->BindRoute(
			FHttpPath(TEXT("/transfer_inventory")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 10.0;
				FString Action = TEXT("add"), ItemName;
				int32 Count = 1, InvIndex = 0;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				Json->TryGetStringField(TEXT("action"), Action);
				Json->TryGetStringField(TEXT("item"), ItemName);
				Json->TryGetNumberField(TEXT("count"), Count);
				Json->TryGetNumberField(TEXT("inventory_index"), InvIndex);
				TSharedPtr<FJsonObject> Resp = TransferInventoryAt(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), Action, ItemName, Count, InvIndex);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 42) GET /progression
		ProgressionRoute = Router->BindRoute(
			FHttpPath(TEXT("/progression")),
			EHttpServerRequestVerbs::VERB_GET,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Resp = BuildProgressionJson(GetActiveGameWorld());
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 43) GET /dimensional_depot
		DimensionalDepotRoute = Router->BindRoute(
			FHttpPath(TEXT("/dimensional_depot")),
			EHttpServerRequestVerbs::VERB_GET,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Resp = BuildDimensionalDepotJson(GetActiveGameWorld());
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 44) GET/POST /wheeled_vehicles
		WheeledVehiclesRoute = Router->BindRoute(
			FHttpPath(TEXT("/wheeled_vehicles")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				UWorld* W = GetActiveGameWorld();
				if (Request.Verb == EHttpServerRequestVerbs::VERB_POST && Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						FString Action;
						Json->TryGetStringField(TEXT("action"), Action);
						if (Action.Equals(TEXT("set_station_mode"), ESearchCase::IgnoreCase))
						{
							double Xm = 0, Ym = 0, Zm = 0, Rm = 20.0;
							bool bLoadMode = true;
							Json->TryGetNumberField(TEXT("x"), Xm);
							Json->TryGetNumberField(TEXT("y"), Ym);
							Json->TryGetNumberField(TEXT("z"), Zm);
							Json->TryGetNumberField(TEXT("radius_m"), Rm);
							Json->TryGetBoolField(TEXT("load_mode"), bLoadMode);
							int32 Updated = 0;
							if (W)
							{
								const FVector C(Xm * 100.0, Ym * 100.0, Zm * 100.0);
								const float R2 = static_cast<float>((Rm * 100.0) * (Rm * 100.0));
								for (TActorIterator<AFGBuildableDockingStation> It(W); It; ++It)
								{
									AFGBuildableDockingStation* S = *It;
									if (IsValid(S) && FVector::DistSquared(S->GetActorLocation(), C) <= R2)
									{
										S->SetIsInLoadMode(bLoadMode);
										Updated++;
									}
								}
							}
							TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
							Resp->SetBoolField(TEXT("ok"), Updated > 0);
							Resp->SetNumberField(TEXT("updated"), Updated);
							Resp->SetBoolField(TEXT("isLoadMode"), bLoadMode);
							OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
							return true;
						}
					}
				}
				TSharedPtr<FJsonObject> Resp = BuildWheeledVehiclesJson(W);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 45) POST /set_production_boost
		SetProductionBoostRoute = Router->BindRoute(
			FHttpPath(TEXT("/set_production_boost")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				double Xm = 0, Ym = 0, Zm = 0, Rm = 50.0, ZMin = -1e9, ZMax = 1e9, Boost = 2.0;
				bool bAddSloops = false;
				FString ClassFilter;
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				const bool bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
				Json->TryGetNumberField(TEXT("boost"), Boost);
				Json->TryGetBoolField(TEXT("add_somersloops"), bAddSloops);
				Json->TryGetStringField(TEXT("class_filter"), ClassFilter);
				TSharedPtr<FJsonObject> Resp = SetProductionBoostInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0),
					bUseZ, static_cast<float>(Boost), bAddSloops, ClassFilter);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 46) POST /progression_action
		ProgressionActionRoute = Router->BindRoute(
			FHttpPath(TEXT("/progression_action")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				FString Action, Schematic, Item;
				int32 PhaseIdx = 0, Amount = 1;
				Json->TryGetStringField(TEXT("action"), Action);
				Json->TryGetStringField(TEXT("schematic"), Schematic);
				Json->TryGetNumberField(TEXT("phase_index"), PhaseIdx);
				Json->TryGetStringField(TEXT("item"), Item);
				Json->TryGetNumberField(TEXT("amount"), Amount);
				TSharedPtr<FJsonObject> Resp = HandleProgressionAction(GetActiveGameWorld(), Action, Schematic, PhaseIdx, Item, Amount);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 47) GET/POST /power_diagnostics
		PowerDiagnosticsRoute = Router->BindRoute(
			FHttpPath(TEXT("/power_diagnostics")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 0.0;
				bool bIncludeWires = false, bDisconnectWires = false;
				int32 Limit = 100;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						Json->TryGetBoolField(TEXT("include_wires"), bIncludeWires);
						Json->TryGetBoolField(TEXT("disconnect_wires"), bDisconnectWires);
						Json->TryGetNumberField(TEXT("limit"), Limit);
					}
				}
				TSharedPtr<FJsonObject> Resp = BuildPowerDiagnosticsJson(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), bIncludeWires, bDisconnectWires, FMath::Clamp(Limit, 1, 2000));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 48) GET/POST /inspect_belts
		InspectBeltsRoute = Router->BindRoute(
			FHttpPath(TEXT("/inspect_belts")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0, Rm = 100.0, ZMin = -1e9, ZMax = 1e9;
				bool bUseZ = false, bOnlyMixed = false;
				int32 Limit = 100;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						bUseZ = Json->TryGetNumberField(TEXT("z_min"), ZMin) | Json->TryGetNumberField(TEXT("z_max"), ZMax);
						Json->TryGetBoolField(TEXT("only_mixed"), bOnlyMixed);
						Json->TryGetNumberField(TEXT("limit"), Limit);
					}
				}
				TSharedPtr<FJsonObject> Resp = InspectBeltsInRegion(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), static_cast<float>(ZMin * 100.0), static_cast<float>(ZMax * 100.0),
					bUseZ, bOnlyMixed, FMath::Clamp(Limit, 1, 2000));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 49) GET/POST /portals
		PortalsRoute = Router->BindRoute(
			FHttpPath(TEXT("/portals")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), Portal, Target, NewName;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("portal"), Portal);
						Json->TryGetStringField(TEXT("target"), Target);
						Json->TryGetStringField(TEXT("new_name"), NewName);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandlePortalsRequest(GetActiveGameWorld(), Action, Portal, Target, NewName);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 50) GET/POST /lights
		LightsRoute = Router->BindRoute(
			FHttpPath(TEXT("/lights")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list");
				double Xm = 0, Ym = 0, Zm = 0, Rm = 0.0, Intensity = 1.0;
				int32 ColorSlot = 0;
				bool bHasEnabled = false, bEnabled = true;
				bool bHasColor = false, bHasInt = false, bHasNight = false, bNightOnly = false;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						bHasEnabled = Json->TryGetBoolField(TEXT("enabled"), bEnabled);
						bHasColor = Json->TryGetNumberField(TEXT("color_slot"), ColorSlot);
						bHasInt = Json->TryGetNumberField(TEXT("intensity"), Intensity);
						bHasNight = Json->TryGetBoolField(TEXT("night_only"), bNightOnly);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleLightsRequest(
					GetActiveGameWorld(), Action, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), static_cast<float>(Rm * 100.0),
					bHasEnabled, bEnabled, bHasColor, ColorSlot, bHasInt, static_cast<float>(Intensity), bHasNight, bNightOnly);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 51) POST /vehicle_control
		VehicleControlRoute = Router->BindRoute(
			FHttpPath(TEXT("/vehicle_control")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				FString VehicleName, Action = TEXT("unstuck");
				double Xm = 0, Ym = 0, Zm = 0, Rm = 50.0, TX = 0, TY = 0, TZ = 0;
				Json->TryGetStringField(TEXT("vehicle"), VehicleName);
				Json->TryGetStringField(TEXT("action"), Action);
				Json->TryGetNumberField(TEXT("x"), Xm);
				Json->TryGetNumberField(TEXT("y"), Ym);
				Json->TryGetNumberField(TEXT("z"), Zm);
				Json->TryGetNumberField(TEXT("radius_m"), Rm);
				const bool bHasTarget = Json->TryGetNumberField(TEXT("to_x"), TX) & Json->TryGetNumberField(TEXT("to_y"), TY) & Json->TryGetNumberField(TEXT("to_z"), TZ);
				TSharedPtr<FJsonObject> Resp = HandleVehicleControl(
					GetActiveGameWorld(), VehicleName, Action,
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), static_cast<float>(Rm * 100.0),
					bHasTarget, FVector(TX * 100.0, TY * 100.0, TZ * 100.0));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 52) POST /depot_transfer
		DepotTransferRoute = Router->BindRoute(
			FHttpPath(TEXT("/depot_transfer")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					OnComplete(FHttpServerResponse::Create(TEXT("{\"error\":\"invalid json\"}"), TEXT("application/json")));
					return true;
				}
				FString Action = TEXT("withdraw"), Item;
				int32 Count = 1, SlotIdx = 0;
				Json->TryGetStringField(TEXT("action"), Action);
				Json->TryGetStringField(TEXT("item"), Item);
				Json->TryGetNumberField(TEXT("count"), Count);
				Json->TryGetNumberField(TEXT("slot_index"), SlotIdx);
				TSharedPtr<FJsonObject> Resp = HandleDepotTransfer(GetActiveGameWorld(), Action, Item, Count, SlotIdx);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 53) GET/POST /player_inventory
		PlayerInventoryRoute = Router->BindRoute(
			FHttpPath(TEXT("/player_inventory")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), Item;
				int32 Count = 1;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("item"), Item);
						Json->TryGetNumberField(TEXT("count"), Count);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandlePlayerInventory(GetActiveGameWorld(), Action, Item, Count);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 54) GET/POST /map_markers
		MapMarkersRoute = Router->BindRoute(
			FHttpPath(TEXT("/map_markers")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), Name, Category;
				double Xm = 0, Ym = 0, Zm = 0, R = 1.0, G = 0.5, B = 0.0;
				int32 IconID = 0;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("name"), Name);
						Json->TryGetStringField(TEXT("category"), Category);
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("r"), R);
						Json->TryGetNumberField(TEXT("g"), G);
						Json->TryGetNumberField(TEXT("b"), B);
						Json->TryGetNumberField(TEXT("icon_id"), IconID);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleMapMarkers(
					GetActiveGameWorld(), Action, Name, Category,
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					FLinearColor(static_cast<float>(R), static_cast<float>(G), static_cast<float>(B), 1.0f), IconID);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 55) GET /radar_towers
		RadarTowersRoute = Router->BindRoute(
			FHttpPath(TEXT("/radar_towers")),
			EHttpServerRequestVerbs::VERB_GET,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Resp = BuildRadarTowersJson(GetActiveGameWorld());
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 56) GET/POST /time_of_day
		TimeOfDayRoute = Router->BindRoute(
			FHttpPath(TEXT("/time_of_day")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				bool bSet = false;
				double Hours = 12.0;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						bSet = Json->TryGetNumberField(TEXT("hours"), Hours);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleTimeOfDay(GetActiveGameWorld(), bSet, static_cast<float>(Hours));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 57) GET/POST /mam_research
		MamResearchRoute = Router->BindRoute(
			FHttpPath(TEXT("/mam_research")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), Schematic;
				int32 DriveIdx = 0;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetNumberField(TEXT("drive_index"), DriveIdx);
						Json->TryGetStringField(TEXT("schematic"), Schematic);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleMamResearch(GetActiveGameWorld(), Action, DriveIdx, Schematic);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 58) GET/POST /awesome_sink
		AwesomeSinkRoute = Router->BindRoute(
			FHttpPath(TEXT("/awesome_sink")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("status"), Schematic;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("schematic"), Schematic);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleAwesomeSink(GetActiveGameWorld(), Action, Schematic);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 59) GET/POST /world_collectibles
		WorldCollectiblesRoute = Router->BindRoute(
			FHttpPath(TEXT("/world_collectibles")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				double Xm = 0, Ym = 0, Zm = 0;
				FString Type = TEXT("all");
				int32 Limit = 50;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetStringField(TEXT("type"), Type);
						Json->TryGetNumberField(TEXT("limit"), Limit);
					}
				}
				TSharedPtr<FJsonObject> Resp = FindWorldCollectibles(
					GetActiveGameWorld(), FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), Type, FMath::Clamp(Limit, 1, 500));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 60) GET/POST /swatches_and_materials
		SwatchesMaterialsRoute = Router->BindRoute(
			FHttpPath(TEXT("/swatches_and_materials")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list_swatches"), MatQuery;
				int32 Slot = 0;
				double PR = 1, PG = 0.5, PB = 0, SR = 0.2, SG = 0.2, SB = 0.2;
				double Xm = 0, Ym = 0, Zm = 0, Rm = 50.0;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetNumberField(TEXT("slot"), Slot);
						Json->TryGetNumberField(TEXT("pr"), PR); Json->TryGetNumberField(TEXT("pg"), PG); Json->TryGetNumberField(TEXT("pb"), PB);
						Json->TryGetNumberField(TEXT("sr"), SR); Json->TryGetNumberField(TEXT("sg"), SG); Json->TryGetNumberField(TEXT("sb"), SB);
						Json->TryGetNumberField(TEXT("x"), Xm); Json->TryGetNumberField(TEXT("y"), Ym); Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						Json->TryGetStringField(TEXT("material"), MatQuery);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleSwatchesAndMaterials(
					GetActiveGameWorld(), Action, Slot,
					FLinearColor(static_cast<float>(PR), static_cast<float>(PG), static_cast<float>(PB), 1.0f),
					FLinearColor(static_cast<float>(SR), static_cast<float>(SG), static_cast<float>(SB), 1.0f),
					FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0), static_cast<float>(Rm * 100.0), MatQuery);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 61) GET/POST /fluid_buffers
		FluidBuffersRoute = Router->BindRoute(
			FHttpPath(TEXT("/fluid_buffers")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list");
				double Xm = 0, Ym = 0, Zm = 0, Rm = 0.0;
				int32 Limit = 100;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						Json->TryGetNumberField(TEXT("limit"), Limit);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleFluidBuffers(
					GetActiveGameWorld(), Action, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), FMath::Clamp(Limit, 1, 1000));
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 62) GET/POST /player_and_rules
		PlayerAndRulesRoute = Router->BindRoute(
			FHttpPath(TEXT("/player_and_rules")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("status");
				double Rm = 100.0;
				bool bHasNoPower = false, bNoPower = false;
				bool bHasNoFuel = false, bNoFuel = false;
				bool bHasNoUnlock = false, bNoUnlock = false;
				bool bHasInstAlt = false, bInstAlt = false;
				bool bHasNoArach = false, bNoArach = false;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						bHasNoPower = Json->TryGetBoolField(TEXT("no_power"), bNoPower);
						bHasNoFuel = Json->TryGetBoolField(TEXT("no_fuel"), bNoFuel);
						bHasNoUnlock = Json->TryGetBoolField(TEXT("no_unlock_cost"), bNoUnlock);
						bHasInstAlt = Json->TryGetBoolField(TEXT("instant_alt_recipes"), bInstAlt);
						bHasNoArach = Json->TryGetBoolField(TEXT("disable_arachnids"), bNoArach);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandlePlayerAndRules(
					GetActiveGameWorld(), Action, static_cast<float>(Rm * 100.0),
					bHasNoPower, bNoPower, bHasNoFuel, bNoFuel, bHasNoUnlock, bNoUnlock,
					bHasInstAlt, bInstAlt, bHasNoArach, bNoArach);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 63) GET/POST /creatures
		CreaturesRoute = Router->BindRoute(
			FHttpPath(TEXT("/creatures")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), ClassFilter;
				double Xm = 0, Ym = 0, Zm = 0, Rm = 150.0;
				bool bDestroy = false;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("class_filter"), ClassFilter);
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						Json->TryGetBoolField(TEXT("destroy"), bDestroy);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleCreatures(
					GetActiveGameWorld(), Action, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), ClassFilter, bDestroy);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 64) GET/POST /truck_autopilot
		TruckAutopilotRoute = Router->BindRoute(
			FHttpPath(TEXT("/truck_autopilot")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), Vehicle;
				double Xm = 0, Ym = 0, Zm = 0, Rm = 0.0;
				bool bEnabled = true;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("vehicle"), Vehicle);
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						Json->TryGetNumberField(TEXT("radius_m"), Rm);
						Json->TryGetBoolField(TEXT("enabled"), bEnabled);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandleTruckAutopilot(
					GetActiveGameWorld(), Action, Vehicle, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					static_cast<float>(Rm * 100.0), bEnabled);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 65) GET/POST /players
		PlayersRoute = Router->BindRoute(
			FHttpPath(TEXT("/players")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FString Action = TEXT("list"), Player, Reason;
				double Xm = 0, Ym = 0, Zm = 0, Yaw = 0;
				bool bHasYaw = false;
				if (Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						Json->TryGetStringField(TEXT("action"), Action);
						Json->TryGetStringField(TEXT("player"), Player);
						Json->TryGetStringField(TEXT("reason"), Reason);
						Json->TryGetNumberField(TEXT("x"), Xm);
						Json->TryGetNumberField(TEXT("y"), Ym);
						Json->TryGetNumberField(TEXT("z"), Zm);
						bHasYaw = Json->TryGetNumberField(TEXT("yaw"), Yaw);
					}
				}
				TSharedPtr<FJsonObject> Resp = HandlePlayersRequest(
					GetActiveGameWorld(), Action, Player, FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0),
					bHasYaw, static_cast<float>(Yaw), Reason);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 66) POST /exec_console
		ExecConsoleRoute = Router->BindRoute(
			FHttpPath(TEXT("/exec_console")),
			EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				const FString BodyStr(Conv.Length(), Conv.Get());
				TSharedPtr<FJsonObject> Json;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
				{
					Resp->SetBoolField(TEXT("ok"), false);
					Resp->SetStringField(TEXT("error"), TEXT("invalid json"));
					OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
					return true;
				}
				FString Cmd;
				Json->TryGetStringField(TEXT("cmd"), Cmd);
				UWorld* W = GetActiveGameWorld();
				FString Out;
				bool bOk = false;
				if (!Cmd.IsEmpty() && W)
				{
					if (APlayerController* PC = W->GetFirstPlayerController())
					{
						Out = PC->ConsoleCommand(Cmd, true);
						bOk = true;
					}
					else if (GEngine)
					{
						bOk = GEngine->Exec(W, *Cmd);
					}
				}
				Resp->SetBoolField(TEXT("ok"), bOk);
				Resp->SetStringField(TEXT("cmd"), Cmd);
				Resp->SetStringField(TEXT("output"), Out);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 67) GET/POST /ai_pioneer
		AiPioneerRoute = Router->BindRoute(
			FHttpPath(TEXT("/ai_pioneer")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				UWorld* W = GetActiveGameWorld();
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				if (Request.Verb == EHttpServerRequestVerbs::VERB_POST && Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						FString Action = TEXT("status");
						Json->TryGetStringField(TEXT("action"), Action);

						if (Action.Equals(TEXT("spawn"), ESearchCase::IgnoreCase))
						{
							double Xm = 0, Ym = 0, Zm = 0, R = 0.0, G = 0.85, B = 1.0;
							const bool bHasPos = Json->TryGetNumberField(TEXT("x"), Xm) & Json->TryGetNumberField(TEXT("y"), Ym) & Json->TryGetNumberField(TEXT("z"), Zm);
							FVector SpawnCm(Xm * 100.0, Ym * 100.0, Zm * 100.0);
							if (!bHasPos && W && W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
							{
								APawn* P = W->GetFirstPlayerController()->GetPawn();
								SpawnCm = P->GetActorLocation() + P->GetActorForwardVector() * 500.0f + FVector(0.0f, 0.0f, 100.0f);
							}
							FString Label;
							Json->TryGetStringField(TEXT("label"), Label);
							Json->TryGetNumberField(TEXT("r"), R); Json->TryGetNumberField(TEXT("g"), G); Json->TryGetNumberField(TEXT("b"), B);
							FString Err;
							const bool bOk = SpawnAiPioneerAt(W, SpawnCm, Label, FLinearColor(static_cast<float>(R), static_cast<float>(G), static_cast<float>(B), 1.0f), Err);
							Resp->SetBoolField(TEXT("ok"), bOk);
							if (!Err.IsEmpty()) Resp->SetStringField(TEXT("error"), Err);
						}
						else if (Action.Equals(TEXT("despawn"), ESearchCase::IgnoreCase))
						{
							DespawnAiPioneer();
							Resp->SetBoolField(TEXT("ok"), true);
						}
						else if (Action.Equals(TEXT("follow"), ESearchCase::IgnoreCase))
						{
							if (!GAiPioneer.AvatarActor.IsValid())
							{
								FVector SpawnCm = FVector::ZeroVector;
								if (W && W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
								{
									APawn* P = W->GetFirstPlayerController()->GetPawn();
									SpawnCm = P->GetActorLocation() - P->GetActorForwardVector() * 500.0f + FVector(0.0f, 0.0f, 200.0f);
								}
								FString Err;
								SpawnAiPioneerAt(W, SpawnCm, TEXT("AI"), FLinearColor(0.0f, 0.85f, 1.0f, 1.0f), Err);
							}
							double DistM = 6.0, HeightM = 2.5, SpeedMS = 25.0;
							Json->TryGetNumberField(TEXT("distance_m"), DistM);
							Json->TryGetNumberField(TEXT("height_m"), HeightM);
							Json->TryGetNumberField(TEXT("speed_m_s"), SpeedMS);
							GAiPioneer.FollowDistCm = static_cast<float>(DistM * 100.0);
							GAiPioneer.FollowHeightCm = static_cast<float>(HeightM * 100.0);
							GAiPioneer.SpeedCmPerSec = static_cast<float>(FMath::Max(1.0, SpeedMS) * 100.0);
							GAiPioneer.Mode = TEXT("follow");
							GAiPioneer.StatusText = TEXT("Following");
							UpdateAiPioneerLabel();
							Resp->SetBoolField(TEXT("ok"), GAiPioneer.AvatarActor.IsValid());
						}
						else if (Action.Equals(TEXT("move"), ESearchCase::IgnoreCase))
						{
							if (!GAiPioneer.AvatarActor.IsValid())
							{
								FVector SpawnCm = FVector::ZeroVector;
								if (W && W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
									SpawnCm = W->GetFirstPlayerController()->GetPawn()->GetActorLocation() + FVector(0.0f, 0.0f, 200.0f);
								FString Err;
								SpawnAiPioneerAt(W, SpawnCm, TEXT("AI"), FLinearColor(0.0f, 0.85f, 1.0f, 1.0f), Err);
							}
							GAiPioneer.WaypointsCm.Reset();
							const TArray<TSharedPtr<FJsonValue>>* WpArr = nullptr;
							if (Json->TryGetArrayField(TEXT("waypoints"), WpArr) && WpArr)
							{
								for (const auto& V : *WpArr)
								{
									const TSharedPtr<FJsonObject>* WObj = nullptr;
									if (V->TryGetObject(WObj) && WObj)
									{
										double WX = 0, WY = 0, WZ = 0;
										(*WObj)->TryGetNumberField(TEXT("x"), WX);
										(*WObj)->TryGetNumberField(TEXT("y"), WY);
										(*WObj)->TryGetNumberField(TEXT("z"), WZ);
										GAiPioneer.WaypointsCm.Add(FVector(WX * 100.0, WY * 100.0, WZ * 100.0));
									}
								}
							}
							else
							{
								double Xm = 0, Ym = 0, Zm = 0;
								Json->TryGetNumberField(TEXT("x"), Xm);
								Json->TryGetNumberField(TEXT("y"), Ym);
								Json->TryGetNumberField(TEXT("z"), Zm);
								GAiPioneer.WaypointsCm.Add(FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0));
							}
							double SpeedMS = 25.0;
							Json->TryGetNumberField(TEXT("speed_m_s"), SpeedMS);
							GAiPioneer.SpeedCmPerSec = static_cast<float>(FMath::Max(1.0, SpeedMS) * 100.0);
							FString Status;
							if (Json->TryGetStringField(TEXT("status"), Status)) GAiPioneer.StatusText = Status;
							GAiPioneer.Mode = TEXT("move");
							UpdateAiPioneerLabel();
							Resp->SetBoolField(TEXT("ok"), GAiPioneer.AvatarActor.IsValid());
							Resp->SetNumberField(TEXT("waypoints"), GAiPioneer.WaypointsCm.Num());
						}
						else if (Action.Equals(TEXT("stop"), ESearchCase::IgnoreCase))
						{
							GAiPioneer.Mode = TEXT("idle");
							GAiPioneer.WaypointsCm.Reset();
							GAiPioneer.StatusText = TEXT("Idle");
							UpdateAiPioneerLabel();
							Resp->SetBoolField(TEXT("ok"), true);
						}
						else if (Action.Equals(TEXT("status"), ESearchCase::IgnoreCase))
						{
							FString Text;
							if (Json->TryGetStringField(TEXT("text"), Text))
							{
								GAiPioneer.StatusText = Text;
								UpdateAiPioneerLabel();
							}
							Resp->SetBoolField(TEXT("ok"), true);
						}
					}
				}
				if (!Resp->HasField(TEXT("ok"))) Resp->SetBoolField(TEXT("ok"), true);
				Resp->SetBoolField(TEXT("spawned"), GAiPioneer.AvatarActor.IsValid());
				Resp->SetStringField(TEXT("mode"), GAiPioneer.Mode);
				Resp->SetStringField(TEXT("status"), GAiPioneer.StatusText);
				if (AActor* A = GAiPioneer.AvatarActor.Get())
				{
					const FVector Loc = A->GetActorLocation();
					Resp->SetNumberField(TEXT("x"), Loc.X / 100.0);
					Resp->SetNumberField(TEXT("y"), Loc.Y / 100.0);
					Resp->SetNumberField(TEXT("z"), Loc.Z / 100.0);
					Resp->SetNumberField(TEXT("yaw"), A->GetActorRotation().Yaw);
				}
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 68) GET/POST /move_player (smooth waypoint movement for the local player)
		MovePlayerRoute = Router->BindRoute(
			FHttpPath(TEXT("/move_player")),
			EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				if (Request.Verb == EHttpServerRequestVerbs::VERB_POST && Request.Body.Num() > 0)
				{
					FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
					const FString BodyStr(Conv.Length(), Conv.Get());
					TSharedPtr<FJsonObject> Json;
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
					if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
					{
						FString Action = TEXT("move");
						Json->TryGetStringField(TEXT("action"), Action);
						if (Action.Equals(TEXT("stop"), ESearchCase::IgnoreCase))
						{
							GPlayerMove.bActive = false;
							GPlayerMove.WaypointsCm.Reset();
						}
						else
						{
							GPlayerMove.WaypointsCm.Reset();
							const TArray<TSharedPtr<FJsonValue>>* WpArr = nullptr;
							if (Json->TryGetArrayField(TEXT("waypoints"), WpArr) && WpArr)
							{
								for (const auto& V : *WpArr)
								{
									const TSharedPtr<FJsonObject>* WObj = nullptr;
									if (V->TryGetObject(WObj) && WObj)
									{
										double WX = 0, WY = 0, WZ = 0;
										(*WObj)->TryGetNumberField(TEXT("x"), WX);
										(*WObj)->TryGetNumberField(TEXT("y"), WY);
										(*WObj)->TryGetNumberField(TEXT("z"), WZ);
										GPlayerMove.WaypointsCm.Add(FVector(WX * 100.0, WY * 100.0, WZ * 100.0));
									}
								}
							}
							else
							{
								double Xm = 0, Ym = 0, Zm = 0;
								Json->TryGetNumberField(TEXT("x"), Xm);
								Json->TryGetNumberField(TEXT("y"), Ym);
								Json->TryGetNumberField(TEXT("z"), Zm);
								GPlayerMove.WaypointsCm.Add(FVector(Xm * 100.0, Ym * 100.0, Zm * 100.0));
							}
							double SpeedMS = 20.0;
							bool bLook = true;
							Json->TryGetNumberField(TEXT("speed_m_s"), SpeedMS);
							Json->TryGetBoolField(TEXT("look_at_target"), bLook);
							GPlayerMove.SpeedCmPerSec = static_cast<float>(FMath::Max(1.0, SpeedMS) * 100.0);
							GPlayerMove.bLookAtTarget = bLook;
							GPlayerMove.bActive = GPlayerMove.WaypointsCm.Num() > 0;
						}
					}
				}
				Resp->SetBoolField(TEXT("ok"), true);
				Resp->SetBoolField(TEXT("moving"), GPlayerMove.bActive);
				Resp->SetNumberField(TEXT("waypointsRemaining"), GPlayerMove.WaypointsCm.Num());
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		// 69) GET /help (self-documenting catalog of all 69 routes)
		HelpRoute = Router->BindRoute(
			FHttpPath(TEXT("/help")),
			EHttpServerRequestVerbs::VERB_GET,
			FHttpRequestHandler::CreateLambda([](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
			{
				TSharedPtr<FJsonObject> Resp = MakeShareable(new FJsonObject());
				Resp->SetBoolField(TEXT("ok"), true);
				Resp->SetStringField(TEXT("service"), TEXT("AIConsole"));
				Resp->SetStringField(TEXT("baseUrl"), TEXT("http://127.0.0.1:8897"));
				Resp->SetStringField(TEXT("units"), TEXT("All x,y,z,radius_m coordinates are in meters (converted internally to UE cm)."));
				TArray<TSharedPtr<FJsonValue>> Routes;
				auto AddR = [&](const TCHAR* Method, const TCHAR* Path, const TCHAR* Desc)
				{
					TSharedPtr<FJsonObject> O = MakeShareable(new FJsonObject());
					O->SetStringField(TEXT("method"), Method);
					O->SetStringField(TEXT("path"), Path);
					O->SetStringField(TEXT("description"), Desc);
					Routes.Add(MakeShareable(new FJsonValueObject(O)));
				};
				AddR(TEXT("GET"), TEXT("/help"), TEXT("Returns this endpoint catalog"));
				AddR(TEXT("POST"), TEXT("/set_recipe"), TEXT("Set exact/alternate recipe in region {recipe, x, y, z, radius_m, z_min, z_max}"));
				AddR(TEXT("GET"), TEXT("/blueprints"), TEXT("List saved native .sbp blueprints"));
				AddR(TEXT("POST"), TEXT("/blueprint/create"), TEXT("Save buildables in region as .sbp {name, desc, x, y, z, yaw, radius_m}"));
				AddR(TEXT("POST"), TEXT("/blueprint/place"), TEXT("Place saved .sbp blueprint {name, x, y, z, yaw}"));
				AddR(TEXT("POST"), TEXT("/build_station"), TEXT("Build train station + platforms {name, x, y, z, yaw, num_platforms, load_mode}"));
				AddR(TEXT("POST"), TEXT("/set_timetable"), TEXT("Set train timetable {train, stops:[stationNames], self_driving}"));
				AddR(TEXT("POST"), TEXT("/build_signal"), TEXT("Build block or path rail signal {x, y, z, yaw, type:'block'|'path', flip}"));
				AddR(TEXT("POST"), TEXT("/build_curved_track"), TEXT("Build curved/splined railroad track {from_x,from_y,from_z, to_x,to_y,to_z, end_yaw}"));
				AddR(TEXT("GET"), TEXT("/rail_status"), TEXT("Global rail network health: signals, trains, derailments, station reachability"));
				AddR(TEXT("POST"), TEXT("/rerail_train"), TEXT("Rerail derailed train(s) {train}"));
				AddR(TEXT("POST"), TEXT("/remove_trains"), TEXT("Remove/dismantle train(s) {train, only_orphaned}"));
				AddR(TEXT("POST"), TEXT("/build_straight_track"), TEXT("Build straight track segments {from_x,from_y,from_z, to_x,to_y,to_z}"));
				AddR(TEXT("POST"), TEXT("/build_turnaround"), TEXT("Build 180-deg rail turnaround loop {from_x..z, to_x..z, exit_yaw, radius_m, add_mid_signal}"));
				AddR(TEXT("POST"), TEXT("/set_platform_mode"), TEXT("Set freight platform load/unload mode or flip 180 {x,y,z,radius_m,load_mode,flip_180}"));
				AddR(TEXT("POST"), TEXT("/add_cargo"), TEXT("Add freight platform(s) to station {x,y,z,yaw,count,load_mode}"));
				AddR(TEXT("POST"), TEXT("/spawn_train"), TEXT("Spawn locomotive + freight cars on track {x,y,z,num_cars,name,reverse}"));
				AddR(TEXT("POST"), TEXT("/set_sign"), TEXT("Set sign text, icon, and colors {x,y,z,radius_m,text,icon,bg_r/g/b,fg_r/g/b}"));
				AddR(TEXT("POST"), TEXT("/rename_station"), TEXT("Rename train station {old_name|x,y,z, new_name}"));
				AddR(TEXT("POST"), TEXT("/set_color"), TEXT("Paint buildables in region {x,y,z,radius_m, r,g,b, sr,sg,sb, slot}"));
				AddR(TEXT("GET/POST"), TEXT("/tracks"), TEXT("List rail track segments with endpoints & connections {x,y,z,radius_m,z_min,z_max}"));
				AddR(TEXT("POST"), TEXT("/dismantle_by_id"), TEXT("Dismantle specific actors by exact name {names:[...]}"));
				AddR(TEXT("POST"), TEXT("/rebuild_rail_graph"), TEXT("Force full railroad track graph & signal block rebuild"));
				AddR(TEXT("POST"), TEXT("/train_control"), TEXT("Control train autopilot/docking/rerail {train, action:'autopilot_on'|'autopilot_off'|'dock'|'cancel_dock'|'rerail'}"));
				AddR(TEXT("POST"), TEXT("/build_pipe"), TEXT("Build Mk.1/Mk.2 pipeline {from_x..z, to_x..z, mk:1|2}"));
				AddR(TEXT("POST"), TEXT("/build_hypertube"), TEXT("Build hypertube spline {from_x..z, to_x..z}"));
				AddR(TEXT("POST"), TEXT("/build_lift"), TEXT("Build Mk.1-6 conveyor lift {x,y,z,yaw,height_m,mk:1..6,reverse}"));
				AddR(TEXT("POST"), TEXT("/set_splitter_rules"), TEXT("Configure Smart/Programmable Splitter rules {x,y,z,radius_m,rules:[{output_index,item}]}"));
				AddR(TEXT("POST"), TEXT("/set_overclock"), TEXT("Set clock speed % (1-250) & optional power shards {x,y,z,radius_m,clock_pct,add_shards}"));
				AddR(TEXT("GET/POST"), TEXT("/inventory_at"), TEXT("Read inventories of buildables in radius {x,y,z,radius_m}"));
				AddR(TEXT("GET/POST"), TEXT("/drone_ports"), TEXT("List, rename, or pair Drone Ports {action:'list'|'rename'|'pair', port, target, new_name}"));
				AddR(TEXT("GET/POST"), TEXT("/power_switches"), TEXT("List power grids & switches, toggle switch/priority {action:'list'|'toggle'|'set_priority', name, is_on, priority}"));
				AddR(TEXT("POST"), TEXT("/save_game"), TEXT("Trigger native save game {name}"));
				AddR(TEXT("POST"), TEXT("/capture_view"), TEXT("Teleport/orient camera and capture PNG screenshot {x,y,z,yaw,pitch,filename,show_ui}"));
				AddR(TEXT("GET/POST"), TEXT("/factory_audit"), TEXT("Audit factory productivity, idle/paused state, recipes {x,y,z,radius_m,only_idle}"));
				AddR(TEXT("POST"), TEXT("/set_standby"), TEXT("Pause/resume machines in region {x,y,z,radius_m,paused,class_filter}"));
				AddR(TEXT("GET/POST"), TEXT("/pipe_network"), TEXT("Inspect pipelines, pumps & valves (fluid, flow m3/min, head lift) {x,y,z,radius_m}"));
				AddR(TEXT("POST"), TEXT("/set_valve_flow"), TEXT("Set valve/pump flow limit {x,y,z,radius_m,flow_limit_m3_min}"));
				AddR(TEXT("POST"), TEXT("/build_extractor"), TEXT("Build snapped miner_mk1..3, oil, water, or pressurizer {type,x,y,z,yaw}"));
				AddR(TEXT("POST"), TEXT("/clear_foliage"), TEXT("Clear foliage/trees in radius {x,y,z,radius_m}"));
				AddR(TEXT("POST"), TEXT("/set_docking_rules"), TEXT("Set per-stop train docking rules {train,stop_index|station,mode:'once'|'full',duration,and_rule,load_filter,unload_filter}"));
				AddR(TEXT("POST"), TEXT("/transfer_inventory"), TEXT("Crash-safe add/remove/clear on buildable inventory {x,y,z,radius_m,action,item,count,inventory_index}"));
				AddR(TEXT("GET"), TEXT("/progression"), TEXT("Read Space Elevator phase, active/purchased milestones, AWESOME coupons"));
				AddR(TEXT("GET"), TEXT("/dimensional_depot"), TEXT("List all items stored in Dimensional Depot"));
				AddR(TEXT("GET/POST"), TEXT("/wheeled_vehicles"), TEXT("List trucks/tractors & Truck Stations, or set_station_mode {action,x,y,z,load_mode}"));
				AddR(TEXT("POST"), TEXT("/set_production_boost"), TEXT("Set Somersloop production boost {x,y,z,radius_m,boost,add_somersloops}"));
				AddR(TEXT("POST"), TEXT("/progression_action"), TEXT("Active progression {action:'set_active_schematic'|'unlock_schematic'|'launch_pod'|'set_game_phase'|'payoff_phase'}"));
				AddR(TEXT("GET/POST"), TEXT("/power_diagnostics"), TEXT("Inspect generators (fuel/water/nuclear waste), unpowered machines, wires {x,y,z,radius_m,include_wires,disconnect_wires}"));
				AddR(TEXT("GET/POST"), TEXT("/inspect_belts"), TEXT("Inspect items on belts & detect mixed-belt jams {x,y,z,radius_m,only_mixed}"));
				AddR(TEXT("GET/POST"), TEXT("/portals"), TEXT("List, rename, link, or disconnect 1.0 Portals & Satellites {action,portal,target,new_name}"));
				AddR(TEXT("GET/POST"), TEXT("/lights"), TEXT("List or control Lights & Light Control Panels {action:'list'|'set',x,y,z,radius_m,enabled,color_slot,intensity,night_only}"));
				AddR(TEXT("POST"), TEXT("/vehicle_control"), TEXT("Unstuck/teleport wheeled vehicle & reset autopilot {vehicle|x,y,z,action,to_x..z}"));
				AddR(TEXT("POST"), TEXT("/depot_transfer"), TEXT("Withdraw from or upload to Dimensional Depot {action:'withdraw'|'upload',item,count,slot_index}"));
				AddR(TEXT("GET/POST"), TEXT("/player_inventory"), TEXT("Read player inventory & equipment slots, or add/remove items {action,item,count}"));
				AddR(TEXT("GET/POST"), TEXT("/map_markers"), TEXT("List, add, or remove in-game Map Markers {action:'list'|'add'|'remove',name,category,x,y,z,r,g,b}"));
				AddR(TEXT("GET"), TEXT("/radar_towers"), TEXT("List Radar Towers, reveal radii, and power status"));
				AddR(TEXT("GET/POST"), TEXT("/time_of_day"), TEXT("Get or set time of day {hours:0..24}"));
				AddR(TEXT("GET/POST"), TEXT("/mam_research"), TEXT("List MAM research trees & unclaimed Hard Drives, or claim_hard_drive {action,drive_index,schematic}"));
				AddR(TEXT("GET/POST"), TEXT("/awesome_sink"), TEXT("Read Sink coupons, points/min, next coupon threshold, or unlock_shop_schematic"));
				AddR(TEXT("GET/POST"), TEXT("/world_collectibles"), TEXT("Locate uncollected slugs, spheres, somersloops, drop_pods sorted by distance {x,y,z,type,limit}"));
				AddR(TEXT("GET/POST"), TEXT("/swatches_and_materials"), TEXT("List/set 16 global Color Swatches or swap buildable Materials {action:'list_swatches'|'set_swatch'|'set_material'}"));
				AddR(TEXT("GET/POST"), TEXT("/fluid_buffers"), TEXT("Inspect Fluid Buffers or flush_buffer / flush_network {action,x,y,z,radius_m}"));
				AddR(TEXT("GET/POST"), TEXT("/player_and_rules"), TEXT("Read player health & nearby creatures, heal, or set_rules {no_power,no_fuel,no_unlock_cost,instant_alt_recipes,disable_arachnids}"));
				AddR(TEXT("GET/POST"), TEXT("/creatures"), TEXT("List, kill, or destroy creatures in radius {action:'list'|'kill',x,y,z,radius_m,class_filter,destroy}"));
				AddR(TEXT("GET/POST"), TEXT("/truck_autopilot"), TEXT("List vehicle autopilot state, set_autopilot {vehicle,enabled}, or create_path_node {x,y,z}"));
				AddR(TEXT("GET/POST"), TEXT("/players"), TEXT("List connected players, teleport, or kick {action:'list'|'teleport'|'kick',player,x,y,z,reason}"));
				AddR(TEXT("POST"), TEXT("/exec_console"), TEXT("Execute any Unreal Engine console command {cmd}"));
				AddR(TEXT("GET/POST"), TEXT("/ai_pioneer"), TEXT("Spawn/follow/move/status/despawn transient AI Pioneer companion avatar {action,x,y,z,waypoints,speed_m_s,status,label}"));
				AddR(TEXT("GET/POST"), TEXT("/move_player"), TEXT("Smoothly move local player along waypoints {action:'move'|'stop',x,y,z,waypoints,speed_m_s,look_at_target}"));
				Resp->SetNumberField(TEXT("count"), Routes.Num());
				Resp->SetArrayField(TEXT("routes"), Routes);
				OnComplete(FHttpServerResponse::Create(SerializeJsonObj(Resp), TEXT("application/json")));
				return true;
			}));

		FHttpServerModule::Get().StartAllListeners();
		UE_LOG(LogAIConsole, Log, TEXT("AIConsole API listening on http://127.0.0.1:%u (/set_recipe, /blueprints, /build_station)"), LocalApiPort);
	}

public:
	virtual void StartupModule() override
	{
		CmdAgy = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy"),
			TEXT("Prompt AI from inside Satisfactory. Usage: agy <your prompt>"),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[this](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					if (Args.Num() == 0)
					{
						Ar.Log(TEXT("[AGY] Usage: agy <prompt> | agy.status | agy.new | agy.setrecipe <recipe> [r] | agy.bp.list | agy.bp.save <name> [r] | agy.bp.place <name>"));
						return;
					}
					const FString Prompt = FString::Join(Args, TEXT(" "));
					Ar.Logf(TEXT("[AGY] Sent: %s"), *Prompt);
					PrintToConsoleAndChat(World, FString::Printf(TEXT("Thinking: %s"), *Prompt), true);

					TSharedPtr<FJsonObject> Obj = MakeShareable(new FJsonObject());
					Obj->SetStringField(TEXT("prompt"), Prompt);
					SendBridgeRequest(World, TEXT("/prompt"), TEXT("POST"), SerializeJsonObj(Obj));
				}),
			ECVF_Default);

		CmdStatus = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy.status"),
			TEXT("Check AI bridge status and last reply."),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[this](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					SendBridgeRequest(World, TEXT("/status"), TEXT("GET"), TEXT(""));
				}),
			ECVF_Default);

		CmdNew = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy.new"),
			TEXT("Start a fresh AI CLI conversation for in-game prompts."),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[this](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					SendBridgeRequest(World, TEXT("/new"), TEXT("POST"), TEXT("{}"));
				}),
			ECVF_Default);

		CmdSetRecipe = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy.setrecipe"),
			TEXT("Set exact/alternate recipe on nearby machines. Usage: agy.setrecipe <recipe name or class> [radius_m]"),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					if (Args.Num() == 0)
					{
						Ar.Log(TEXT("[AGY] Usage: agy.setrecipe <recipe name or class> [radius_m]"));
						return;
					}
					float RadiusM = 250.0f;
					TArray<FString> NameParts = Args;
					if (NameParts.Num() >= 2 && NameParts.Last().IsNumeric())
					{
						RadiusM = FCString::Atof(*NameParts.Last());
						NameParts.Pop();
					}
					const FString Query = FString::Join(NameParts, TEXT(" "));
					UWorld* W = World ? World : GetActiveGameWorld();
					FVector Center = FVector::ZeroVector;
					if (W && W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
					{
						Center = W->GetFirstPlayerController()->GetPawn()->GetActorLocation();
					}
					FString MatchedName;
					const int32 Updated = SetRecipeInRegion(W, Query, Center, RadiusM * 100.0f, -1e9f, 1e9f, false, MatchedName);
					PrintToConsoleAndChat(W, FString::Printf(TEXT("Set recipe '%s' on %d machines within %.0fm"), MatchedName.IsEmpty() ? *Query : *MatchedName, Updated, RadiusM));
				}),
			ECVF_Default);

		CmdBpList = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy.bp.list"),
			TEXT("List all saved native blueprints in this session."),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					UWorld* W = World ? World : GetActiveGameWorld();
					AFGBlueprintSubsystem* Sub = W ? AFGBlueprintSubsystem::Get(W) : nullptr;
					if (!Sub) { PrintToConsoleAndChat(W, TEXT("BlueprintSubsystem unavailable.")); return; }
					Sub->RefreshBlueprintsAndDescriptors();
					TArray<UFGBlueprintDescriptor*> Descs;
					AFGBlueprintSubsystem::GetBlueprintDescriptors(Descs, W);
					TArray<FString> Names;
					for (UFGBlueprintDescriptor* D : Descs) { if (IsValid(D)) Names.Add(D->GetBlueprintNameAsString()); }
					PrintToConsoleAndChat(W, FString::Printf(TEXT("Blueprints (%d): %s"), Names.Num(), Names.Num() ? *FString::Join(Names, TEXT(", ")) : TEXT("(none)")));
				}),
			ECVF_Default);

		CmdBpSave = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy.bp.save"),
			TEXT("Save nearby buildables as a native .sbp blueprint. Usage: agy.bp.save <name> [radius_m]"),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					if (Args.Num() == 0) { Ar.Log(TEXT("[AGY] Usage: agy.bp.save <name> [radius_m]")); return; }
					float RadiusM = 20.0f;
					TArray<FString> Parts = Args;
					if (Parts.Num() >= 2 && Parts.Last().IsNumeric()) { RadiusM = FCString::Atof(*Parts.Last()); Parts.Pop(); }
					const FString Name = FString::Join(Parts, TEXT(" "));
					UWorld* W = World ? World : GetActiveGameWorld();
					FVector Origin = FVector::ZeroVector;
					float Yaw = 0.0f;
					if (W && W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
					{
						Origin = W->GetFirstPlayerController()->GetPawn()->GetActorLocation();
						Yaw = W->GetFirstPlayerController()->GetPawn()->GetActorRotation().Yaw;
					}
					int32 Count = 0;
					FString Err;
					if (CreateBlueprintFromRegion(W, Name, TEXT("Created via AIConsole"), Origin, Yaw, RadiusM * 100.0f, -1e9f, 1e9f, false, FIntVector(4, 4, 4), Count, Err))
						PrintToConsoleAndChat(W, FString::Printf(TEXT("Saved blueprint '%s' (%d buildables)"), *Name, Count));
					else
						PrintToConsoleAndChat(W, FString::Printf(TEXT("Blueprint save failed: %s"), *Err));
				}),
			ECVF_Default);

		CmdBpPlace = IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("agy.bp.place"),
			TEXT("Place a saved native .sbp blueprint at player location. Usage: agy.bp.place <name>"),
			FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
				[](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
				{
					if (Args.Num() == 0) { Ar.Log(TEXT("[AGY] Usage: agy.bp.place <name>")); return; }
					const FString Name = FString::Join(Args, TEXT(" "));
					UWorld* W = World ? World : GetActiveGameWorld();
					FVector Origin = FVector::ZeroVector;
					float Yaw = 0.0f;
					if (W && W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
					{
						Origin = W->GetFirstPlayerController()->GetPawn()->GetActorLocation();
						Yaw = W->GetFirstPlayerController()->GetPawn()->GetActorRotation().Yaw;
					}
					int32 Spawned = 0;
					FString Matched, Err;
					if (PlaceBlueprintByName(W, Name, Origin, Yaw, Spawned, Matched, Err))
						PrintToConsoleAndChat(W, FString::Printf(TEXT("Placed blueprint '%s' (%d buildables)"), *Matched, Spawned));
					else
						PrintToConsoleAndChat(W, FString::Printf(TEXT("Blueprint place failed: %s"), *Err));
				}),
			ECVF_Default);

		StartLocalApiServer();
		CompanionTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickAiPioneerAndPlayerMove), 0.0f);
		UE_LOG(LogAIConsole, Log, TEXT("AIConsole loaded: 'agy', 'agy.setrecipe', 'agy.bp.list/save/place' ready."));
	}

	virtual void ShutdownModule() override
	{
		if (CompanionTickerHandle.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(CompanionTickerHandle);
			CompanionTickerHandle.Reset();
		}
		DespawnAiPioneer();
		GPlayerMove.bActive = false;
		GPlayerMove.WaypointsCm.Reset();
		if (TSharedPtr<IHttpRouter> Router = FHttpServerModule::Get().GetHttpRouter(LocalApiPort))
		{
			if (SetRecipeRoute.IsValid()) { Router->UnbindRoute(SetRecipeRoute); SetRecipeRoute.Reset(); }
			if (BpListRoute.IsValid())    { Router->UnbindRoute(BpListRoute);    BpListRoute.Reset(); }
			if (BpCreateRoute.IsValid())  { Router->UnbindRoute(BpCreateRoute);  BpCreateRoute.Reset(); }
			if (BpPlaceRoute.IsValid())      { Router->UnbindRoute(BpPlaceRoute);      BpPlaceRoute.Reset(); }
			if (BuildStationRoute.IsValid()) { Router->UnbindRoute(BuildStationRoute); BuildStationRoute.Reset(); }
			if (SetTimetableRoute.IsValid()) { Router->UnbindRoute(SetTimetableRoute); SetTimetableRoute.Reset(); }
			if (BuildSignalRoute.IsValid())      { Router->UnbindRoute(BuildSignalRoute);      BuildSignalRoute.Reset(); }
			if (BuildCurvedTrackRoute.IsValid()) { Router->UnbindRoute(BuildCurvedTrackRoute); BuildCurvedTrackRoute.Reset(); }
			if (RailStatusRoute.IsValid())       { Router->UnbindRoute(RailStatusRoute);       RailStatusRoute.Reset(); }
			if (RerailTrainRoute.IsValid())      { Router->UnbindRoute(RerailTrainRoute);      RerailTrainRoute.Reset(); }
			if (RemoveTrainsRoute.IsValid())       { Router->UnbindRoute(RemoveTrainsRoute);       RemoveTrainsRoute.Reset(); }
			if (BuildStraightTrackRoute.IsValid()) { Router->UnbindRoute(BuildStraightTrackRoute); BuildStraightTrackRoute.Reset(); }
			if (BuildTurnaroundRoute.IsValid())    { Router->UnbindRoute(BuildTurnaroundRoute);    BuildTurnaroundRoute.Reset(); }
			if (SetPlatformModeRoute.IsValid())    { Router->UnbindRoute(SetPlatformModeRoute);    SetPlatformModeRoute.Reset(); }
			if (AddCargoRoute.IsValid())           { Router->UnbindRoute(AddCargoRoute);           AddCargoRoute.Reset(); }
			if (SpawnTrainRoute.IsValid())         { Router->UnbindRoute(SpawnTrainRoute);         SpawnTrainRoute.Reset(); }
			if (SetSignRoute.IsValid())            { Router->UnbindRoute(SetSignRoute);            SetSignRoute.Reset(); }
			if (RenameStationRoute.IsValid())      { Router->UnbindRoute(RenameStationRoute);      RenameStationRoute.Reset(); }
			if (SetColorRoute.IsValid())           { Router->UnbindRoute(SetColorRoute);           SetColorRoute.Reset(); }
			if (TracksRoute.IsValid())             { Router->UnbindRoute(TracksRoute);             TracksRoute.Reset(); }
			if (DismantleByIdRoute.IsValid())      { Router->UnbindRoute(DismantleByIdRoute);      DismantleByIdRoute.Reset(); }
			if (RebuildRailGraphRoute.IsValid())   { Router->UnbindRoute(RebuildRailGraphRoute);   RebuildRailGraphRoute.Reset(); }
			if (TrainControlRoute.IsValid())       { Router->UnbindRoute(TrainControlRoute);       TrainControlRoute.Reset(); }
			if (BuildPipeRoute.IsValid())          { Router->UnbindRoute(BuildPipeRoute);          BuildPipeRoute.Reset(); }
			if (BuildHypertubeRoute.IsValid())     { Router->UnbindRoute(BuildHypertubeRoute);     BuildHypertubeRoute.Reset(); }
			if (BuildLiftRoute.IsValid())          { Router->UnbindRoute(BuildLiftRoute);          BuildLiftRoute.Reset(); }
			if (SetSplitterRulesRoute.IsValid())   { Router->UnbindRoute(SetSplitterRulesRoute);   SetSplitterRulesRoute.Reset(); }
			if (SetOverclockRoute.IsValid())       { Router->UnbindRoute(SetOverclockRoute);       SetOverclockRoute.Reset(); }
			if (InventoryAtRoute.IsValid())        { Router->UnbindRoute(InventoryAtRoute);        InventoryAtRoute.Reset(); }
			if (DronePortsRoute.IsValid())         { Router->UnbindRoute(DronePortsRoute);         DronePortsRoute.Reset(); }
			if (PowerSwitchesRoute.IsValid())      { Router->UnbindRoute(PowerSwitchesRoute);      PowerSwitchesRoute.Reset(); }
			if (SaveGameRoute.IsValid())           { Router->UnbindRoute(SaveGameRoute);           SaveGameRoute.Reset(); }
			if (CaptureViewRoute.IsValid())        { Router->UnbindRoute(CaptureViewRoute);        CaptureViewRoute.Reset(); }
			if (FactoryAuditRoute.IsValid())       { Router->UnbindRoute(FactoryAuditRoute);       FactoryAuditRoute.Reset(); }
			if (SetStandbyRoute.IsValid())         { Router->UnbindRoute(SetStandbyRoute);         SetStandbyRoute.Reset(); }
			if (PipeNetworkRoute.IsValid())        { Router->UnbindRoute(PipeNetworkRoute);        PipeNetworkRoute.Reset(); }
			if (SetValveFlowRoute.IsValid())       { Router->UnbindRoute(SetValveFlowRoute);       SetValveFlowRoute.Reset(); }
			if (BuildExtractorRoute.IsValid())     { Router->UnbindRoute(BuildExtractorRoute);     BuildExtractorRoute.Reset(); }
			if (ClearFoliageRoute.IsValid())       { Router->UnbindRoute(ClearFoliageRoute);       ClearFoliageRoute.Reset(); }
			if (SetDockingRulesRoute.IsValid())    { Router->UnbindRoute(SetDockingRulesRoute);    SetDockingRulesRoute.Reset(); }
			if (TransferInventoryRoute.IsValid())  { Router->UnbindRoute(TransferInventoryRoute);  TransferInventoryRoute.Reset(); }
			if (ProgressionRoute.IsValid())        { Router->UnbindRoute(ProgressionRoute);        ProgressionRoute.Reset(); }
			if (DimensionalDepotRoute.IsValid())   { Router->UnbindRoute(DimensionalDepotRoute);   DimensionalDepotRoute.Reset(); }
			if (WheeledVehiclesRoute.IsValid())    { Router->UnbindRoute(WheeledVehiclesRoute);    WheeledVehiclesRoute.Reset(); }
			if (SetProductionBoostRoute.IsValid()) { Router->UnbindRoute(SetProductionBoostRoute); SetProductionBoostRoute.Reset(); }
			if (ProgressionActionRoute.IsValid())  { Router->UnbindRoute(ProgressionActionRoute);  ProgressionActionRoute.Reset(); }
			if (PowerDiagnosticsRoute.IsValid())   { Router->UnbindRoute(PowerDiagnosticsRoute);   PowerDiagnosticsRoute.Reset(); }
			if (InspectBeltsRoute.IsValid())       { Router->UnbindRoute(InspectBeltsRoute);       InspectBeltsRoute.Reset(); }
			if (PortalsRoute.IsValid())            { Router->UnbindRoute(PortalsRoute);            PortalsRoute.Reset(); }
			if (LightsRoute.IsValid())             { Router->UnbindRoute(LightsRoute);             LightsRoute.Reset(); }
			if (VehicleControlRoute.IsValid())     { Router->UnbindRoute(VehicleControlRoute);     VehicleControlRoute.Reset(); }
			if (DepotTransferRoute.IsValid())      { Router->UnbindRoute(DepotTransferRoute);      DepotTransferRoute.Reset(); }
			if (PlayerInventoryRoute.IsValid())    { Router->UnbindRoute(PlayerInventoryRoute);    PlayerInventoryRoute.Reset(); }
			if (MapMarkersRoute.IsValid())         { Router->UnbindRoute(MapMarkersRoute);         MapMarkersRoute.Reset(); }
			if (RadarTowersRoute.IsValid())        { Router->UnbindRoute(RadarTowersRoute);        RadarTowersRoute.Reset(); }
			if (TimeOfDayRoute.IsValid())          { Router->UnbindRoute(TimeOfDayRoute);          TimeOfDayRoute.Reset(); }
			if (MamResearchRoute.IsValid())        { Router->UnbindRoute(MamResearchRoute);        MamResearchRoute.Reset(); }
			if (AwesomeSinkRoute.IsValid())        { Router->UnbindRoute(AwesomeSinkRoute);        AwesomeSinkRoute.Reset(); }
			if (WorldCollectiblesRoute.IsValid())  { Router->UnbindRoute(WorldCollectiblesRoute);  WorldCollectiblesRoute.Reset(); }
			if (SwatchesMaterialsRoute.IsValid())  { Router->UnbindRoute(SwatchesMaterialsRoute);  SwatchesMaterialsRoute.Reset(); }
			if (FluidBuffersRoute.IsValid())       { Router->UnbindRoute(FluidBuffersRoute);       FluidBuffersRoute.Reset(); }
			if (PlayerAndRulesRoute.IsValid())     { Router->UnbindRoute(PlayerAndRulesRoute);     PlayerAndRulesRoute.Reset(); }
			if (CreaturesRoute.IsValid())          { Router->UnbindRoute(CreaturesRoute);          CreaturesRoute.Reset(); }
			if (TruckAutopilotRoute.IsValid())     { Router->UnbindRoute(TruckAutopilotRoute);     TruckAutopilotRoute.Reset(); }
			if (PlayersRoute.IsValid())            { Router->UnbindRoute(PlayersRoute);            PlayersRoute.Reset(); }
			if (ExecConsoleRoute.IsValid())        { Router->UnbindRoute(ExecConsoleRoute);        ExecConsoleRoute.Reset(); }
			if (AiPioneerRoute.IsValid())          { Router->UnbindRoute(AiPioneerRoute);          AiPioneerRoute.Reset(); }
			if (MovePlayerRoute.IsValid())         { Router->UnbindRoute(MovePlayerRoute);         MovePlayerRoute.Reset(); }
			if (HelpRoute.IsValid())               { Router->UnbindRoute(HelpRoute);               HelpRoute.Reset(); }
		}
		if (CmdAgy)       { IConsoleManager::Get().UnregisterConsoleObject(CmdAgy);       CmdAgy = nullptr; }
		if (CmdStatus)    { IConsoleManager::Get().UnregisterConsoleObject(CmdStatus);    CmdStatus = nullptr; }
		if (CmdNew)       { IConsoleManager::Get().UnregisterConsoleObject(CmdNew);       CmdNew = nullptr; }
		if (CmdSetRecipe) { IConsoleManager::Get().UnregisterConsoleObject(CmdSetRecipe); CmdSetRecipe = nullptr; }
		if (CmdBpList)    { IConsoleManager::Get().UnregisterConsoleObject(CmdBpList);    CmdBpList = nullptr; }
		if (CmdBpSave)    { IConsoleManager::Get().UnregisterConsoleObject(CmdBpSave);    CmdBpSave = nullptr; }
		if (CmdBpPlace)   { IConsoleManager::Get().UnregisterConsoleObject(CmdBpPlace);   CmdBpPlace = nullptr; }
	}
};

IMPLEMENT_MODULE(FAIConsoleModule, AIConsole)