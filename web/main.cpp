#include "../../../tests/strategy.inc"
#include <emscripten.h>
static Link room;
static sf::RenderTarget surface;
static std::unique_ptr<UI> ui;
static double nextBot=0;

extern "C" {
// Reuse the native portrait crops. The menu and the in-game roster cannot drift apart.
EMSCRIPTEN_KEEPALIVE const char* roster_info(){
    static const std::string body=[]{
        json list=json::array();
        for(int h=0;h<Link::rosterSize;++h){
            const auto &f=fighters[h];
            std::string path=h==Panther ? root+"skills/introduce.png"
                                        : "assets/marvel/"+folder[h]+"/portrait.png";
            list.push_back({heroName[h],path,f.x,f.y,f.side});
        }
        return list.dump();
    }();
    return body.c_str();
}
EMSCRIPTEN_KEEPALIVE void begin_match(int mode,int bot) {
    room.online=true;
    room.host=mode!=1;
    room.solo=mode==2;
    if(room.solo){
        room.cursor[1]=std::clamp(bot,0,7);
        room.locked[1]=true;
    }
    ui=std::make_unique<UI>(surface,room);
    if(room.host)room.sync();
}
EMSCRIPTEN_KEEPALIVE int receive_packet(const char *packet) {
    try {
        // A peer browsing the roster leaves our own targets unchanged. Never
        // preserve input across our own acknowledgement or the start of play.
        bool browsing = room.selecting() && !room.pending;
        room.receive(packet);
        return browsing && room.selecting() ? 2 : 1;
    } catch (...) { return 0; }
}
EMSCRIPTEN_KEEPALIVE void input_key(int key,int wheel) {
    if(!ui || room.state.is_null())return;
    sf::Event e{};
    e.type=wheel?sf::Event::MouseWheelScrolled:sf::Event::KeyPressed;
    e.mouseWheelScroll.delta=wheel;
    e.key.code=sf::Keyboard::Key(key);
    ui->key(e);
}
EMSCRIPTEN_KEEPALIVE void paint(float x,float y,int clicked) {
    if(!ui || !room.online || room.state.is_null())return;
    try {
        ui->mouse={x,y};
        // An input made on the preceding snapshot must not confirm an unseen prompt.
        ui->clicked=clicked==1 && (room.selecting() || ui->last==room.rev);
        ui->released=clicked==2;
        ui->drop=ui->mouse;
        if(clicked==3)ui->drag=-1;
        ui->frame();
        if(room.solo && room.game && room.game->phase!=Over && room.game->actor==1){
            double now=emscripten_get_now();
            if(!nextBot)nextBot=now+550;
            if(now>=nextBot){
                auto j=room.view(1);
                int move=choosePlay(j,room.cursor[1]);
                if(move<0)throw std::runtime_error("自动玩家没有合法操作");
                room.apply(1,move,0,room.rev);
                nextBot=0;
            }
        }else nextBot=0;
    }catch(const std::exception &e){
        room.online=false;
        EM_ASM({Arena.fail(UTF8ToString($0))},e.what());
    }
}
EMSCRIPTEN_KEEPALIVE int match_ended(){
    return room.state.is_object() && room.state.value("phase",-1)==Over;
}
EMSCRIPTEN_KEEPALIVE const char* visible_state(){
    static std::string body;
    body=room.state.dump();
    return body.c_str();
}
}
int main(){return 0;}
