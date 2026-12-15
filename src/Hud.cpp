#include "Movie.h"
#include "Runtime.h"
#include "Log.h"
#include <mutex>
#include <string>
#include <algorithm>
#include <cctype>

class ITaskDelegate {
public:
    virtual ~ITaskDelegate()=default;
    virtual void Run()=0;
};
namespace {
using V=GFxValue;
F4SETaskInterface* tasks{};
std::atomic<bool> queued{}, settingsDirty{};
std::atomic<GFxMovieView*> hud{};
std::mutex frameLock;
Frame latest{};
bool active{}, paused{}, hidden{};
bool separated{};
ULONGLONG nextSample{}, lastDraw{};
std::string previousText;
const char* lastFailure{};
void failure(const char* why) {
    if(lastFailure!=why) Log("HUD error: %s",why);
    lastFailure=why;
}
void invalidate() {
    ++epoch;
    ClearHistory();
}
bool inMenu() {
    auto ui=*reinterpret_cast<char**>(Engine::Base()+Offsets::g_ui);
    return !ui || *reinterpret_cast<unsigned*>(ui+0x1E0)!=0;
}
struct Update final:ITaskDelegate {
    unsigned generation=epoch.load();
    void Run() override {
        auto s=options.load();
        if (generation==epoch && !loading && (s.display || s.reticle) && !inMenu()) {
            Frame f=Sample(s,generation);
            std::lock_guard lock(frameLock);
            if (generation==epoch) latest=f;
        }
        queued=false;
    }
};
struct Point { double x{},y{}; };
double length(Point a, Point b) { return std::hypot(a.x-b.x,a.y-b.y); }
struct Viewport {
    double w,h;
    Point cross{};
    bool calibrated{};
    bool crossVisible{true};
    double opacity{1.};
    unsigned tint{0xFFFFFF};
    double px{},py{};
    bool project(const Engine::CameraInfo& c,Vec3 world,Point& p) const {
        Vec3 d=world-c.eye;
        float z=Dot(d,c.forward);
        if(z<=0.01f) return false;
        auto fr=c.frustum;
        p.x=w*(Dot(d,c.right)/z-fr.x)/(fr.y-fr.x);
        p.y=h*(fr.z-Dot(d,c.up)/z)/(fr.z-fr.w);
        return std::isfinite(p.x) && std::isfinite(p.y);
    }
    bool inside(Point p) const { return p.x>=0 && p.x<=w && p.y>=0 && p.y<=h; }
    bool clip(Point& a,Point& b) const {
        double lo=0,hi=1;
        double x=b.x-a.x,y=b.y-a.y;
        auto edge=[&](double d,double q) {
            if(!d) return q>=0;
            if(d<0) lo=std::max(lo,q/d); else hi=std::min(hi,q/d);
            return hi>=lo;
        };
        if(!edge(-x,a.x) || !edge(x,w-a.x) || !edge(-y,a.y) || !edge(y,h-a.y)) return false;
        b={a.x+hi*x,a.y+hi*y}; a={a.x+lo*x,a.y+lo*y}; return true;
    }
};
struct Canvas {
    V graphics;
    bool ok{true};
    void op(const char* name,std::initializer_list<V> args={}) {
        if(ok) ok=graphics.call(name,args);
    }
    void circle(Point p,double radius,unsigned color,bool fill=false) {
        op("lineStyle",{1.6,color,1.0});
        if(fill) op("beginFill",{color,1.0});
        op("drawCircle",{p.x,p.y,radius});
        if(fill) op("endFill");
    }
    void line(Point a,Point b,bool dashed) {
        const double n=length(a,b);
        if(n<0.5) return;
        const double step=dashed?std::max(14.,n/48.):n;
        for(double t=0;t<n;t+=step) {
            const double u=t/n,v=std::min(1.,(t+step*(dashed?0.56:1.))/n);
            op("moveTo",{a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u});
            op("lineTo",{a.x+(b.x-a.x)*v,a.y+(b.y-a.y)*v});
        }
    }
};
struct ScreenPath {
    Point points[25]{};
    unsigned count{};
    bool project(const Frame& frame,const Path& path,const Viewport& view) {
        for(unsigned i=0;i<path.count;i++)
            if(!view.project(frame.camera,path.points[i],points[i])) return false;
        count=path.count; return true;
    }
    bool same(const ScreenPath& p) const {
        if(!count || count!=p.count) return false;
        for(unsigned i=0;i<count;++i) if(length(points[i],p.points[i])>1.5) return false;
        return true;
    }
    void paint(Canvas& g,const Viewport& view,unsigned color,bool dashed,bool endpoint) const {
        if(!count) return;
        g.op("lineStyle",{dashed?1.6:2.6,color,0.96});
        for(unsigned i=1;i<count;++i) {
            Point a=points[i-1],b=points[i];
            if(view.clip(a,b)) g.line(a,b,dashed);
        }
        if(endpoint && view.inside(points[count-1])) g.circle(points[count-1],dashed?10.:7.,color);
    }
    std::string deviation(const Viewport& v) const {
        if(!count || !v.calibrated || !v.px) return "不可用";
        Point p=points[count-1];
        char buf[80];
        std::snprintf(buf,sizeof(buf),"%+.1f / %+.1f px",(p.x-v.cross.x)*v.px,(p.y-v.cross.y)*v.py);
        return buf;
    }
};
// Apply the local transforms up to (but excluding) the shared HUD root.
// A shader-only HUD has no accessible RGB transform, so draw white.
void readStyle(const V& clip,Viewport& v) {
    V visible;
    if(clip.get("visible",visible) && visible.kind()==2 && !(visible.integer&1u))
        v.crossVisible=false;
    const double alpha=clip.num("alpha");
    if(std::isfinite(alpha)) v.opacity*=std::clamp(alpha,0.,1.);
    V transform,color;
    if(!clip.get("transform",transform) || !transform.get("colorTransform",color)) return;
    auto channel=[&](unsigned shift,const char* mult,const char* offset) {
        return ((v.tint>>shift)&255u)*color.num(mult)+color.num(offset);
    };
    const double r=channel(16,"redMultiplier","redOffset");
    const double g=channel(8,"greenMultiplier","greenOffset");
    const double b=channel(0,"blueMultiplier","blueOffset");
    if(!std::isfinite(r+g+b)) return;
    auto byte=[](double n){ return static_cast<unsigned>(std::clamp(n,0.,255.)+.5); };
    v.tint=(byte(r)<<16)|(byte(g)<<8)|byte(b);
}
void calibrate(Movie m,Viewport& v,bool style) {
    V point;
    if(!m.make("flash.geom.Point",point)) return;
    for(auto key:{"root.CenterGroup_mc.HUDCrosshair_mc","root.HUDCrosshair_mc"}) {
        V cross,global;
        if(m.get(key,cross) && cross.call("localToGlobal",{point},&global)) {
            Point center{global.num("x"),global.num("y")};
            if(v.inside(center)) {
                v.cross=center;
                v.calibrated=true;
                if(style) {
                    readStyle(cross,v);
                    V group;
                    if(std::strstr(key,"CenterGroup_mc") && m.get("root.CenterGroup_mc",group))
                        readStyle(group,v);
                }
                break;
            }
        }
    }
    HWND window=GetForegroundWindow();
    DWORD pid{};
    RECT rect{};
    GetWindowThreadProcessId(window,&pid);
    if(pid==GetCurrentProcessId() && GetClientRect(window,&rect)) {
        v.px=rect.right/v.w;
        v.py=rect.bottom/v.h;
    }
}
const char* label(const char* key) {
    if(!strcmp(key,"barrelBlocked")) return "枪管受阻";
    if(!strcmp(key,"cameraBlocked")) return "镜头受阻";
    if(!strcmp(key,"insideBarrelLength")) return "贴身";
    if(!strcmp(key,"frontBlocked")) return "前方人物";
    if(!strcmp(key,"shiftBlocked")) return "横移受阻";
    if(!strcmp(key,"muzzleBlocked")) return "枪口受阻";
    if(!strcmp(key,"transition")) return "过渡";
    if(!strcmp(key,"sight")) return "镜头线";
    return "枪口";
}
bool drawReticle(Canvas& g,const Viewport& v,const Frame& f,Options s) {
    static unsigned generation{},weapon{};
    if(generation!=f.generation || weapon!=f.weaponId) separated=false;
    generation=f.generation;
    weapon=f.weaponId;
    const Path& path=f.paths[s.apply];
    Point p;
    if(!f.reticle || !v.crossVisible || v.opacity<=0 || f.initialOnly || !path.contact ||
       !v.project(f.camera,path.points[path.count-1],p) || !v.inside(p)) {
        separated=false;
        return false;
    }
    const double scale=v.h/1080.;
    if(!v.calibrated) failure("reticle: crosshair position unavailable, alignment unknown");
    separated=!v.calibrated || length(p,v.cross)>(separated?9.:14.)*scale;
    if(!separated && !s.reticleAlways && !f.blocked) return false;
    const double width=(f.blocked?2.:1.5)*scale;
    const double radius=5.*scale;
    g.op("lineStyle",{width+2.*scale,0x101010u,.55*v.opacity});
    g.op("drawCircle",{p.x,p.y,radius});
    g.op("lineStyle",{width,v.tint,(f.blocked?1.:.78)*v.opacity});
    g.op("drawCircle",{p.x,p.y,radius});
    return true;
}
std::string render(Canvas& g,Viewport& v,const Frame& f,Options s) {
    if(f.error) { separated=false; failure(f.error); return std::string("预览不可用  ")+f.error; }
    const bool ring=drawReticle(g,v,f,s);
    if(!f.debug) return {};
    ScreenPath paths[2];
    bool projected=true;
    for(int i=0;i<2;++i) if(!paths[i].project(f,f.paths[i],v)) projected=false;
    bool same=s.both && paths[0].same(paths[1]);
    constexpr unsigned colors[]{0xFF5050,0x50FF92};
    if(s.both && !same) paths[!s.apply].paint(g,v,colors[!s.apply],true,!f.initialOnly);
    paths[s.apply].paint(g,v,colors[s.apply],false,!f.initialOnly && !ring);
    if(!ring || separated) g.circle(v.cross,3.2,0xFFFFFF);
    for(unsigned i=0;i<f.count;++i) {
        Point p;
        if(v.project(f.camera,f.hits[i],p) && v.inside(p)) g.circle(p,3.,0xFFCE36,true);
    }
    char buf[768];
    std::snprintf(buf,sizeof(buf),"%s   %.1f m   %s %.0f%%  %s%s%s%s%s",
        s.apply?"修正开启":"原版 · 修正预览",f.shot.meters,label(f.shot.path),f.shot.blend*100.,
        same?"投影重合 ":"",f.initialOnly?"仅初始方向 ":f.curve?"估算曲线 ":"",
        f.beam?"光束 ":"",f.pellets>1?"霰弹中心 ":"",projected?"":"投影不完整");
    std::string text=buf;
    if(s.details) {
        std::snprintf(buf,sizeof(buf),"\n原版 %s    修正 %s    %.2f°\n过渡 %.1f–%.1f m    %s    弹着 %u%s%s",
            paths[0].deviation(v).c_str(),paths[1].deviation(v).c_str(),f.angle,
            s.distance()*0.6,s.distance(),v.calibrated?"准星坐标":"镜头中心参考",f.count,
            f.capped?"    分段上限":"",f.pellets>1 && f.cone<0?"    散布范围未知":"");
        text+=buf;
        if(f.shot.blockerMeters>=0) {
            std::snprintf(buf,sizeof(buf),"    近挡 %.2f m",f.shot.blockerMeters);
            text+=buf;
        }
        if(f.cone>=0) {
            std::snprintf(buf,sizeof(buf),"    %u 弹丸 · 模型散布 %.2f°",f.pellets,f.cone);
            text+=buf;
        }
    }
    return text;
}
bool layer(Movie m,const V& root,V& sprite,V& field) {
    V found;
    if(root.call("getChildByName",{"TPSAimFixLines"},&found) && found.valid()) {
        return root.call("getChildByName",{"TPSAimFixLines"},&sprite) &&
            sprite.call("getChildByName",{"TPSAimFixText"},&field) && field.valid();
    }
    previousText.clear();
    return m.make("flash.display.Sprite",sprite) && sprite.set("name","TPSAimFixLines") &&
        sprite.set("mouseEnabled",false) && sprite.set("mouseChildren",false) &&
        m.make("flash.text.TextField",field) && field.set("name","TPSAimFixText") &&
        field.set("selectable",false) && field.set("multiline",true) &&
        field.set("autoSize","left") && field.set("background",true) &&
        field.set("backgroundColor",0x111B24u) && field.set("textColor",0xFFFFFFu) &&
        sprite.call("addChild",{field}) && root.call("addChild",{sprite});
}
void tick(GFxMovieView* view) {
    static GFxMovieView* first{};
    if (first!=view) {
        first=view;
        Log("HUD enterFrame received view=%p registered=%p",view,hud.load());
    }
    if(view!=hud) return;
    auto now=GetTickCount64();
    // HUD can stop receiving enterFrame entirely while the menu is open.
    static ULONGLONG previousTick{};
    if(previousTick && now-previousTick>500) { invalidate(); settingsDirty=true; }
    previousTick=now;
    bool menu=loading || inMenu();
    if(menu && !paused) { invalidate(); settingsDirty=true; }
    paused=menu;
    if(!menu && settingsDirty.exchange(false)) ReloadSettings();
    auto s=options.load();
    Movie m(view);
    if(menu || (!s.display && !s.reticle && !badSettings)) {
        separated=false;
        if(active) {
            V root,sprite;
            if(m.get("root",root) && root.call("getChildByName",{"TPSAimFixLines"},&sprite) && sprite.valid())
                if(!root.call("removeChild",{sprite})) failure("removeChild");
            active=false;
        }
        return;
    }
    static unsigned announced=UINT32_MAX;
    if(announced!=epoch.load()) {
        announced=epoch.load();
        Log("HUD preview requested generation=%u aimOnly=%d",announced,s.aimOnly);
    }
    if(!badSettings && now>=nextSample && !queued.exchange(true)) {
        nextSample=now+33;
        tasks->AddTask(new Update);
    }
    Frame f;
    { std::lock_guard lock(frameLock); f=latest; }
    bool valid=f.generation==epoch && f.time && now>=f.time && now-f.time<250 && (f.shot.path || f.error);
    if(valid && f.time==lastDraw && active && !badSettings) return;
    if(!valid && !badSettings && (!active || hidden)) return;
    V root,sprite,field,stage;
    Canvas g;
    if(!m.get("root",root) || !root.get("stage",stage) || !layer(m,root,sprite,field) ||
        !sprite.get("graphics",g.graphics)) { failure("HUD layer unavailable"); return; }
    active=true;
    g.op("clear");
    if(!valid && !badSettings) {
        separated=false;
        if(!sprite.set("visible",false)) failure("HUD hide");
        hidden=true;
        lastDraw=0;
        return;
    }
    hidden=false;
    Viewport v{stage.num("stageWidth"),stage.num("stageHeight")};
    if(!(v.w>0 && v.h>0)) { failure("invalid stage dimensions"); return; }
    v.cross={v.w/2,v.h/2};
    calibrate(m,v,f.reticle);
    // Map stage coordinates back through the HUD root's scale and translation.
    V zero,local;
    const double sx=root.num("scaleX"),sy=root.num("scaleY");
    if(!m.make("flash.geom.Point",zero) || !root.call("globalToLocal",{zero},&local) ||
       !std::isfinite(sx+sy) || !sx || !sy || !sprite.set("x",local.num("x")) ||
       !sprite.set("y",local.num("y")) || !sprite.set("scaleX",1/sx) || !sprite.set("scaleY",1/sy) ||
       !sprite.set("visible",true) || !field.set("x",v.w*.04) || !field.set("y",v.h*.18)) {
        failure("HUD transform"); return;
    }
    auto text=badSettings?std::string("TPSAimFix 配置错误，请查看日志"):render(g,v,f,s);
    if(!g.ok) { failure("Scaleform graphics failed"); text="绘制失败，请查看日志"; }
    if(previousText!=text) {
        auto html=std::string("<font face='$MAIN_Font' size='17' color='#FFFFFF'>")+text+"</font>";
        if(!field.set("htmlText",html.c_str())) { failure("HUD text"); return; }
        previousText=text;
    }
    if(!field.set("visible",!text.empty())) failure("HUD text visibility");
    if (!lastDraw && !f.error && g.ok) Log("HUD first draw stage=%.0fx%.0f crosshair=%d path=%s",v.w,v.h,v.calibrated,f.shot.path?f.shot.path:"unavailable");
    lastDraw=f.time;
}
struct Handler final:Callback {
    void invoke(Args* args) override { tick(args->view); }
} handler;
bool attach(GFxMovieView* view,V*) {
    Movie movie(view);
    V root,info,url;
    if(!movie.get("root",root) || !root.get("loaderInfo",info) || !info.get("url",url)) {
        failure("Scaleform loaderInfo.url unavailable"); return true;
    }
    std::string name=url.str();
    std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    if(name.find("pausemenu")!=std::string::npos) settingsDirty=true;
    if(name.find("vatsmenu")!=std::string::npos) invalidate();
    const auto start=name.find_last_of("/\\");
    const auto file=name.substr(start==std::string::npos?0:start+1);
    if(!file.starts_with("hudmenu.")) return true;
    invalidate();
    hud=view;
    active=false;
    lastDraw=nextSample=0;
    if(movie.listen(root,&handler)) Log("HUD enterFrame attached %s",name.c_str());
    else failure("HUD enterFrame registration failed");
    return true;
}
void message(F4SEMessagingInterface::Message* msg) {
    using M=F4SEMessagingInterface;
    if(msg->type==M::kMessage_PreLoadGame) { loading=true; invalidate(); }
    if(msg->type==M::kMessage_PostLoadGame || msg->type==M::kMessage_NewGame || msg->type==M::kMessage_GameLoaded) {
        invalidate(); settingsDirty=true; loading=false;
    }
}
}
bool RegisterHud(const F4SEInterface* api) {
    tasks=static_cast<F4SETaskInterface*>(api->QueryInterface(kInterface_Task));
    auto flash=static_cast<F4SEScaleformInterface*>(api->QueryInterface(kInterface_Scaleform));
    auto messages=static_cast<F4SEMessagingInterface*>(api->QueryInterface(kInterface_Messaging));
    return tasks && messages && flash && messages->RegisterListener(api->GetPluginHandle(),"F4SE",message) &&
        flash->Register("TPSAimFix",attach);
}
