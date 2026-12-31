#include "RTSMatch.h"
#include "RTSEntityCatalog.h"
#include "Engine/World.h"

const URTSEntityCatalog* ARTSCommander::OrderCatalog() const
{
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    return Cast<URTSEntityCatalog>(Match ? Match->Rules.Get() : RemoteRules.Get());
}

void ARTSCommander::RTSOrders(int32 TypeKey)
{
    const auto* Catalog=OrderCatalog();
    if (!Catalog || Catalog->Orders.IsEmpty()) return SpatialMessage(TEXT("No catalog orders"));
    for (const auto& Type:Catalog->Types)
    {
        if (!Type || Type->Key!=TypeKey) continue;
        const auto D=Type->ToDefinition();
        int32 Count=0;
        for (const auto& Row:Catalog->Orders)
        {
            const auto* Rule=Row.Rule();
            if (!Rule || !Rule->allows(D)) continue;
            using T=rts::OrderTarget;
            const TCHAR* Cmd=Rule->target==T::Point ? TEXT("RTSOrderAt") :
                Rule->target==T::None ? TEXT("RTSOrder") : TEXT("RTSOrderOn");
            const TCHAR* Args=Rule->target==T::Point ? TEXT(" X Y Z") : Rule->target==T::Entity ?
                TEXT(" EntityId") : Rule->target==T::QueueItem ? TEXT(" QueueId") : TEXT("");
            SpatialMessage(FString::Printf(TEXT("Type %d order %s %s%s -> %s"),TypeKey,Cmd,*Row.OrderId,Args,*Row.Verb));
            ++Count;
        }
        if (!Count) SpatialMessage(TEXT("No matching orders"));
        return;
    }
    SpatialMessage(TEXT("Unknown entity type"));
}

void ARTSCommander::RTSOrder(const FString& Id)
{
    DispatchOrder(Id,FVector::ZeroVector,0,false);
}

void ARTSCommander::RTSOrderAt(const FString& Id,double X,double Y,double Z)
{
    DispatchOrder(Id,FVector(X,Y,Z),0,true);
}

void ARTSCommander::RTSOrderOn(const FString& Id,int32 TargetId)
{
    if (TargetId<=0) return SpatialMessage(TEXT("Expected positive target ID"));
    DispatchOrder(Id,FVector::ZeroVector,TargetId,false);
}

void ARTSCommander::DispatchOrder(const FString& Id,FVector Point,int32 TargetId,bool AtPoint)
{
    const auto* Catalog=OrderCatalog();
    const auto* Row=Catalog ? Catalog->FindOrder(Id) : nullptr;
    const auto* Rule=Row ? Row->Rule() : nullptr;
    if (!Rule) return SpatialMessage(TEXT("Unknown catalog order ")+Id);
    if ((Rule->target==rts::OrderTarget::Point)!=AtPoint ||
        !Rule->validInput(TargetId,{Point.X,Point.Y,Point.Z}))
        return SpatialMessage(TEXT("Wrong target for order ")+Id);

    // A binding only chooses an existing typed request. The server resolves selection and ownership.
    switch (Rule->channel)
    {
    case rts::OrderChannel::Group: IssueOrder(Rule->action,Point,Rule->action==rts::Action::Stop,TargetId); break;
    case rts::OrderChannel::Production: RequestProduction(Rule->action,TargetId,Point); break;
    case rts::OrderChannel::Construction:
        if (Rule->action==rts::Action::CancelBuild) RTSCancelBuild();
        else if (Row->Building) RTSBuild(Row->Building->Key,Point.X,Point.Y,Point.Z);
        break;
    }
}
