#pragma once
#include <emscripten.h>
#include <string>
namespace sf {
struct SoundBuffer {
    std::string path;
    bool loadFromFile(const std::string &file){path=file;return true;}
};
struct Sound {
    enum State {Stopped,Playing};
    State state=Stopped;
    std::string path;
    float volume=0;
    bool loop=false;
    void setBuffer(const SoundBuffer &buffer){path=buffer.path;}
    void setLoop(bool l){loop=l;}
    void setVolume(float v){
        volume=v;
        EM_ASM({Arena.volume(UTF8ToString($0),$1)},path.c_str(),v);
    }
    State getStatus()const{return state;}
    void play(){
        state=Playing;
        EM_ASM({Arena.sound(UTF8ToString($0),$1,$2)},path.c_str(),volume,int(loop));
    }
    void stop(){
        if(state==Playing)EM_ASM({Arena.stop(UTF8ToString($0))},path.c_str());
        state=Stopped;
    }
};
}
