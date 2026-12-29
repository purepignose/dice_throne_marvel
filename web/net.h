#pragma once
#include "rematch.h"
#include <emscripten.h>
#include <memory>

// Same UI contract as src/net.h. The host owns the Game; the guest gets view(1) only.
struct Link {
    enum Pick { Browse=-10, Lock=-11, Unlock=-12 };
    static constexpr int panther=Panther, rosterSize=HeroCount;
    std::array<int,2> cursor{Panther,Panther};
    std::array<bool,2> locked{};
    std::unique_ptr<Game> game;
    Rematch rematch;
    json state;
    unsigned rev=0, request=0, ack=0;
    bool online=false, waiting=false, pending=false, host=false, solo=false;
    std::string ip,error;
    bool selecting()const{return state.is_object() && state.value("selecting",false);}
    json view(int seat) {
        if(game)return rematch.view(*game,seat,solo);
        return {{"selecting",true},{"me",seat},{"cursor",cursor},{"locked",locked}};
    }
    void send(const json &packet){
        auto body=packet.dump();
        EM_ASM({Arena.send(UTF8ToString($0))},body.c_str());
    }
    void sync(){
        ++rev;
        state=view(0);
        if(!solo)send({rev,ack,view(1)});
    }
    void apply(int seat,int index,int mask,unsigned version){
        if(game){
            if(game->phase==Over){
                if(version==rev)rematch.respond(seat,index,game,locked,solo);
            }else if(index>=0 && version==rev && mask>=0 && mask<32)
                game->act(seat,index,mask);
        }else if(index==Unlock)locked[seat]=false;
        else if(!locked[seat] && mask>=0 && mask<rosterSize && playable(mask)){
            if(index==Browse)cursor[seat]=mask;
            if(index==Lock && cursor[seat]==mask){
                locked[seat]=true;
                if(locked[0] && locked[1])game=std::make_unique<Game>(cursor[0],cursor[1]);
            }
        }
        sync();
    }
    void move(int index,int mask=0){
        if(!online || pending)return;
        if(host)apply(0,index,mask,rev);
        else {
            pending=true;
            send({rev,++request,index,mask});
        }
    }
    void receive(const char *body){
        auto p=json::parse(body,nullptr,false);
        if(!p.is_array() || p.size()!=(host?4:3) || !p[0].is_number_unsigned() || !p[1].is_number_unsigned())
            throw std::runtime_error("无效联机消息");
        if(host){
            if(p[1]!=ack+1 || !p[2].is_number_integer() || !p[3].is_number_integer())
                throw std::runtime_error("操作序号不符");
            ++ack;
            apply(1,p[2],p[3],p[0]);
        }else{
            if(p[0]!=rev+1 || p[1]>request || !p[2].is_object() || p[2].value("me",-1)!=1)
                throw std::runtime_error("对局版本不符");
            rev=p[0];
            pending=p[1]!=request;
            state=std::move(p[2]);
        }
    }
    void close(){online=false;EM_ASM({Arena.leave()});}
    // The browser lobby handles session creation before entering the shared UI.
    void open(){}
    void join(const std::string &){}
};
