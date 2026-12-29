#pragma once

#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformMemory.h"
#include "RTSModel.h"

// One instance per opted-in development match. Exclude spawning and settling from timings.
struct FRTSPerformance
{
    static constexpr int32 Counts[]={2,64,256};
    int32 Phase=0;
    double Ready=0, Begin=0, Previous=0, TickSeconds=0;
    uint64 Ticks=0;
    int32 StartBytes=0, BeforeSpawn=0;
    TArray<double> Frames,AdvanceMicros;

    void Sample(UWorld& World,rts::Model& Model,uint64 Before,double Start,double Now)
    {
        if (Phase>=static_cast<int32>(UE_ARRAY_COUNT(Counts))) return;
        const auto* Driver=World.GetNetDriver();
        if (!Driver || Driver->ClientConnections.Num()!=1 || Model.state().size()!=static_cast<size_t>(Counts[Phase])) return;
        const auto* Peer=Driver->ClientConnections[0].Get();
        if (!Peer) return;
        const int32 Bytes=Peer->OutTotalBytes;
        if (!Ready) Ready=Now+3.;
        if (Now<Ready) return;
        if (!Begin)
        {
            Begin=Previous=Now;
            StartBytes=Bytes;
            return;
        }
        Frames.Add((Now-Previous)*1000.);
        Previous=Now;
        if (Model.time()>Before)
        {
            AdvanceMicros.Add((Now-Start)*1.e6);
            TickSeconds+=Now-Start;
            Ticks+=Model.time()-Before;
        }
        const double Elapsed=Now-Begin;
        if (Elapsed<5.) return;
        if (AdvanceMicros.IsEmpty()) return;
        AdvanceMicros.Sort();
        Frames.Sort();
        const auto Memory=FPlatformMemory::GetStats();
        UE_LOG(LogTemp,Display,TEXT("RTS_PERF count=%d seconds=%.6f ticks=%llu tick_us=%.4f frames=%d p95_ms=%.4f resident_bytes=%llu out_bytes=%d ramp_bytes=%d advances=%d advance_p95_us=%.4f"),
            Counts[Phase],Elapsed,static_cast<unsigned long long>(Ticks),TickSeconds*1.e6/FMath::Max<uint64>(1,Ticks),
            Frames.Num(),Frames[FMath::CeilToInt(Frames.Num()*.95)-1],
            static_cast<unsigned long long>(Memory.UsedPhysical),Bytes-StartBytes,Phase ? StartBytes-BeforeSpawn : 0,
            AdvanceMicros.Num(),AdvanceMicros[FMath::CeilToInt(AdvanceMicros.Num()*.95)-1]);
        if (++Phase>=static_cast<int32>(UE_ARRAY_COUNT(Counts))) return;
        BeforeSpawn=Bytes;
        Ready=Begin=TickSeconds=0;
        Ticks=0;
        Frames.Reset();
        AdvanceMicros.Reset();
        const int32 Owner=Model.state().begin()->second.owner;
        for (int32 I=Counts[Phase-1];I<Counts[Phase];++I)
        {
            const double X=(I/16-7.5)*155., Y=(I%16-7.5)*185.;
            if (!Model.submit({rts::Action::SpawnAt,Owner,1,0,{{X,Y,0.},{}}}))
            {
                UE_LOG(LogTemp,Error,TEXT("Performance fixture queue rejected"));
                return;
            }
        }
    }
};
