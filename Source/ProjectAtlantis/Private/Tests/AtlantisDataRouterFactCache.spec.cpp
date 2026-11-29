// Copyright (c) 2026 ASGC

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/AtlantisAudioPayloadTypes.h"
#include "Audio/PubSubSystem/ASGC_DataRouterSubsystem.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"
#include "Tests/AtlantisAudioTestFactListener.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_FactCache_Bool, "Test.Atlantis.FactCache.Bool");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_FactCache_Other, "Test.Atlantis.FactCache.Other");

	FInstancedStruct MakeBoolFact(bool bValue)
	{
		FAtlantisAudioBoolPayload Payload;
		Payload.bValue = bValue;
		return FInstancedStruct::Make(Payload);
	}

	/** Returns the cached bool for Tag, or an unset optional if there's none. */
	TOptional<bool> GetCachedBool(const UASGC_DataRouterSubsystem* Router, FGameplayTag Tag)
	{
		FInstancedStruct Payload;
		if (!Router || !Router->TryGetFact(Tag, Payload))
		{
			return {};
		}

		const FAtlantisAudioBoolPayload* BoolPayload = Payload.GetPtr<FAtlantisAudioBoolPayload>();
		if (!BoolPayload)
		{
			return {};
		}

		return BoolPayload->bValue;
	}
}

BEGIN_DEFINE_SPEC(FAtlantisDataRouterFactCacheSpec, "Atlantis.Audio.DataRouter.FactCache",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
	TStrongObjectPtr<UWorld> World;
	TStrongObjectPtr<UAtlantisAudioTestFactListener> Listener;

	UASGC_DataRouterSubsystem* GetRouter() const
	{
		return World.IsValid() ? World->GetSubsystem<UASGC_DataRouterSubsystem>() : nullptr;
	}
END_DEFINE_SPEC(FAtlantisDataRouterFactCacheSpec)

void FAtlantisDataRouterFactCacheSpec::Define()
{
	BeforeEach([this]()
	{
		// A throwaway world gets its own router, so tests never touch the editor's.
		World.Reset(UWorld::CreateWorld(EWorldType::Game, false));
		Listener.Reset(NewObject<UAtlantisAudioTestFactListener>());
		TestNotNull(TEXT("Test world has a router"), GetRouter());
	});

	AfterEach([this]()
	{
		if (World.IsValid())
		{
			World->DestroyWorld(false);
		}
		World.Reset();
		Listener.Reset();
	});

	It(TEXT("should report nothing for a tag that was never broadcast"), [this]()
	{
		FInstancedStruct Payload;
		TestFalse(TEXT("No cached fact"), GetRouter()->TryGetFact(TAG_Test_FactCache_Bool, Payload));
	});

	It(TEXT("should remember a fact broadcast before anyone subscribed"), [this]()
	{
		GetRouter()->BroadcastFact(TAG_Test_FactCache_Bool, MakeBoolFact(true));

		const TOptional<bool> Cached = GetCachedBool(GetRouter(), TAG_Test_FactCache_Bool);
		if (TestTrue(TEXT("Fact was cached"), Cached.IsSet()))
		{
			TestTrue(TEXT("Cached value matches"), Cached.GetValue());
		}
	});

	It(TEXT("should keep only the latest fact for a tag"), [this]()
	{
		UASGC_DataRouterSubsystem* Router = GetRouter();
		const int32 Handle = Router->Subscribe(TAG_Test_FactCache_Bool, Listener.Get());

		Router->BroadcastFact(TAG_Test_FactCache_Bool, MakeBoolFact(true));
		Router->BroadcastFact(TAG_Test_FactCache_Bool, MakeBoolFact(false));

		const TOptional<bool> Cached = GetCachedBool(Router, TAG_Test_FactCache_Bool);
		if (TestTrue(TEXT("Fact was cached"), Cached.IsSet()))
		{
			TestFalse(TEXT("The newer value wins"), Cached.GetValue());
		}
		TestEqual(TEXT("Subscriber still received both facts"), Listener->ReceivedCount, 2);

		Router->Unsubscribe(TAG_Test_FactCache_Bool, Handle);
	});

	It(TEXT("should keep each tag separate"), [this]()
	{
		GetRouter()->BroadcastFact(TAG_Test_FactCache_Bool, MakeBoolFact(true));

		FInstancedStruct Payload;
		TestFalse(TEXT("Another tag has no cached fact"), GetRouter()->TryGetFact(TAG_Test_FactCache_Other, Payload));
	});

	It(TEXT("should not carry facts into another world"), [this]()
	{
		GetRouter()->BroadcastFact(TAG_Test_FactCache_Bool, MakeBoolFact(true));

		UWorld* OtherWorld = UWorld::CreateWorld(EWorldType::Game, false);
		if (!TestNotNull(TEXT("Second world created"), OtherWorld))
		{
			return;
		}

		FInstancedStruct Payload;
		const UASGC_DataRouterSubsystem* OtherRouter = OtherWorld->GetSubsystem<UASGC_DataRouterSubsystem>();
		if (TestNotNull(TEXT("Second world has a router"), OtherRouter))
		{
			TestFalse(TEXT("The new world's router starts empty"), OtherRouter->TryGetFact(TAG_Test_FactCache_Bool, Payload));
		}

		OtherWorld->DestroyWorld(false);
	});
}

#endif
