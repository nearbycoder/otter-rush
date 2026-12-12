#include "RushGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

void ARushController::FillStand(UStaticMeshComponent* Seats,int Team,int Sector)
{
    FRandomStream Random(4243+Sector*11);
    TArray<FTransform> Instances[6];
    const int Rows=PLATFORM_IOS || PLATFORM_ANDROID ? 6:9;
    for(int Row=0;Row<Rows;Row++)
    {
        int Tier=Rows==9?Row:FMath::RoundToInt(Row*1.6f);
        float Radius=1843+Tier*86;
        int Count=FMath::RoundToInt(Radius*PI/8/41);
        for(int Seat=0;Seat<Count;Seat++)
        {
            float Yaw=((Seat+.5f+Random.FRandRange(-.075f,.075f))/Count-.5f)*22.5f;
            FVector Offset=FRotator(0,Yaw,0).Vector()*(Radius+Random.FRandRange(-7,7));
            Offset.Z=127+Tier*53+Random.FRandRange(-3,4);
            int Variant=Random.RandRange(0,5);
            if(Variant==3 && Random.FRand()>.26f) Variant=2;
            float Size=Random.FRandRange(.91f,1.12f);
            FRotator Pose(Random.FRandRange(-10,4),180+Yaw+Random.FRandRange(-17,17),Random.FRandRange(-9,9));
            Instances[Variant].Emplace(Pose,Offset,FVector(Size));
            ++Spectators;
        }
    }
    for(int k=0;k<6;k++)
    {
        auto* Fans=NewObject<UInstancedStaticMeshComponent>(Stage);
        Fans->SetupAttachment(Seats);
        Fans->SetStaticMesh(Shape(FString::Printf(TEXT("Fan%d"),6*Team+k)));
        Fans->SetMaterial(0,Crowd);
        Fans->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Fans->SetCanEverAffectNavigation(false);
        Fans->SetCastShadow(false);
        Fans->RegisterComponent();
        Fans->AddInstances(Instances[k],false,false,false);
        Stands.Add({Fans,MoveTemp(Instances[k])});
        FixedStadium.Add({Fans,Fans->GetComponentTransform()});
    }
}

void ARushController::UpdateCrowd()
{
    Spectators=0;
    const float Density=Quality.Fraction(FRushQuality::Fans);
    // Each variant has its own stable, randomized seats in every section.
    // Sample across the full list so lower settings still fill the upper tiers.
    TArray<FTransform> Visible;
    for(auto& Stand:Stands)
    {
        const int Total=Stand.Fans.Num(),Count=FMath::RoundToInt(Total*Density);
        Spectators+=Count;
        if(Stand.Mesh->GetInstanceCount()==Count) continue;
        Stand.Mesh->ClearInstances();
        Visible.Reset(Count);
        for(int i=0;i<Count;i++) Visible.Add(Stand.Fans[i*Total/Count]);
        if(Count) Stand.Mesh->AddInstances(Visible,false,false,false);
    }
}
