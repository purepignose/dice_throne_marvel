#include "strategy.inc"
// Replay the same decision policy as the window tests, over two separate TCP clients.
static int seatSeries(int seat, int left = Loki, int right = Doctor, int lane = 0) {
    assert(seat==0 || seat==1);
    Link l;
    assert(left >= 0 && left < 8 && right >= 0 && right < 8 && left != right);
    assert(lane >= 0 && lane <= 28);
    l.port += lane;
    if(seat==0) l.open(); else l.join("127.0.0.1");
    assert(l.error.empty());
    string key = "check-live-seats-";
    if (lane) key += to_string(left)+"-"+to_string(right)+"-";
    ofstream stats(key+to_string(seat)+".log");
    stats<<"match,host,first,turns,hp0,hp1,states,hostPriority,guestPriority,hostResponses,guestResponses"<<endl;
    for(int game=1;game<=100;game++) {
        const int h=(game+seat)%2 ? left : right;
        int first=-1, count=0, priority[2]{},responses[2]{};
        sf::Uint32 last=0;
        sf::Clock wait;
        string frames;
        while(true) {
            assert(wait.getElapsedTime().asSeconds()<20);
            if(l.rev==last || l.pending || l.state.is_null()){
                l.poll();
                assert(l.error.empty());
                if(l.rev==last || l.pending || l.state.is_null())continue;
            }
            wait.restart();
            auto &j=l.state;
            if(l.selecting()){
                last=l.rev;
                if(!j["locked"][seat].get<bool>()) {
                    if(j["cursor"][seat]!=h) l.move(Link::Browse,h);
                    else l.move(Link::Lock,h);
                }
                continue;
            }
            if(first<0) first=j["active"];
            else assert(l.rev==last+1);
            last=l.rev;
            if (count >= 4999 || (j["phase"] != Over && j["actor"] == seat && j["moves"].empty()))
                cerr << game << " " << j.dump() << endl;
            assert(++count<5000 && j["heroes"][seat]==h);
            json pub=j;
            for(auto k:{"hand","moves","me","intel","extra","cardBlocks"}) pub.erase(k);
            frames+=to_string(last)+" "+pub.dump()+"\n";
            int actor=j["actor"];
            if(j["reply"]!=""){
                ++responses[actor];
                if(actor==j["active"]) ++priority[actor];
                if(!seat){
                    const auto &r=l.game->replies.back();
                    assert(r.seat==actor && actor!=r.owner);
                    if(r.owner!=l.game->active) assert(actor==l.game->active);
                }
            }
            if(j["phase"]==Over) {
                // Test-only barrier after victory. Compare every revision, not just the final score.
                sf::Packet packet;
                l.peer.setBlocking(true);
                if(seat){
                    packet<<frames;
                    assert(l.peer.send(packet)==sf::Socket::Done);
                }else{
                    assert(l.peer.receive(packet)==sf::Socket::Done);
                    string other;
                    assert((packet>>other) && other==frames);
                }
                l.peer.setBlocking(false);
                stats<<game<<","<<(lane ? folder[game%2 ? left : right] : (game%2?"Loki":"Doctor"))<<","<<first<<","<<j["turn"]<<","
                     <<j["players"][0]["hp"]<<","<<j["players"][1]["hp"]<<","<<count<<","
                     <<priority[0]<<","<<priority[1]<<","<<responses[0]<<","<<responses[1]<<endl;
                if(game<100){
                    if(!seat){
                        l.game.reset();l.cursor.fill(Panther);l.locked.fill(false);l.sync();
                    }else l.state=nullptr;
                }
                break;
            }
            if(actor==seat){
                int move=choosePlay(j, h, getenv("CHECK_DISCARD_HAMMER") != nullptr);
                assert(move>=0);
                l.move(move);
            }else assert(j["moves"].empty());
        }
    }
    return 0;
}
