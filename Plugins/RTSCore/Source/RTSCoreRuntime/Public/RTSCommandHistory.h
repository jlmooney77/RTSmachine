#pragma once
#include "RTSSimulationArchive.h"

namespace rts {
struct HistoryResult {
    enum class Status { Invalid, Diverged, Verified };
    Status status=Status::Invalid;
    Id tick=0,expected=0,actual=0,orders=0;
    const char* stage="format";
    bool verified() const { return status==Status::Verified; }
};

// One immutable starting snapshot followed by completed fixed ticks. This object
// belongs to the authority, never to a Model copy or a replicated snapshot.
class CommandHistory {
    using Codec=SimulationArchive;
    using Bytes=Codec::Bytes;
    static constexpr unsigned magic=0x48535452; // RTSH
    static constexpr unsigned version=1;
    static constexpr size_t maxEdits=1024;
    struct Edit {
        int kind=0; // Set, Add, then TimerAction + 2
        std::string name,value;
        int ticks=0;
    };
    struct Frame {
        Id tick=0,before=0,after=0,systems=0;
        bool paused=false,start=false;
        int objective=0;
        std::vector<Edit> edits;
        std::vector<Model::Entry> gameplay;
        std::vector<Economy::Order> trades;

        size_t count() const { return edits.size()+gameplay.size()+trades.size()+size_t(start); }
        void transfer(Codec& codec) {
            codec.fields(tick,paused,start,objective,before,after,systems);
            unsigned n=unsigned(edits.size());
            codec.io(n);
            if (!codec.ok || n>maxEdits) { codec.ok=false; return; }
            if (codec.input) edits.resize(n);
            for (auto& e:edits) {
                codec.fields(e.kind,e.name,e.value,e.ticks);
                if (e.kind<0 || e.kind>2+int(TimerAction::Reset)) codec.ok=false;
            }
            // Limit allocation even for a damaged collection length.
            codec.items=Model::commandLimit;
            codec.io(trades);
            codec.items=Model::commandLimit*65;
            codec.io(gameplay);
            if (gameplay.size()>Model::commandLimit) codec.ok=false;
        }
    };
    Bytes stream;
    Frame pending;
    Id first=0,last=0,sequence=0,orders=0;
    bool recording=false,inTick=false,hadStart=false,limited=false;
    std::deque<std::string> recent;

    static Id systemsHash(const Model& model,const MissionRuntime& mission) {
        Codec codec;
        auto planner=model.aiPlanner;
        codec.io(planner);
        if (mission.active()) {
            auto copy=mission;
            codec.io(copy);
        }
        return codec.ok ? Codec::digest(codec.buffer,codec.buffer.size()) : 0;
    }
    void limit() {
        recording=false;
        limited=true;
        pending={};
        inTick=false;
    }
    void remember(Id number,const std::string& kind) {
        if (recent.size()==12) recent.pop_front();
        recent.push_back("tick="+std::to_string(pending.tick)+(number?" sequence="+std::to_string(number):"")+" "+kind);
    }
    static bool submit(Model& model,const Model::Payload& payload) {
        return std::visit([&](const auto& order) {
            using T=std::decay_t<decltype(order)>;
            if constexpr (std::is_same_v<T,Command>) return model.submit(order);
            else if constexpr (std::is_same_v<T,Model::HealthChange>) return model.enqueueHealth(order);
            else if constexpr (std::is_same_v<T,ResearchOrder>) return model.requestResearch(order.player,order.id,order.cancel);
            else if constexpr (std::is_same_v<T,UpgradeOrder>) return model.requestUpgrade(order.player,order.id,order.enable);
            else if constexpr (std::is_same_v<T,AbilityOrder>) return model.requestAbility(order.player,order.caster,order.key,order.target);
            else if constexpr (std::is_same_v<T,TreatyOrder>) return model.requestTreaty(order.player,order.offer);
            else return model.submitFormation(order);
        },payload);
    }
    // Merge the queues by admission sequence. The normal model tick still
    // settles trades first, then executes the gameplay queue.
    static bool admit(const Frame& frame,Model& model,MissionRuntime& mission) {
        if (!model.setPaused(frame.paused) || (frame.start && !model.startMatch(frame.objective))) return false;
        for (const auto& edit:frame.edits) {
            if (edit.kind<2) {
                if (!mission.state().set(edit.name,edit.value,edit.kind==1)) return false;
            } else if (!mission.state().control(edit.name,TimerAction(edit.kind-2),edit.ticks)) return false;
        }
        size_t i=0,j=0;
        while (i<frame.gameplay.size() || j<frame.trades.size()) {
            const bool trade=i==frame.gameplay.size() || (j<frame.trades.size() &&
                frame.trades[j].stamp.sequence<frame.gameplay[i].stamp.sequence);
            const auto& stamp=trade ? frame.trades[j].stamp : frame.gameplay[i].stamp;
            if (stamp.sequence!=model.lastSequence()+1 || stamp.admitted!=model.time() ||
                stamp.execution!=frame.tick) return false;
            if (trade) {
                const auto& order=frame.trades[j++];
                if (!model.submitTrade(order.player,order.type,order.request,order.refund)) return false;
            } else if (!submit(model,frame.gameplay[i++].payload)) return false;
        }
        return true;
    }
public:
    static constexpr size_t maxBytes=Codec::maxBytes;
    bool active() const { return recording; }
    bool truncated() const { return limited; }
    Id startTick() const { return first; }
    Id lastTick() const { return last; }
    Id inputs() const { return orders; }
    const auto& tail() const { return recent; }

    bool begin(const SimulationState& state,std::string map) {
        const auto& model=state.model;
        if (recording || map.empty() || map.size()>1024 ||
            (model.phase()!=Phase::Running && model.phase()!=Phase::Paused)) return false;
        Bytes seed;
        if (!Codec::capture(state,seed)) return false;
        Codec header;
        unsigned id=magic,schema=version,wire=runtimeVersion.archiveWire(),length=unsigned(seed.size());
        header.fields(id,schema,wire,map,length);
        if (!header.ok || header.buffer.size()+seed.size()+8>=maxBytes) return false;
        header.buffer.insert(header.buffer.end(),seed.begin(),seed.end());
        *this=CommandHistory{};
        stream.swap(header.buffer);
        first=last=model.time();
        sequence=model.lastSequence();
        hadStart=model.startRequested;
        recording=true;
        return true;
    }
    void stop() { recording=false; pending={}; inTick=false; }
    void variable(std::string name,std::string value,bool add) {
        if (!recording) return;
        if (pending.edits.size()>=maxEdits || name.size()>64 || value.size()>65535) return limit();
        pending.edits.push_back({int(add),std::move(name),std::move(value),0});
    }
    void timer(std::string name,TimerAction action,int ticks) {
        if (!recording) return;
        if (pending.edits.size()>=maxEdits || name.size()>64) return limit();
        pending.edits.push_back({2+int(action),std::move(name),{},ticks});
    }
    void beforeTick(const Model& model) {
        if (!recording) return;
        if (inTick || model.time()!=last) return limit();
        inTick=true;
        pending.tick=last+1;
        pending.paused=model.isPaused();
        pending.start=model.startRequested && !hadStart;
        pending.objective=model.outcome().objective;
        pending.before=model.diagnosticHash();
        // Older commands are already in the seed or were generated by the
        // preceding tick's AI. Replay must produce those decisions itself.
        for (const auto& entry:model.pending)
            if (entry.stamp.sequence>sequence) pending.gameplay.push_back(entry);
        for (const auto& order:model.ledger.orders)
            if (order.stamp.sequence>sequence) pending.trades.push_back(order);
    }
    void afterTick(const Model& model,const MissionRuntime& mission) {
        if (!recording) return;
        if (!inTick || model.time()!=pending.tick) return limit();
        pending.after=model.diagnosticHash();
        pending.systems=systemsHash(model,mission);
        Codec packet;
        pending.transfer(packet);
        if (!packet.ok || !pending.systems || stream.size()+packet.buffer.size()+8>maxBytes) return limit();
        stream.insert(stream.end(),packet.buffer.begin(),packet.buffer.end());
        static constexpr const char* kinds[]={"command","health","research","upgrade","ability","treaty","formation"};
        if (pending.start) remember(0,"match start");
        for (const auto& edit:pending.edits) remember(0,(edit.kind<2?"variable ":"timer ")+edit.name);
        auto trade=pending.trades.begin();
        for (const auto& entry:pending.gameplay) {
            while (trade!=pending.trades.end() && trade->stamp.sequence<entry.stamp.sequence) {
                remember(trade->stamp.sequence,"trade player="+std::to_string(trade->player));
                ++trade;
            }
            std::string description=kinds[entry.payload.index()];
            if (const auto* order=std::get_if<Command>(&entry.payload))
                description+=" action="+std::to_string(int(order->action))+" player="+std::to_string(order->issuer)+
                    " target="+std::to_string(order->target);
            remember(entry.stamp.sequence,description);
        }
        for (;trade!=pending.trades.end();++trade)
            remember(trade->stamp.sequence,"trade player="+std::to_string(trade->player));
        orders+=pending.count();
        last=model.time();
        sequence=model.lastSequence();
        hadStart=model.startRequested;
        pending={};
        inTick=false;
        if (model.outcome().ended) stop();
    }
    bool exportBytes(Bytes& output) const {
        if (last==first) return false;
        output=stream;
        const Id hash=Codec::digest(stream,stream.size());
        for (unsigned i=0;i<8;++i) output.push_back(std::uint8_t(hash>>(8*i)));
        return true;
    }
private:
    friend class ReplayViewer;
    static bool seed(const Bytes& bytes,const std::string& map,Id content,SimulationState& state,size_t& pos) {
        if (bytes.size()<28 || bytes.size()>maxBytes) return false;
        Codec reader;
        reader.input=&bytes;
        const size_t end=bytes.size()-8;
        reader.pos=end;
        Id hash=0;
        reader.io(hash);
        if (hash!=Codec::digest(bytes,end)) return false;
        reader.pos=0;
        unsigned id=0,schema=0,wire=0,length=0;
        std::string world;
        reader.fields(id,schema,wire,world,length);
        if (!reader.ok || id!=magic || schema!=version || wire!=runtimeVersion.archiveWire() || world!=map ||
            reader.pos>=end || length>=end-reader.pos) return false;
        pos=reader.pos+length;
        return Codec::restore(Bytes(bytes.begin()+reader.pos,bytes.begin()+pos),content,state);
    }
    static HistoryResult next(const Bytes& bytes,size_t& pos,SimulationState& state,Id count) {
        using Status=HistoryResult::Status;
        auto& model=state.model;
        auto& mission=state.mission;
        Codec reader;
        reader.input=&bytes;
        reader.pos=pos;
        Frame frame;
        frame.transfer(reader);
        if (!reader.ok || reader.pos>bytes.size()-8 || frame.tick!=model.time()+1 || model.outcome().ended) return {};
        count+=frame.count();
        const bool accepted=admit(frame,model,mission);
        const auto before=model.diagnosticHash();
        if (!accepted || before!=frame.before)
            return {Status::Diverged,frame.tick,frame.before,before,count,"admission"};
        model.runTick();
        mission.advanceTick(model);
        const auto after=model.diagnosticHash();
        if (after!=frame.after) return {Status::Diverged,frame.tick,frame.after,after,count,"model"};
        const auto systems=systemsHash(model,mission);
        if (systems!=frame.systems) return {Status::Diverged,frame.tick,frame.systems,systems,count,"mission/planner"};
        model.drain();
        model.drainNotices();
        model.economy().drain();
        pos=reader.pos;
        return {Status::Verified,model.time(),0,after,count,"complete"};
    }
public:
    static HistoryResult verifyBytes(const Bytes& bytes,const std::string& map,Id content) {
        auto state=std::make_unique<SimulationState>();
        size_t pos=0;
        if (!seed(bytes,map,content,*state,pos)) return {};
        HistoryResult result;
        while (pos<bytes.size()-8) {
            result=next(bytes,pos,*state,result.orders);
            if (!result.verified()) break;
        }
        return result;
    }
};
}
