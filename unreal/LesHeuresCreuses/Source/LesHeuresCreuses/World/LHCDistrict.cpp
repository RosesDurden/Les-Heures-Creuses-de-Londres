#include "World/LHCDistrict.h"
#include "World/LHCGeometry.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr double MToCm = 100.0;

	bool ReadLine(const TSharedPtr<FJsonObject>& Obj, TArray<FVector2D>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
		if (!Obj->TryGetArrayField(TEXT("p"), Points)) { return false; }
		for (const TSharedPtr<FJsonValue>& V : *Points)
		{
			const TArray<TSharedPtr<FJsonValue>>* XY = nullptr;
			if (V->TryGetArray(XY) && XY->Num() >= 2)
			{
				Out.Add(FVector2D((*XY)[0]->AsNumber() * MToCm, (*XY)[1]->AsNumber() * MToCm));
			}
		}
		return Out.Num() > 0;
	}
}

ALHCDistrict::ALHCDistrict()
{
	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Mesh"));
	Mesh->bUseAsyncCooking = true;
	RootComponent = Mesh;
}

void ALHCDistrict::BeginPlay()
{
	Super::BeginPlay();
	if (!Build())
	{
		UE_LOG(LogTemp, Warning, TEXT("ALHCDistrict %s : données absentes ou illisibles (%s). Lancez Scripts/setup_londres.py."), *GetName(), *DataFile);
	}
}

bool ALHCDistrict::Build()
{
	const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Londres"), DataFile);
	FString Text;
	if (DataFile.IsEmpty() || !FFileHelper::LoadFileToString(Text, *Path)) { return false; }

	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()) { return false; }

	FLHCMeshData Buildings, Roads, Water;
	const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;

	if (Root->TryGetArrayField(TEXT("buildings"), Items))
	{
		for (const TSharedPtr<FJsonValue>& V : *Items)
		{
			const TSharedPtr<FJsonObject> B = V->AsObject();
			TArray<FVector2D> Footprint;
			if (B.IsValid() && ReadLine(B, Footprint))
			{
				LHCAppendBuilding(Buildings, Footprint, B->GetNumberField(TEXT("h")) * MToCm);
			}
		}
	}
	auto Ribbons = [&](const TCHAR* Field, FLHCMeshData& Into, float Z)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Root->TryGetArrayField(Field, List)) { return; }
		for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject> R = V->AsObject();
			TArray<FVector2D> Line;
			if (R.IsValid() && ReadLine(R, Line)) { LHCAppendRibbon(Into, Line, R->GetNumberField(TEXT("w")) * MToCm, Z); }
		}
	};
	Ribbons(TEXT("roads"), Roads, 3.f);
	Ribbons(TEXT("rivers"), Water, 2.f);

	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	int32 Section = 0;
	auto Add = [&](FLHCMeshData& D, const FLinearColor& Color, bool bCollision)
	{
		if (D.Vertices.Num() == 0) { return; }
		Mesh->CreateMeshSection_LinearColor(Section, D.Vertices, D.Triangles, D.Normals, D.UVs, D.Colors, D.Tangents, bCollision);
		if (Base)
		{
			UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, this);
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			Mesh->SetMaterial(Section, Mat);
		}
		++Section;
	};
	Add(Buildings, FLinearColor(0.55f, 0.50f, 0.45f), true);
	Add(Roads, FLinearColor(0.06f, 0.06f, 0.07f), false);
	Add(Water, FLinearColor(0.05f, 0.18f, 0.40f), false);
	return Section > 0;
}
