// Copyright (c) 2026 ASGC

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/AtlantisPlayerState.h"
#include "Misc/AutomationTest.h"

BEGIN_DEFINE_SPEC(FAtlantisBallastCycleSpec, "Atlantis.Input.BallastCycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
END_DEFINE_SPEC(FAtlantisBallastCycleSpec)

void FAtlantisBallastCycleSpec::Define()
{
	Describe(TEXT("forward cycling"), [this]()
	{
		It(TEXT("should reach Wander, Ascend, then Descend from Descend"), [this]()
		{
			const EAtlantisBallastState AfterOne = GetNextBallastState(EAtlantisBallastState::Descend);
			const EAtlantisBallastState AfterTwo = GetNextBallastState(AfterOne);
			const EAtlantisBallastState AfterThree = GetNextBallastState(AfterTwo);
			TestEqual(TEXT("first step"), AfterOne, EAtlantisBallastState::Wander);
			TestEqual(TEXT("second step"), AfterTwo, EAtlantisBallastState::Ascend);
			TestEqual(TEXT("third step wraps"), AfterThree, EAtlantisBallastState::Descend);
		});
	});

	Describe(TEXT("reverse cycling"), [this]()
	{
		It(TEXT("should reach Ascend, Wander, then Descend from Descend"), [this]()
		{
			const EAtlantisBallastState AfterOne = GetPreviousBallastState(EAtlantisBallastState::Descend);
			const EAtlantisBallastState AfterTwo = GetPreviousBallastState(AfterOne);
			const EAtlantisBallastState AfterThree = GetPreviousBallastState(AfterTwo);
			TestEqual(TEXT("first step"), AfterOne, EAtlantisBallastState::Ascend);
			TestEqual(TEXT("second step"), AfterTwo, EAtlantisBallastState::Wander);
			TestEqual(TEXT("third step wraps"), AfterThree, EAtlantisBallastState::Descend);
		});
	});
}

#endif
