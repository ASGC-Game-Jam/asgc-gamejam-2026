#if WITH_DEV_AUTOMATION_TESTS

#include "Discoveries/DiscoverySubsystem.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Tests/AtlantisDiscoveryTestListener.h"

struct FDiscoverySubsystemFixture
{
	TStrongObjectPtr<UGameInstance> GameInstance;
	TStrongObjectPtr<UDiscoverySubsystem> Subsystem;
	TStrongObjectPtr<UDataTable> Table;
	TStrongObjectPtr<UAtlantisDiscoveryTestListener> Listener;

	FDiscoverySubsystemFixture()
		: GameInstance(NewObject<UGameInstance>())
		  , Subsystem(NewObject<UDiscoverySubsystem>(GameInstance.Get()))
		  , Table(NewObject<UDataTable>())
		  , Listener(NewObject<UAtlantisDiscoveryTestListener>())
	{
		Table->RowStruct = FDiscoveryDefinition::StaticStruct();

		AddDiscovery(
			TEXT("TestDevice"),
			EDiscoveryCategory::Thing,
			{TEXT("Appearance"), TEXT("Function")}
		);

		AddDiscovery(
			TEXT("TestLocation"),
			EDiscoveryCategory::Place,
			{TEXT("Location")}
		);

		AddDiscovery(
			TEXT("TestConnection"),
			EDiscoveryCategory::Idea,
			{TEXT("Conclusion")}
		);

		Subsystem->DiscoveryTable = Table.Get();

		Subsystem->OnDiscoveryAcquired.AddDynamic(
			Listener.Get(),
			&UAtlantisDiscoveryTestListener::HandleDiscoveryAcquired
		);

		Subsystem->OnInformationUnlocked.AddDynamic(
			Listener.Get(),
			&UAtlantisDiscoveryTestListener::HandleInformationUnlocked
		);

		Subsystem->OnDiscoveryStateChanged.AddDynamic(
			Listener.Get(),
			&UAtlantisDiscoveryTestListener::HandleDiscoveryStateChanged
		);
	}

	~FDiscoverySubsystemFixture()
	{
		Subsystem->OnDiscoveryAcquired.RemoveAll(Listener.Get());
		Subsystem->OnInformationUnlocked.RemoveAll(Listener.Get());
		Subsystem->OnDiscoveryStateChanged.RemoveAll(Listener.Get());
	}

	void AddDiscovery(
		FName DiscoveryId,
		EDiscoveryCategory Category,
		const TArray<FName>& InformationIds)
	{
		FDiscoveryDefinition Definition;
		Definition.Category = Category;
		Definition.Title = FText::FromName(DiscoveryId);

		for (const FName InformationId : InformationIds)
		{
			FDiscoveryInformation Information;
			Information.InformationId = InformationId;
			Information.Title = FText::FromName(InformationId);

			Information.bIsNotable = InformationId == TEXT("Function");
			Definition.Information.Add(Information);
		}

		Table->AddRow(DiscoveryId, Definition);
	}

	FDiscoveryRequirement MakeRequirement(
		FName DiscoveryId,
		FName InformationId = NAME_None) const
	{
		FDiscoveryRequirement Requirement;
		Requirement.Discovery.DataTable = Table.Get();
		Requirement.Discovery.RowName = DiscoveryId;
		Requirement.InformationId = InformationId;

		return Requirement;
	}

	void AcquireEurekaInputs()
	{
		Subsystem->AcquireDiscovery(
			TEXT("TestDevice"),
			{TEXT("Appearance")},
			EDiscoverySourceType::Inspection,
			TEXT("Test.Device.Front"),
			{}
		);

		Subsystem->AcquireDiscovery(
			TEXT("TestLocation"),
			{TEXT("Location")},
			EDiscoverySourceType::Exploration,
			TEXT("Test.Location"),
			{}
		);
	}
};

BEGIN_DEFINE_SPEC(
	FAtlantisDiscoverySubsystemSpec,
	"Atlantis.Discoveries.Subsystem",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::EngineFilter
)
	TUniquePtr<FDiscoverySubsystemFixture> Fixture;
END_DEFINE_SPEC(FAtlantisDiscoverySubsystemSpec)

void FAtlantisDiscoverySubsystemSpec::Define()
{
	BeforeEach([this]()
	{
		Fixture = MakeUnique<FDiscoverySubsystemFixture>();
	});

	AfterEach([this]()
	{
		Fixture.Reset();
	});

	Describe(TEXT("Acquisition"), [this]()
	{
		It(TEXT("should acquire a Discovery and its information"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome =
				Subsystem->AcquireDiscovery(
					TEXT("TestDevice"),
					{TEXT("Appearance")},
					EDiscoverySourceType::Inspection,
					TEXT("Test.Device.Front"),
					{}
				);

			TestEqual(
				TEXT("Acquisition updates state"),
				Outcome,
				EDiscoveryOutcome::Updated
			);

			TestTrue(
				TEXT("Discovery acquired"),
				Subsystem->HasDiscovery(TEXT("TestDevice"))
			);

			TestTrue(
				TEXT("Requested information acquired"),
				Subsystem->HasInformation(
					TEXT("TestDevice"),
					TEXT("Appearance")
				)
			);

			TestFalse(
				TEXT("Unrequested information remains locked"),
				Subsystem->HasInformation(
					TEXT("TestDevice"),
					TEXT("Function")
				)
			);
		});

		It(TEXT("should unlock additional information from an existing source"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Function")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Acquisition updated"), Outcome, EDiscoveryOutcome::Updated);

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"), Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			TestEqual(TEXT("Two acquired information entries"), State.AcquiredInformationIds.Num(), 2);
			TestEqual(TEXT("One acquisition source"), State.Acquisitions.Num(), 1);

			if (State.Acquisitions.Num() != 1)
			{
				return;
			}

			TestEqual(TEXT("Source contributed both entries"), State.Acquisitions[0].InformationIds.Num(), 2);
		});

		It(TEXT("should preserve distinct sources of the same information"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Back"),
				{}
			);

			TestEqual(TEXT("New source updates state"), Outcome, EDiscoveryOutcome::Updated);

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"), Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			TestEqual(TEXT("Information is not duplicated"), State.AcquiredInformationIds.Num(), 1);
			TestEqual(TEXT("Both sources preserved"), State.Acquisitions.Num(), 2);

			if (State.Acquisitions.Num() != 2)
			{
				return;
			}

			TestEqual(TEXT("First source retained"), State.Acquisitions[0].SourceId, FName(TEXT("Test.Device.Front")));
			TestEqual(TEXT("Second source retained"), State.Acquisitions[1].SourceId, FName(TEXT("Test.Device.Back")));
		});
	});

	Describe(TEXT("Idempotency"), [this]()
	{
		It(TEXT("should not duplicate repeated acquisitions"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome First = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			const EDiscoveryOutcome Repeated = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("First acquisition updates state"), First, EDiscoveryOutcome::Updated);
			TestEqual(TEXT("Repeated acquisition changes nothing"), Repeated, EDiscoveryOutcome::NoChange);

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"), Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			TestEqual(TEXT("One acquired information entry"), State.AcquiredInformationIds.Num(), 1);
			TestEqual(TEXT("One acquisition source"), State.Acquisitions.Num(), 1);

			if (State.Acquisitions.Num() != 1)
			{
				return;
			}

			TestEqual(TEXT("One contributed information entry"), State.Acquisitions[0].InformationIds.Num(), 1);
		});

		It(TEXT("should normalize duplicate information IDs"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{
					TEXT("Appearance"),
					TEXT("Appearance"),
					TEXT("Function"),
					TEXT("Function")
				},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Acquisition updated"), Outcome, EDiscoveryOutcome::Updated);

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"), Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			TestEqual(TEXT("Two unique information entries"), State.AcquiredInformationIds.Num(), 2);
			TestEqual(TEXT("One acquisition source"), State.Acquisitions.Num(), 1);

			if (State.Acquisitions.Num() != 1)
			{
				return;
			}

			TestEqual(TEXT("Two unique contributed entries"), State.Acquisitions[0].InformationIds.Num(), 2);
		});
	});

	Describe(TEXT("Validation"), [this]()
	{
		It(TEXT("should reject unknown Discoveries"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("UnknownDiscovery"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestTrue(TEXT("No Discoveries acquired"), Subsystem->GetAcquiredDiscoveries().IsEmpty());
		});

		It(TEXT("should reject empty information requests"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Discovery remains unacquired"), Subsystem->HasDiscovery(TEXT("TestDevice")));
		});

		It(TEXT("should reject missing source IDs"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				NAME_None,
				{}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Discovery remains unacquired"), Subsystem->HasDiscovery(TEXT("TestDevice")));
		});

		It(TEXT("should reject mixed valid and invalid information without partial acquisition"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance"), TEXT("UnknownInformation")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Discovery remains unacquired"), Subsystem->HasDiscovery(TEXT("TestDevice")));
			TestFalse(
				TEXT("Valid information remains locked"),
				Subsystem->HasInformation(TEXT("TestDevice"), TEXT("Appearance")));
		});

		It(TEXT("should preserve existing state after a failed acquisition"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Function"), TEXT("UnknownInformation")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Back"),
				{}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestTrue(TEXT("Original information retained"), Subsystem->HasInformation(
						 TEXT("TestDevice"), TEXT("Appearance")));
			TestFalse(
				TEXT("Additional information remains locked"),
				Subsystem->HasInformation(TEXT("TestDevice"), TEXT("Function")));

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"), Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			TestEqual(TEXT("Original information count retained"), State.AcquiredInformationIds.Num(), 1);
			TestEqual(TEXT("Original source count retained"), State.Acquisitions.Num(), 1);

			if (State.Acquisitions.Num() != 1)
			{
				return;
			}

			TestEqual(TEXT("Original source retained"), State.Acquisitions[0].SourceId,
					  FName(TEXT("Test.Device.Front")));
			TestEqual(TEXT("Original contribution count retained"), State.Acquisitions[0].InformationIds.Num(), 1);
		});

		It(TEXT("should reject references to noncanonical data tables"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			TStrongObjectPtr<UDataTable> OtherTable(NewObject<UDataTable>());
			OtherTable->RowStruct = FDiscoveryDefinition::StaticStruct();

			FDiscoveryDefinition Definition;
			Subsystem->GetDiscoveryDefinition(TEXT("TestDevice"), Definition);
			OtherTable->AddRow(TEXT("TestDevice"), Definition);

			FDiscoveryReference Reference;
			Reference.Discovery.DataTable = OtherTable.Get();
			Reference.Discovery.RowName = TEXT("TestDevice");
			Reference.InformationIds = {TEXT("Appearance")};

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscoveryFromReference(
				Reference,
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Discovery remains unacquired"), Subsystem->HasDiscovery(TEXT("TestDevice")));
		});
	});

	Describe(TEXT("Queries"), [this]()
	{
		It(TEXT("should retrieve authored definitions independently of acquired state"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			FDiscoveryDefinition Definition;

			TestTrue(TEXT("Definition exists"),
					 Subsystem->GetDiscoveryDefinition(TEXT("TestDevice"), Definition));

			TestEqual(TEXT("Correct category"),
					  Definition.Category, EDiscoveryCategory::Thing);

			TestEqual(TEXT("Two authored information entries"),
					  Definition.Information.Num(), 2);

			TestFalse(TEXT("Authored Discovery remains unacquired"),
					  Subsystem->HasDiscovery(TEXT("TestDevice")));
		});

		It(TEXT("should acquire knowledge through a canonical reference"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			FDiscoveryReference Reference;
			Reference.Discovery.DataTable = Fixture->Table.Get();
			Reference.Discovery.RowName = TEXT("TestDevice");
			Reference.InformationIds = {TEXT("Appearance")};

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscoveryFromReference(
				Reference,
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Reference acquisition succeeds"),
					  Outcome, EDiscoveryOutcome::Updated);

			TestTrue(TEXT("Referenced information acquired"),
					 Subsystem->HasInformation(TEXT("TestDevice"), TEXT("Appearance")));
		});

		It(TEXT("should identify information contributed by a specific source"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			FDiscoveryReference Reference;
			Reference.Discovery.DataTable = Fixture->Table.Get();
			Reference.Discovery.RowName = TEXT("TestDevice");
			Reference.InformationIds = {TEXT("Appearance")};

			TestTrue(TEXT("Correct source recognized"),
					 Subsystem->HasAcquiredFromSource(
						 Reference,
						 EDiscoverySourceType::Inspection,
						 TEXT("Test.Device.Front")
					 ));

			TestFalse(TEXT("Different source rejected"),
					  Subsystem->HasAcquiredFromSource(
						  Reference,
						  EDiscoverySourceType::Inspection,
						  TEXT("Test.Device.Back")
					  ));

			TestFalse(TEXT("Different source type rejected"),
					  Subsystem->HasAcquiredFromSource(
						  Reference,
						  EDiscoverySourceType::Dialogue,
						  TEXT("Test.Device.Front")
					  ));

			Reference.InformationIds.Add(TEXT("Function"));

			TestFalse(TEXT("Source must contribute all requested information"),
					  Subsystem->HasAcquiredFromSource(
						  Reference,
						  EDiscoverySourceType::Inspection,
						  TEXT("Test.Device.Front")
					  ));
		});

		It(TEXT("should reject source queries without information IDs"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			FDiscoveryReference Reference;
			Reference.Discovery.DataTable = Fixture->Table.Get();
			Reference.Discovery.RowName = TEXT("TestDevice");

			TestFalse(TEXT("Empty information query rejected"),
					  Subsystem->HasAcquiredFromSource(
						  Reference,
						  EDiscoverySourceType::Inspection,
						  TEXT("Test.Device.Front")
					  ));
		});

		It(TEXT("should return acquired Discoveries in deterministic order"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestLocation"),
				{TEXT("Location")},
				EDiscoverySourceType::Exploration,
				TEXT("Test.Location"),
				{}
			);

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			const TArray<FDiscoveryState> States =
				Subsystem->GetAcquiredDiscoveries();

			if (!TestEqual(TEXT("Two acquired Discoveries"), States.Num(), 2))
			{
				return;
			}

			TestEqual(TEXT("First Discovery"),
					  States[0].DiscoveryId, FName(TEXT("TestDevice")));

			TestEqual(TEXT("Second Discovery"),
					  States[1].DiscoveryId, FName(TEXT("TestLocation")));
		});

		It(TEXT("should return independent copies of acquired state"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			FDiscoveryState State;

			if (!TestTrue(TEXT("State exists"),
						  Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			State.AcquiredInformationIds.Reset();
			State.Acquisitions.Reset();

			TestTrue(TEXT("Stored knowledge remains unchanged"),
					 Subsystem->HasInformation(TEXT("TestDevice"), TEXT("Appearance")));

			if (!TestTrue(TEXT("Stored state exists"),
						  Subsystem->GetDiscoveryState(TEXT("TestDevice"), State)))
			{
				return;
			}

			TestEqual(TEXT("Stored acquisition history retained"),
					  State.Acquisitions.Num(), 1);
		});
	});

	Describe(TEXT("Events"), [this]()
	{
		It(TEXT("should broadcast events when a Discovery is first acquired"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();
			UAtlantisDiscoveryTestListener* Listener = Fixture->Listener.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance"), TEXT("Function")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("One Discovery acquired event"),
					  Listener->AcquiredDiscoveryIds.Num(), 1);

			TestEqual(TEXT("Two information unlocked events"),
					  Listener->UnlockedInformationIds.Num(), 2);

			TestEqual(TEXT("One state changed event"),
					  Listener->ChangedDiscoveryIds.Num(), 1);

			TestTrue(TEXT("Correct acquired Discovery"),
					 Listener->AcquiredDiscoveryIds.Contains(TEXT("TestDevice")));

			TestTrue(TEXT("Correct changed Discovery"),
					 Listener->ChangedDiscoveryIds.Contains(TEXT("TestDevice")));

			if (Listener->UnlockedInformationIds.Num() != 2 ||
				Listener->UnlockedDiscoveryIds.Num() != 2 ||
				Listener->NotableFlags.Num() != 2)
			{
				return;
			}

			TestEqual(TEXT("First information ID"),
					  Listener->UnlockedInformationIds[0], FName(TEXT("Appearance")));

			TestEqual(TEXT("Second information ID"),
					  Listener->UnlockedInformationIds[1], FName(TEXT("Function")));

			TestEqual(TEXT("First information owner"),
					  Listener->UnlockedDiscoveryIds[0], FName(TEXT("TestDevice")));

			TestEqual(TEXT("Second information owner"),
					  Listener->UnlockedDiscoveryIds[1], FName(TEXT("TestDevice")));

			TestFalse(TEXT("Appearance is not notable"),
					  Listener->NotableFlags[0]);

			TestTrue(TEXT("Function is notable"),
					 Listener->NotableFlags[1]);
		});

		It(TEXT("should broadcast only new information for an acquired Discovery"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();
			UAtlantisDiscoveryTestListener* Listener = Fixture->Listener.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance"), TEXT("Function")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestEqual(TEXT("Discovery acquired only once"),
					  Listener->AcquiredDiscoveryIds.Num(), 1);

			TestEqual(TEXT("Each information entry unlocked once"),
					  Listener->UnlockedInformationIds.Num(), 2);

			TestEqual(TEXT("Two state changes"),
					  Listener->ChangedDiscoveryIds.Num(), 2);
		});

		It(TEXT("should broadcast only a state change for a new source of known information"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();
			UAtlantisDiscoveryTestListener* Listener = Fixture->Listener.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Back"),
				{}
			);

			TestEqual(TEXT("Discovery acquired only once"),
					  Listener->AcquiredDiscoveryIds.Num(), 1);

			TestEqual(TEXT("Information unlocked only once"),
					  Listener->UnlockedInformationIds.Num(), 1);

			TestEqual(TEXT("Both state changes reported"),
					  Listener->ChangedDiscoveryIds.Num(), 2);
		});

		It(TEXT("should not broadcast events for repeated acquisitions"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();
			UAtlantisDiscoveryTestListener* Listener = Fixture->Listener.Get();

			for (int32 Index = 0; Index < 2; ++Index)
			{
				Subsystem->AcquireDiscovery(
					TEXT("TestDevice"),
					{TEXT("Appearance")},
					EDiscoverySourceType::Inspection,
					TEXT("Test.Device.Front"),
					{}
				);
			}

			TestEqual(TEXT("One Discovery acquired event"),
					  Listener->AcquiredDiscoveryIds.Num(), 1);

			TestEqual(TEXT("One information unlocked event"),
					  Listener->UnlockedInformationIds.Num(), 1);

			TestEqual(TEXT("One state changed event"),
					  Listener->ChangedDiscoveryIds.Num(), 1);
		});

		It(TEXT("should not broadcast events for failed acquisitions"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();
			UAtlantisDiscoveryTestListener* Listener = Fixture->Listener.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance"), TEXT("UnknownInformation")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			TestTrue(TEXT("No Discovery acquired events"),
					 Listener->AcquiredDiscoveryIds.IsEmpty());

			TestTrue(TEXT("No information unlocked events"),
					 Listener->UnlockedInformationIds.IsEmpty());

			TestTrue(TEXT("No state changed events"),
					 Listener->ChangedDiscoveryIds.IsEmpty());
		});

		It(TEXT("should commit acquisition state before broadcasting events"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();
			UAtlantisDiscoveryTestListener* Listener = Fixture->Listener.Get();

			int32 CallbackCount = 0;

			Listener->OnEventReceived = [this, Subsystem, &CallbackCount](FName DiscoveryId)
			{
				++CallbackCount;

				FDiscoveryState State;

				if (!TestTrue(TEXT("State accessible during callback"),
							  Subsystem->GetDiscoveryState(DiscoveryId, State)))
				{
					return;
				}

				TestTrue(TEXT("Appearance already acquired"),
						 State.AcquiredInformationIds.Contains(TEXT("Appearance")));

				TestTrue(TEXT("Function already acquired"),
						 State.AcquiredInformationIds.Contains(TEXT("Function")));

				TestEqual(TEXT("Acquisition history already recorded"),
						  State.Acquisitions.Num(), 1);

				if (State.Acquisitions.Num() != 1)
				{
					return;
				}

				TestEqual(TEXT("Source information already recorded"),
						  State.Acquisitions[0].InformationIds.Num(), 2);
			};

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance"), TEXT("Function")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			Listener->OnEventReceived = nullptr;

			TestEqual(TEXT("All four callbacks verified"), CallbackCount, 4);
		});
	});

	Describe(TEXT("Eureka"), [this]()
	{
		It(TEXT("should acquire knowledge using two acquired Discoveries"), [this]()
		{
			Fixture->AcquireEurekaInputs();

			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestConnection"),
				{TEXT("Conclusion")},
				EDiscoverySourceType::Eureka,
				TEXT("Test.Recipe"),
				{TEXT("TestDevice"), TEXT("TestLocation")}
			);

			TestEqual(TEXT("Eureka succeeds"), Outcome, EDiscoveryOutcome::Updated);
			TestTrue(TEXT("Conclusion acquired"),
					 Subsystem->HasInformation(TEXT("TestConnection"), TEXT("Conclusion")));

			TestTrue(TEXT("First input retained"),
					 Subsystem->HasInformation(TEXT("TestDevice"), TEXT("Appearance")));

			TestTrue(TEXT("Second input retained"),
					 Subsystem->HasInformation(TEXT("TestLocation"), TEXT("Location")));

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"),
						  Subsystem->GetDiscoveryState(TEXT("TestConnection"), State)))
			{
				return;
			}

			if (!TestEqual(TEXT("One acquisition source"), State.Acquisitions.Num(), 1))
			{
				return;
			}

			const FDiscoveryAcquisition& Acquisition = State.Acquisitions[0];

			TestEqual(TEXT("Eureka source recorded"),
					  Acquisition.SourceType, EDiscoverySourceType::Eureka);

			TestEqual(TEXT("Recipe source ID retained"),
					  Acquisition.SourceId, FName(TEXT("Test.Recipe")));

			TestEqual(TEXT("Two input Discoveries recorded"),
					  Acquisition.InputDiscoveryIds.Num(), 2);
		});

		It(TEXT("should normalize reversed Eureka inputs"), [this]()
		{
			Fixture->AcquireEurekaInputs();

			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome First = Subsystem->AcquireDiscovery(
				TEXT("TestConnection"),
				{TEXT("Conclusion")},
				EDiscoverySourceType::Eureka,
				TEXT("Test.Recipe"),
				{TEXT("TestLocation"), TEXT("TestDevice")}
			);

			const EDiscoveryOutcome Repeated = Subsystem->AcquireDiscovery(
				TEXT("TestConnection"),
				{TEXT("Conclusion")},
				EDiscoverySourceType::Eureka,
				TEXT("Test.Recipe"),
				{TEXT("TestDevice"), TEXT("TestLocation")}
			);

			TestEqual(TEXT("First combination succeeds"), First, EDiscoveryOutcome::Updated);
			TestEqual(TEXT("Reversed combination changes nothing"), Repeated, EDiscoveryOutcome::NoChange);

			FDiscoveryState State;
			if (!TestTrue(TEXT("State exists"),
						  Subsystem->GetDiscoveryState(TEXT("TestConnection"), State)))
			{
				return;
			}

			if (!TestEqual(TEXT("One acquisition source"), State.Acquisitions.Num(), 1))
			{
				return;
			}

			const TArray<FName>& Inputs = State.Acquisitions[0].InputDiscoveryIds;

			if (!TestEqual(TEXT("Two recorded inputs"), Inputs.Num(), 2))
			{
				return;
			}

			TestEqual(TEXT("First normalized input"), Inputs[0], FName(TEXT("TestDevice")));
			TestEqual(TEXT("Second normalized input"), Inputs[1], FName(TEXT("TestLocation")));
		});

		It(TEXT("should reject duplicate Eureka inputs"), [this]()
		{
			Fixture->AcquireEurekaInputs();

			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestConnection"),
				{TEXT("Conclusion")},
				EDiscoverySourceType::Eureka,
				TEXT("Test.Recipe"),
				{TEXT("TestDevice"), TEXT("TestDevice")}
			);

			TestEqual(TEXT("Combination rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Conclusion remains unacquired"),
					  Subsystem->HasDiscovery(TEXT("TestConnection")));
		});

		It(TEXT("should reject unacquired Eureka inputs"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Subsystem->AcquireDiscovery(
				TEXT("TestDevice"),
				{TEXT("Appearance")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.Device.Front"),
				{}
			);

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestConnection"),
				{TEXT("Conclusion")},
				EDiscoverySourceType::Eureka,
				TEXT("Test.Recipe"),
				{TEXT("TestDevice"), TEXT("TestLocation")}
			);

			TestEqual(TEXT("Combination rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Conclusion remains unacquired"),
					  Subsystem->HasDiscovery(TEXT("TestConnection")));
		});

		It(TEXT("should require exactly two Eureka inputs"), [this]()
		{
			Fixture->AcquireEurekaInputs();

			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const TArray<TArray<FName>> InvalidInputs =
			{
				{},
				{TEXT("TestDevice")},
				{TEXT("TestDevice"), TEXT("TestLocation"), TEXT("TestConnection")}
			};

			for (const TArray<FName>& Inputs : InvalidInputs)
			{
				const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
					TEXT("TestConnection"),
					{TEXT("Conclusion")},
					EDiscoverySourceType::Eureka,
					TEXT("Test.Recipe"),
					Inputs
				);

				TestEqual(TEXT("Invalid input count rejected"), Outcome, EDiscoveryOutcome::Failed);
			}

			TestFalse(TEXT("Conclusion remains unacquired"),
					  Subsystem->HasDiscovery(TEXT("TestConnection")));
		});

		It(TEXT("should reject Eureka inputs for other acquisition methods"), [this]()
		{
			Fixture->AcquireEurekaInputs();

			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const EDiscoveryOutcome Outcome = Subsystem->AcquireDiscovery(
				TEXT("TestConnection"),
				{TEXT("Conclusion")},
				EDiscoverySourceType::Inspection,
				TEXT("Test.InvalidSource"),
				{TEXT("TestDevice"), TEXT("TestLocation")}
			);

			TestEqual(TEXT("Acquisition rejected"), Outcome, EDiscoveryOutcome::Failed);
			TestFalse(TEXT("Conclusion remains unacquired"),
					  Subsystem->HasDiscovery(TEXT("TestConnection")));
		});
	});

	Describe(TEXT("Requirements"), [this]()
	{
		It(TEXT("should require an acquired Discovery"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			const FDiscoveryRequirement Requirement =
				Fixture->MakeRequirement(TEXT("TestDevice"));

			TestFalse(
				TEXT("Requirement initially unsatisfied"),
				Subsystem->IsRequirementSatisfied(Requirement)
			);

			Fixture->AcquireEurekaInputs();

			TestTrue(
				TEXT("Requirement satisfied after acquisition"),
				Subsystem->IsRequirementSatisfied(Requirement)
			);
		});

		It(TEXT("should require specific acquired information"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Fixture->AcquireEurekaInputs();

			TestTrue(
				TEXT("Acquired information satisfies requirement"),
				Subsystem->IsRequirementSatisfied(
					Fixture->MakeRequirement(
						TEXT("TestDevice"),
						TEXT("Appearance")
					)
				)
			);

			TestFalse(
				TEXT("Locked information does not satisfy requirement"),
				Subsystem->IsRequirementSatisfied(
					Fixture->MakeRequirement(
						TEXT("TestDevice"),
						TEXT("Function")
					)
				)
			);
		});

		It(TEXT("should require every requirement in All mode"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Fixture->AcquireEurekaInputs();

			FDiscoveryRequirementGroup Group;
			Group.Mode = EDiscoveryRequirementMode::All;
			Group.Requirements = {
				Fixture->MakeRequirement(TEXT("TestDevice"), TEXT("Appearance")),
				Fixture->MakeRequirement(TEXT("TestLocation"))
			};

			TestTrue(
				TEXT("All requirements satisfied"),
				Subsystem->IsRequirementGroupSatisfied(Group)
			);

			Group.Requirements.Add(
				Fixture->MakeRequirement(TEXT("TestDevice"), TEXT("Function"))
			);

			TestFalse(
				TEXT("One unsatisfied requirement fails the group"),
				Subsystem->IsRequirementGroupSatisfied(Group)
			);
		});

		It(TEXT("should require at least one requirement in Any mode"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			FDiscoveryRequirementGroup Group;
			Group.Mode = EDiscoveryRequirementMode::Any;
			Group.Requirements = {
				Fixture->MakeRequirement(TEXT("TestDevice"), TEXT("Appearance")),
				Fixture->MakeRequirement(TEXT("TestDevice"), TEXT("Function"))
			};

			TestFalse(
				TEXT("No requirements satisfied"),
				Subsystem->IsRequirementGroupSatisfied(Group)
			);

			Fixture->AcquireEurekaInputs();

			TestTrue(
				TEXT("One satisfied requirement passes the group"),
				Subsystem->IsRequirementGroupSatisfied(Group)
			);
		});

		It(TEXT("should evaluate empty requirement groups"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			FDiscoveryRequirementGroup Group;

			Group.Mode = EDiscoveryRequirementMode::All;

			TestTrue(
				TEXT("Empty All group is satisfied"),
				Subsystem->IsRequirementGroupSatisfied(Group)
			);

			Group.Mode = EDiscoveryRequirementMode::Any;

			TestFalse(
				TEXT("Empty Any group is unsatisfied"),
				Subsystem->IsRequirementGroupSatisfied(Group)
			);
		});

		It(TEXT("should reject invalid requirements"), [this]()
		{
			UDiscoverySubsystem* Subsystem = Fixture->Subsystem.Get();

			Fixture->AcquireEurekaInputs();

			TestFalse(
				TEXT("Unknown Discovery rejected"),
				Subsystem->IsRequirementSatisfied(
					Fixture->MakeRequirement(TEXT("UnknownDiscovery"))
				)
			);

			TestFalse(
				TEXT("Unknown information rejected"),
				Subsystem->IsRequirementSatisfied(
					Fixture->MakeRequirement(
						TEXT("TestDevice"),
						TEXT("UnknownInformation")
					)
				)
			);

			FDiscoveryRequirement Requirement =
				Fixture->MakeRequirement(TEXT("TestDevice"));

			Requirement.Discovery.DataTable = nullptr;

			TestFalse(
				TEXT("Missing data table rejected"),
				Subsystem->IsRequirementSatisfied(Requirement)
			);

			Requirement = Fixture->MakeRequirement(NAME_None);

			TestFalse(
				TEXT("Missing Discovery ID rejected"),
				Subsystem->IsRequirementSatisfied(Requirement)
			);
		});
	});

}

#endif