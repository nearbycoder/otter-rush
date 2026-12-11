#include "ReefBakeCommandlet.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCameraPositionWS.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "UObject/SavePackage.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

UReefBakeCommandlet::UReefBakeCommandlet()
{
    IsEditor=true;
    IsClient=false;
    IsServer=false;
    LogToConsole=true;
}
namespace
{
template<class T> T* Asset(const FString& Name)
{
    UPackage* Package=CreatePackage(*FString(TEXT("/Game/Reef/")+Name));
    Package->FullyLoad();
    return NewObject<T>(Package,*Name,RF_Public|RF_Standalone);
}
bool Save(UObject* Object)
{
    UPackage* Pkg=Object->GetOutermost();
    FAssetRegistryModule::AssetCreated(Object);
    Pkg->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    Args.SaveFlags=SAVE_NoError;
    FString File=FPackageName::LongPackageNameToFilename(Pkg->GetName(),FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Pkg,Object,*File,Args);
}
UMaterial* Shader(const FString& Name)
{
    FString Code;
    const bool Frame=Name==TEXT("Net") || Name==TEXT("Ribs");
    auto Read=[](const FString& File, FString& Out)
    {
        return FFileHelper::LoadFileToString(Out,*(FPaths::ProjectDir()/TEXT("Shaders")/(File+TEXT(".ush"))));
    };
    if(!Read(Name,Code)) return nullptr;
    if(Frame)
    {
        FString Finish;
        if(!Read(TEXT("Surface"),Finish)) return nullptr;
        Code+=TEXT("\n")+Finish;
    }
    UMaterial* Mat=Asset<UMaterial>(TEXT("M_")+Name);
    Mat->SetShadingModel(MSM_Unlit);
    Mat->TwoSided=true;
    Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    auto* Node=NewObject<UMaterialExpressionCustom>(Mat);
    Mat->GetExpressionCollection().AddExpression(Node);
    Node->Inputs.Reset();
    Node->Code=Code;
    Node->Description=Name;
    Node->OutputType=CMOT_Float3;
    Node->MaterialExpressionEditorX=-340;
    auto Add=[&](UMaterialExpression* Expr,FName Key)
    {
        Expr->MaterialExpressionEditorX=-770;
        Expr->MaterialExpressionEditorY=Node->Inputs.Num()*178;
        Mat->GetExpressionCollection().AddExpression(Expr);
        FCustomInput& Item=Node->Inputs.AddDefaulted_GetRef();
        Item.InputName=Key;
        Item.Input.Connect(0,Expr);
    };
    auto* Position=NewObject<UMaterialExpressionWorldPosition>(Mat);
    Position->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
    Add(Position,TEXT("Pt"));
    Add(NewObject<UMaterialExpressionCameraVectorWS>(Mat),TEXT("Eye"));
    Add(NewObject<UMaterialExpressionCameraPositionWS>(Mat),TEXT("Cam"));
    Add(NewObject<UMaterialExpressionPixelNormalWS>(Mat),TEXT("Norm"));
    Add(NewObject<UMaterialExpressionVertexColor>(Mat),TEXT("Dye"));
    auto* UV=NewObject<UMaterialExpressionTextureCoordinate>(Mat);
    Add(UV,TEXT("Coords"));
    auto* Seconds=NewObject<UMaterialExpressionScalarParameter>(Mat);
    Seconds->ParameterName=TEXT("Seconds");
    Add(Seconds,Seconds->ParameterName);
    if(Name==TEXT("Water") || Name==TEXT("Underwater") || Name==TEXT("Crowd"))
    {
        auto* Waves=NewObject<UMaterialExpressionCustom>(Mat);
        Mat->GetExpressionCollection().AddExpression(Waves);
        Waves->Inputs.Reset();
        FCustomInput& Local=Waves->Inputs.AddDefaulted_GetRef();
        Local.InputName=TEXT("SurfacePt"); Local.Input.Connect(0,Position);
        FCustomInput& Clock=Waves->Inputs.AddDefaulted_GetRef();
        Clock.InputName=TEXT("ClockTime"); Clock.Input.Connect(0,Seconds);
        Waves->MaterialExpressionEditorX=-340; Waves->MaterialExpressionEditorY=730;
        Waves->OutputType=CMOT_Float3;
        if(Name==TEXT("Crowd"))
        {
            auto* Cheer=NewObject<UMaterialExpressionScalarParameter>(Mat);
            Cheer->ParameterName=TEXT("Cheer");
            Add(Cheer,Cheer->ParameterName);
            auto& Kind=Waves->Inputs.AddDefaulted_GetRef();
            Kind.InputName=TEXT("Layer"); Kind.Input.Connect(0,UV);
            auto& Reaction=Waves->Inputs.AddDefaulted_GetRef();
            Reaction.InputName=TEXT("Reaction"); Reaction.Input.Connect(0,Cheer);
        }
        FString Motion=Name==TEXT("Crowd")?TEXT("WaveStand.ush"):TEXT("Swells.ush");
        if(!FFileHelper::LoadFileToString(Waves->Code,*(FPaths::ProjectDir()/TEXT("Shaders")/Motion))) return nullptr;
        Waves->RebuildOutputs();
        Mat->GetEditorOnlyData()->WorldPositionOffset.Connect(0,Waves);
    }
    if(Name==TEXT("Water"))
    {
        auto* Split=NewObject<UMaterialExpressionScalarParameter>(Mat);
        Split->ParameterName=TEXT("SplitPlay");
        Add(Split,Split->ParameterName);
        for(int i=0;i<10;i++)
        {
            auto* Track=NewObject<UMaterialExpressionVectorParameter>(Mat);
            Track->ParameterName=i<5?FName(*FString::Printf(TEXT("Track%d"),i)):
                i<9?FName(*FString::Printf(TEXT("Flow%d"),i-5)):FName(TEXT("Blast"));
            Track->DefaultValue=FLinearColor(4000,4000,0);
            Add(Track,Track->ParameterName);
        }
    }
    if(Frame || Name==TEXT("Glass") || Name==TEXT("Underwater"))
    {
        Mat->BlendMode=BLEND_Translucent;
        auto& Alpha=Node->AdditionalOutputs.AddDefaulted_GetRef();
        Alpha.OutputName=TEXT("AlphaOut");
        Alpha.OutputType=CMOT_Float1;
    }
    Node->RebuildOutputs();
    if(Frame || Name==TEXT("Glass") || Name==TEXT("Underwater")) Mat->GetEditorOnlyData()->Opacity.Connect(1,Node);
    Mat->GetEditorOnlyData()->EmissiveColor.Connect(0,Node);
    Mat->PreEditChange(nullptr);
    Mat->PostEditChange();
    return Save(Mat)?Mat:nullptr;
}
// Blender's exported vertices have split normals. The last float selects the surface finish.
bool Mesh(FMemoryReader& Reader,UMaterial* Surface)
{
    char Label[48]={};
    Reader.Serialize(Label,48);
    int32 V=0,T=0;
    Reader<<V<<T;
    if(V<=0 || V>1000000 || T<=0 || T>2000000 || Reader.IsError()) return false;
    FString Name=TEXT("SM_")+FString(UTF8_TO_TCHAR(Label));
    UE_LOG(LogTemp,Display,TEXT("%s  %d verts  %d triangles"),*Name,V,T);
    UStaticMesh* Model=Asset<UStaticMesh>(Name);
    FStaticMeshSourceModel& Src=Model->AddSourceModel();
    Src.BuildSettings.bRecomputeNormals=false;
    Src.BuildSettings.bRecomputeTangents=false;
    Src.BuildSettings.bGenerateLightmapUVs=false;
    Src.BuildSettings.bRemoveDegenerates=true;
    Model->GetStaticMaterials().Add(FStaticMaterial(Surface,TEXT("Finish"),TEXT("Finish")));
    FMeshDescription* Data=Model->CreateMeshDescription(0);
    FStaticMeshAttributes Attr(*Data);
    Attr.Register();
    auto Pos=Attr.GetVertexPositions();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    auto Colors=Attr.GetVertexInstanceColors();
    auto UV=Attr.GetVertexInstanceUVs();
    UV.SetNumChannels(1);
    Data->ReserveNewVertices(V);
    Data->ReserveNewVertexInstances(V);
    Data->ReserveNewTriangles(T);
    FPolygonGroupID Group=Data->CreatePolygonGroup();
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Finish");
    for(int32 i=0;i<V;i++)
    {
        float f[10];
        Reader.Serialize(f,sizeof(f));
        if(Reader.IsError()) return false;
        FVertexID Id=Data->CreateVertex();
        FVertexInstanceID Instance=Data->CreateVertexInstance(Id);
        Pos[Id]={f[0],f[1],f[2]};
        FVector3f N(f[3],f[4],f[5]);
        Normals[Instance]=N;
        FVector3f Tan,Bit;
        N.FindBestAxisVectors(Tan,Bit);
        Tangents[Instance]=Tan;
        Signs[Instance]=1;
        Colors[Instance]=FVector4f(f[6],f[7],f[8],1);
        UV.Set(Instance,0,FVector2f(f[9],0));
    }
    for(int32 i=0;i<T;i++)
    {
        int32 A=0,B=0,C=0;
        Reader<<A<<B<<C;
        if(Reader.IsError() || std::min({A,B,C})<0 || std::max({A,B,C})>=V) return false;
        FVertexInstanceID Ids[]={FVertexInstanceID(A),FVertexInstanceID(C),FVertexInstanceID(B)};
        Data->CreateTriangle(Group,Ids);
    }
    Model->CommitMeshDescription(0);
    Model->Build(false);
    return Save(Model);
}
}
int32 UReefBakeCommandlet::Main(const FString& Params)
{
    if(!Params.Contains(TEXT("ShadersOnly")))
    {
        FImage Image;
        if(!FImageUtils::LoadImage(*(FPaths::ProjectSavedDir()/TEXT("Wordmark.png")),Image)) return 6;
        UPackage* Pkg=CreatePackage(TEXT("/Game/Reef/T_Wordmark"));
        Pkg->FullyLoad();
        auto* Logo=FImageUtils::CreateTexture(ETextureClass::TwoD,Image, Pkg, TEXT("T_Wordmark"),RF_Public|RF_Standalone,false);
        if(!Logo) return 7;
        Logo->CompressionSettings=TC_EditorIcon;
        Logo->LODGroup=TEXTUREGROUP_UI;
        Logo->MipGenSettings=TMGS_SimpleAverage;
        Logo->NeverStream=true;
        Logo->PostEditChange();
        if(!Save(Logo)) return 8;
        if(Params.Contains(TEXT("LogoOnly"))) return 0;
    }
    auto* Surface=Shader(TEXT("Surface"));
    if(!Surface || !Shader(TEXT("Water")) || !Shader(TEXT("Underwater")) || !Shader(TEXT("Sky")) || !Shader(TEXT("Glass")) || !Shader(TEXT("Crowd")) || !Shader(TEXT("Ribs")) || !Shader(TEXT("Net"))) return 1;
    if(Params.Contains(TEXT("ShadersOnly"))) return 0;
    TArray<uint8> File;
    if(!FFileHelper::LoadFileToArray(File,*(FPaths::ProjectSavedDir()/TEXT("Reef.bin")))) return 2;
    FMemoryReader Reader(File);
    int32 Num=0; Reader<<Num;
    if(Num<1 || Num>256) return 3;
    for(int32 i=0;i<Num;i++) if(!Mesh(Reader,Surface)) return 4;
    return Reader.AtEnd()?0:5;
}
