#pragma once
#include "Engine.h"
#include "Log.h"
#include <initializer_list>

// GFx ABI from F4SE 0.6.23 ScaleformValue / ScaleformMovie.
// Managed values belong to the current movie and never cross a frame boundary.
class GFxValue {
public:
    void* api{};
    unsigned type{};
    union { void* object{}; double real; const char* string; unsigned integer; };
    void* extra{};
    GFxValue()=default;
    GFxValue(double n):type(5),real(n){}
    GFxValue(unsigned n):type(4),integer(n){}
    GFxValue(bool v):type(2),integer(v){}
    GFxValue(const char* s):type(6),string(s){}
    GFxValue(const GFxValue& v):api(v.api),type(v.type),object(v.object),extra(v.extra) { manage(Offsets::GFx_ObjectAddRef); }
    GFxValue& operator=(const GFxValue&)=delete;
    ~GFxValue() { manage(Offsets::GFx_ObjectRelease); }
    void manage(unsigned addr) {
        if(type&64) reinterpret_cast<void(*)(void*,GFxValue*,void*)>(Engine::Base()+addr)(api,this,object);
    }
    unsigned kind() const { return type&0x8F; }
    bool valid() const { return api && object && kind()>=8; }
    const char* str() const {
        if (kind()!=6 || !object) return "";
        return type&64 ? *static_cast<const char**>(object):string;
    }
    double number() const {
        if (kind()==5) return real;
        if (kind()==3) return static_cast<int>(integer);
        return kind()==4 ? integer:NAN;
    }
    bool get(const char* key,GFxValue& v) const {
        using Fn=bool(*)(void*,void*,const char*,GFxValue*,bool);
        return valid() && reinterpret_cast<Fn>(Engine::Base()+Offsets::GFx_GetMember)(api,object,key,&v,kind()==10);
    }
    double num(const char* key) const { GFxValue v; return get(key,v)?v.number():NAN; }
    bool set(const char* key,const GFxValue& v) const {
        using Fn=bool(*)(void*,void*,const char*,const GFxValue*,bool);
        return valid() && reinterpret_cast<Fn>(Engine::Base()+Offsets::GFx_SetMember)(api,object,key,&v,kind()==10);
    }
    bool call(const char* key,std::initializer_list<GFxValue> args={},GFxValue* out=nullptr) const {
        using Fn=bool(*)(void*,void*,GFxValue*,const char*,const GFxValue*,UInt64,bool);
        GFxValue result;
        return valid() && reinterpret_cast<Fn>(Engine::Base()+Offsets::GFx_Invoke)(api,object,out?out:&result,key,args.begin(),args.size(),kind()==10);
    }
};
static_assert(sizeof(GFxValue)==0x20);
struct Callback {
    struct Args { GFxValue* result; GFxMovieView* view; };
    virtual ~Callback()=default;
    virtual void invoke(Args*)=0;
    volatile long references{1};
};
struct Movie {
    void* root;
    explicit Movie(GFxMovieView* v):root(*reinterpret_cast<void**>(reinterpret_cast<char*>(v)+0x18)){}
    template<class T> T method(int i) const { return reinterpret_cast<T>((*static_cast<void***>(root))[i]); }
    bool get(const char* key,GFxValue& v) const {
        return root && method<bool(*)(void*,GFxValue*,const char*)>(0x32)(root,&v,key);
    }
    bool make(const char* name,GFxValue& v) const {
        method<void(*)(void*,GFxValue*,const char*,void*,unsigned)>(0x2E)(root,&v,name,nullptr,0);
        return v.valid();
    }
    bool listen(const GFxValue& target,Callback* cb) const {
        // F4SE 0.6.23 PapyrusUI.cpp: create the two arguments in place.
        // A native callable may be an AS3 object, not a bound method closure.
        GFxValue args[2];
        method<void(*)(void*,GFxValue*,const char*)>(0x2C)(root,&args[0],"enterFrame");
        method<void(*)(void*,GFxValue*,Callback*,void*)>(0x30)(root,&args[1],cb,nullptr);
        if (!target.valid() || args[0].kind()!=6 || !args[1].valid()) {
            Log("HUD listener setup failed target=%X event=%X function=%X",target.type,args[0].type,args[1].type);
            return false;
        }
        using Invoke=bool(*)(void*,void*,GFxValue*,const char*,GFxValue*,UInt64,bool);
        const bool ok=reinterpret_cast<Invoke>(Engine::Base()+Offsets::GFx_Invoke)(
            target.api,target.object,nullptr,"addEventListener",args,2,target.kind()==10);
        Log("HUD addEventListener target=%X event=%X function=%X result=%d",target.type,args[0].type,args[1].type,ok);
        return ok;
    }
};
