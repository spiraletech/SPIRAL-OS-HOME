#include "home/hakui_adapter.hpp"
#include "player/PlayerMovementController.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <stdexcept>
#include <utility>

namespace {
using namespace home;
constexpr std::array<const char*,7> names{"HOME","GODSPEED","FORGE","PROBE","HAKUI","FORM","SAELIS"};
// Local R07 test campus. HAKUI uses metres and Y-up; HOME stores integer mm.
// This mapping is confined to this slice, not imposed on other HOME worlds.
constexpr float width=4.0f;
constexpr float edge=width*3.5f;
struct Campus {
    VersionedWorld world{WorldId{2607}};
    std::array<ZoneId,7> zones{};
    EntityId avatar{};
    PlayerState player{};
    hakui::PlayerMovementController movement{};
    std::uint64_t next_id{1};
    // Walls bound the test campus. Actual departmental architecture is deferred.
    std::array<hakui::HorizontalCollider,4> walls{{
      {-edge-1,-edge,-6,6},{edge,edge+1,-6,6},
      {-edge-1,edge+1,-6,-5},{-edge-1,edge+1,5,6}
    }};
    Campus() {
        for(std::size_t i=0;i<names.size();++i) {
            ZoneCreateInfo info{};
            info.kind=ZoneKind::District; info.key="foundry."+std::to_string(i);
            info.display_name=names[i];
            auto zone=world.create_zone(info);
            if(!zone.ok()) throw std::runtime_error("campus zone creation");
            zones[i]=zone.value();
            if(i && !world.connect_zones(ZoneConnection{zones[i-1],zones[i],true,true,"campus.walk"}).ok())
                throw std::runtime_error("campus route creation");
        }
        auto entity=world.create_entity(EntityCreateInfo{EntityKind::Avatar,"foundry.operator","Operator"});
        if(!entity.ok()) throw std::runtime_error("avatar creation");
        avatar=entity.value();
        player.x=-3*width; // start in HOME, centre of first district
        Transform t=quantize(player);
        HakuiConsequenceBatch spawn{};
        spawn.id=WorldTransactionId{next_id++};
        spawn.expected_revision=world.revision(); spawn.authority="hakui.foundry";
        spawn.consequences={HakuiTransformConsequence{avatar,t},HakuiZoneConsequence{avatar,zones[0]}};
        if(!HakuiAdapter{world}.apply(spawn).ok()) throw std::runtime_error("avatar spawn");
    }
    static Transform quantize(const PlayerState& p) {
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(p.yaw) ||
           std::abs(p.x)>100||std::abs(p.y)>100||std::abs(p.z)>100||std::abs(p.yaw)>4)
            throw std::runtime_error("invalid local transform");
        Transform t{};
        t.position={std::llround(p.x*1000.0),std::llround(p.y*1000.0),std::llround(p.z*1000.0)};
        t.rotation.yaw=static_cast<std::int32_t>(std::llround(p.yaw*180000.0/std::numbers::pi));
        return t;
    }
    std::size_t district(float x) const {
        const int index=static_cast<int>(std::floor((x+edge)/width));
        if(index<0||index>=static_cast<int>(zones.size())) throw std::runtime_error("out of campus");
        return static_cast<std::size_t>(index);
    }
    bool tick(const hakui::MovementInput& input) {
        auto candidate=player;
        hakui::MovementEnvironment env{};
        env.floorMinimumX=-edge;env.floorMaximumX=edge;
        env.floorMinimumZ=-5;env.floorMaximumZ=5;env.spawnX=-3*width;env.colliders=walls;
        movement.update(candidate,input,1.0f/60.0f);
        const auto transform=quantize(candidate);
        const auto before=HakuiAdapter{world}.project();
        if(before.bodies.size()!=1||before.bodies.front().entity!=avatar) return false;
        const auto& body=before.bodies.front();
        const auto zone=zones[district(static_cast<float>(transform.position.x)/1000.0f)];
        HakuiConsequenceBatch batch{};
        batch.id=WorldTransactionId{next_id};batch.expected_revision=before.revision;batch.authority="hakui.foundry";
        if(transform!=body.transform) batch.consequences.push_back(HakuiTransformConsequence{avatar,transform});
        if(body.zone!=zone) {
            if(!body.zone||!world.topology().directly_traversable(*body.zone,zone)) return false;
            batch.consequences.push_back(HakuiZoneConsequence{avatar,zone});
        }
        if(!batch.consequences.empty()) {
            auto result=HakuiAdapter{world}.apply(batch);
            if(!result.ok()) return false;
            ++next_id;
        }
        player=candidate; // never accept physical state on rejected HOME mutation
        return true;
    }
    bool command(std::string_view command) {
        hakui::MovementInput input{};
        if(command=="east") input.right=1;
        else if(command=="west") input.right=-1;
        else if(command=="north") input.forward=1;
        else if(command=="south") input.forward=-1;
        else if(command=="jump") input.jumpPressed=true;
        else if(command!="wait") return false;
        for(int i=0;i<60;++i){if(!tick(input)) return false;input.jumpPressed=false;}
        return true;
    }
    void display() const {
        const auto& t=world.entities().find(avatar)->transform;
        auto index=district(static_cast<float>(t.position.x)/1000.0f);
        std::cout<<"[HAKUI] DISTRICT="<<names[index]<<" POSITION_MM="
                 <<t.position.x<<","<<t.position.y<<","<<t.position.z<<"\n";
        std::cout<<"[HOME] ";
        for(std::size_t i=0;i<names.size();++i) std::cout<<(i==index?"[*":"[")<<names[i]<<"] ";
        std::cout<<"\n";
    }
};
int self_test() {
    Campus c;
    const auto initial=c.world.revision();
    if(!c.command("wait")||c.world.revision()!=initial) return 1;
    if(!c.command("east")||c.world.topology().zone_of(c.avatar)!=c.zones[1]) return 2;
    const auto frame=HakuiAdapter{c.world}.project();
    if(frame.bodies.front().transform.position.x<=-12000||frame.revision==initial) return 3;
    HakuiConsequenceBatch stale{};
    stale.id=WorldTransactionId{99999};stale.expected_revision=initial;stale.authority="hakui.foundry";
    stale.consequences={HakuiTransformConsequence{c.avatar,Transform{}}};
    if(HakuiAdapter{c.world}.apply(stale).ok()||c.world.revision()!=frame.revision) return 4;
    auto restored=VersionedWorld::from_snapshot(c.world.snapshot());
    if(!restored.ok()) return 5;
    auto restored_world=std::move(restored).value();
    if(HakuiAdapter{restored_world}.project().bodies!=frame.bodies) return 5;
    for(int i=0;i<12;++i) if(!c.command("east")) return 6;
    if(c.world.topology().zone_of(c.avatar)!=c.zones[6]||c.player.x>=edge) return 7;
    c.display();
    std::cout<<"HAKUI_MOVEMENT_HOME_COMMIT_OK\n";
    return 0;
}
}
int main(int argc,char** argv) {
    try {
        if(argc==2&&std::string_view(argv[1])=="--self-test") return self_test();
        Campus c;c.display();
        if(argc>1) {
            for(int i=1;i<argc;++i){if(!c.command(argv[i]))return 2;c.display();}
        } else {
            std::cout<<"Commands: east west north south jump wait quit\n";
            for(std::string line;std::getline(std::cin,line)&&line!="quit";){
                if(!c.command(line)){std::cerr<<"Command rejected\n";continue;}c.display();
            }
        }
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
