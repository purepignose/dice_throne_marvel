#pragma once
// Only the drawing operations used by src/ui. Coordinates remain in the 1440x900 game view.
#include <emscripten.h>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
namespace sf {
using Uint8=uint8_t;
struct Color {
    Uint8 r,g,b,a;
    constexpr Color(int r=0,int g=0,int b=0,int a=255):r(r),g(g),b(b),a(a){}
    static const Color Transparent;
    unsigned pack()const{return r|(g<<8)|(b<<16)|(unsigned(a)<<24);}
};
inline const Color Color::Transparent(0,0,0,0);
struct Vector2f {
    float x,y;
    constexpr Vector2f(float x=0,float y=0):x(x),y(y){}
    Vector2f operator+(Vector2f v)const{return {x+v.x,y+v.y};}
    Vector2f operator-(Vector2f v)const{return {x-v.x,y-v.y};}
    Vector2f operator*(float n)const{return {x*n,y*n};}
};
template<typename T> struct Rect {
    T left,top,width,height;
    constexpr Rect(T x=0,T y=0,T w=0,T h=0):left(x),top(y),width(w),height(h){}
    bool contains(Vector2f p)const{return p.x>=left && p.y>=top && p.x<left+width && p.y<top+height;}
};
using FloatRect=Rect<float>;
using IntRect=Rect<int>;
struct Clock {
    double start=emscripten_get_now();
    struct Time {float seconds; float asSeconds()const{return seconds;}};
    Time getElapsedTime()const{return {float((emscripten_get_now()-start)*.001)};}
};
struct String {
    std::string data;
    String(const char* s=""):data(s){}
    template<class It> static String fromUtf8(It a,It b){String v;v.data.assign(a,b);return v;}
    size_t offset(size_t n)const{
        for(size_t i=0;i<data.size();++i)
            if((data[i]&192)!=128 && n--==0)return i;
        return data.size();
    }
    size_t getSize()const{return std::count_if(data.begin(),data.end(),[](char c){return (c&192)!=128;});}
    String substring(size_t start,size_t n)const{
        String s;s.data=data.substr(offset(start),offset(start+n)-offset(start));return s;
    }
    std::string toUtf8()const{return data;}
    std::string toAnsiString()const{return data;}
};
struct Clipboard {static String getString(){return {};}};
struct Keyboard {enum Key{Left,Right,A,D,Enter,Escape,M,Tab,Space,F8,V};};
struct Event {
    enum Type{KeyPressed,MouseWheelScrolled,TextEntered} type;
    struct {Keyboard::Key code;bool control=false;}key;
    struct {float delta;}mouseWheelScroll;
    struct {unsigned unicode;}text;
};
struct Transform {
    float x=0,y=0,sx=1,sy=1,line=0;
    Color fill{255,255,255},edge=Color::Transparent;
    void setPosition(float a,float b){x=a;y=b;}
    void setScale(float a,float b){sx=a;sy=b;}
    void setFillColor(Color c){fill=c;}
    void setOutlineColor(Color c){edge=c;}
    void setOutlineThickness(float n){line=n;}
};
struct RectangleShape:Transform {Vector2f size;RectangleShape(Vector2f s):size(s){}};
struct ConvexShape:Transform {
    std::vector<Vector2f> points;
    ConvexShape(int n):points(n){}
    void setPoint(int i,Vector2f p){points[i]=p;}
};
struct CircleShape:ConvexShape {
    CircleShape(float r,int n):ConvexShape(n){
        for(int i=0;i<n;++i){float t=6.2831853f*i/n;points[i]={r+r*sinf(t),r-r*cosf(t)};}
    }
};
struct Font {
    bool bold=false;
    bool loadFromFile(std::string path){bold=path.find("bd.")!=std::string::npos;return true;}
};
struct Text:Transform {
    enum Style{Italic};
    String s;
    int size;
    bool bold,italic=false;
    float ox=0,oy=0,angle=0;
    Text(String s,const Font &font,int n):s(s),size(n),bold(font.bold){}
    void setStyle(Style){italic=true;}
    void setOrigin(float a,float b){ox=a;oy=b;}
    void setRotation(float a){angle=a;}
    FloatRect getLocalBounds()const{
        float w=EM_ASM_DOUBLE({return Arena.measure(UTF8ToString($0),$1,$2,$3)},s.data.c_str(),size,int(bold),int(italic));
        return {0,0,w,float(size)};
    }
    FloatRect getGlobalBounds()const{
        auto r=getLocalBounds();return {x,y,r.width*sx,r.height*sy};
    }
};
struct Size {int x=0,y=0;};
struct Image {
    int id=0;
    IntRect rect;
    std::vector<uint32_t> pixels;
    Size getSize()const{return {rect.width,rect.height};}
    bool loadFromFile(const std::string &path,IntRect crop={}){
        id=EM_ASM_INT({return Arena.asset(UTF8ToString($0))},path.c_str());
        if(!id)return false;
        rect=crop.width?crop:IntRect(0,0,EM_ASM_INT({return Arena.items[$0].w},id),EM_ASM_INT({return Arena.items[$0].h},id));
        return true;
    }
    void create(int w,int h){rect={0,0,w,h};pixels.resize(w*h);}
    uint32_t getPixel(int x,int y){
        if(pixels.empty()){
            pixels.resize(rect.width*rect.height);
            EM_ASM({HEAPU8.set(Arena.readPixels($0),$1)},id,pixels.data());
        }
        return pixels.at(y*rect.width+x);
    }
    void setPixel(int x,int y,uint32_t c){pixels[y*rect.width+x]=c;}
    void setPixel(int x,int y,Color c){setPixel(x,y,c.pack());}
};
struct Texture:Image {
    bool loadFromImage(const Image &im,IntRect crop={}){
        rect=crop.width?crop:im.rect;
        id=im.id;
        if(!id)id=EM_ASM_INT({return Arena.upload(HEAPU8,$0,$1,$2)},im.pixels.data(),rect.width,rect.height);
        return true;
    }
    void setSmooth(bool){}
    void generateMipmap(){}
};
struct Sprite:Transform {
    float ox=0,oy=0,angle=0;
    void setOrigin(float a,float b){ox=a;oy=b;}
    void setRotation(float degrees){angle=degrees;}
    int id;
    IntRect base,rect;
    Sprite(const Texture &t,IntRect r={}):id(t.id),base(t.rect),rect(t.rect){if(r.width)setTextureRect(r);}
    void setTextureRect(IntRect r){rect={base.left+r.left,base.top+r.top,r.width,r.height};}
    void setColor(Color c){fill=c;}
    FloatRect getLocalBounds()const{return {0,0,float(rect.width),float(rect.height)};}
};
enum PrimitiveType{Lines,Quads,TriangleFan};
struct Vertex {Vector2f position;Color color;};
struct VertexArray:std::vector<Vertex>{
    PrimitiveType type;
    VertexArray(PrimitiveType type,int n):std::vector<Vertex>(n),type(type){}
};
struct RenderTarget {
    void clear(Color c){EM_ASM({Arena.clear($0)},c.pack());}
    void draw(const RectangleShape &r){
        EM_ASM({Arena.rect($0,$1,$2,$3,$4,$5,$6)},r.x,r.y,r.size.x,r.size.y,r.fill.pack(),r.line,r.edge.pack());
    }
    void draw(const Text &t){
        EM_ASM({Arena.label(UTF8ToString($0),$1,$2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12,$13)},
               t.s.data.c_str(),t.x,t.y,t.size,int(t.bold),int(t.italic),t.sx,t.sy,t.ox,t.oy,t.angle,t.fill.pack(),t.line,t.edge.pack());
    }
    void draw(const Sprite &s){
        auto r=s.rect;
        EM_ASM({Arena.sprite($0,$1,$2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12)},s.id,r.left,r.top,r.width,r.height,s.x,s.y,s.sx,s.sy,int(s.fill.a),s.ox,s.oy,s.angle);
    }
    void draw(const ConvexShape &s){
        EM_ASM({Arena.shape(HEAPF32,$0,$1,$2,$3,$4,$5,$6)},s.points.data(),int(s.points.size()),s.x,s.y,s.fill.pack(),s.line,s.edge.pack());
    }
    void draw(const Vertex *v,int n,PrimitiveType type){
        static_assert(sizeof(Vertex)==12);
        EM_ASM({Arena.vertices(HEAPF32,HEAPU32,$0,$1,$2)},v,n,int(type));
    }
    void draw(const VertexArray &v){draw(v.data(),v.size(),v.type);}
};
}
