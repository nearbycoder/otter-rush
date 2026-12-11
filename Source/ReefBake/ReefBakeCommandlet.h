#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ReefBakeCommandlet.generated.h"

UCLASS()
class UReefBakeCommandlet final : public UCommandlet
{
    GENERATED_BODY()
public:
    UReefBakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
