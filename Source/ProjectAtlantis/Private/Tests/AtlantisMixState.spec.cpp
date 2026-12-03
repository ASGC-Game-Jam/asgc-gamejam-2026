// Copyright (c) 2026 ASGC

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/AtlantisAudioPayloadTypes.h"
#include "Audio/AtlantisMixStateSubsystem.h"
#include "Audio/AtlantisMixStateTypes.h"
#include "Audio/PubSubSystem/ASGC_DataRouterSubsystem.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_MixState_Fact, "Test.Atlantis.MixState.Fact");

	FInstancedStruct MakeMixStateBoolFact(bool bValue)
	{
		FAtlantisAudioBoolPayload Payload;
		Payload.bValue = bValue;
		return FInstancedStruct::Make(Payload);
	}

	FAtlantisMixStateRule MakeMixStateRule(bool bStartActive)
	{
		FAtlantisMixStateRule Rule;
		Rule.WhileFact = TAG_Test_MixState_Fact;
		Rule.bStartActive = bStartActive;
		return Rule;
	}
}

BEGIN_DEFINE_SPEC(FAtlantisMixStateSpec, "Atlantis.Audio.MixState.StartActive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
	TStrongObjectPtr<UWorld> World;

	UASGC_DataRouterSubsystem& GetRouter() const
	{
		return *World->GetSubsystem<UASGC_DataRouterSubsystem>();
	}
END_DEFINE_SPEC(FAtlantisMixStateSpec)

void FAtlantisMixStateSpec::Define()
{
	BeforeEach([this]()
	{
		// A throwaway world gets its own router, so tests never touch the editor's.
		World.Reset(UWorld::CreateWorld(EWorldType::Game, false));
		if (TestNotNull(TEXT("Test world created"), World.Get()))
		{
			TestNotNull(TEXT("Test world has a router"), World->GetSubsystem<UASGC_DataRouterSubsystem>());
		}
	});

	AfterEach([this]()
	{
		if (World.IsValid())
		{
			World->DestroyWorld(false);
		}
		World.Reset();
	});

	It(TEXT("should use Start Active when the fact was never sent"), [this]()
	{
		TestFalse(TEXT("Off by default"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(false), GetRouter()));
		TestTrue(TEXT("On when Start Active is ticked"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(true), GetRouter()));
	});

	It(TEXT("should start on when the fact was already sent as true"), [this]()
	{
		GetRouter().BroadcastFact(TAG_Test_MixState_Fact, MakeMixStateBoolFact(true));

		TestTrue(TEXT("A true fact wins over Start Active"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(false), GetRouter()));
	});

	It(TEXT("should stay off when the fact was already sent as false"), [this]()
	{
		GetRouter().BroadcastFact(TAG_Test_MixState_Fact, MakeMixStateBoolFact(false));

		TestFalse(TEXT("A false fact wins over Start Active"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(true), GetRouter()));
	});

	It(TEXT("should follow the latest value of the fact"), [this]()
	{
		GetRouter().BroadcastFact(TAG_Test_MixState_Fact, MakeMixStateBoolFact(true));
		GetRouter().BroadcastFact(TAG_Test_MixState_Fact, MakeMixStateBoolFact(false));

		TestFalse(TEXT("The newer false wins"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(false), GetRouter()));
	});

	It(TEXT("should fall back to Start Active when the fact isn't a bool"), [this]()
	{
		FAtlantisAudioFloatPayload FloatPayload;
		FloatPayload.Value = 1.f;
		GetRouter().BroadcastFact(TAG_Test_MixState_Fact, FInstancedStruct::Make(FloatPayload));

		TestTrue(TEXT("Start Active is used"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(true), GetRouter()));
		TestFalse(TEXT("Start Active off is used"), UAtlantisMixStateSubsystem::ShouldRuleStartActive(MakeMixStateRule(false), GetRouter()));
	});
}

#endif
