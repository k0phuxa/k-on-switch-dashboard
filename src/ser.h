#pragma once
// One function both writes and reads: the order of fields cannot diverge
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <type_traits>
#include <vector>
struct Ser{std::string b;size_t r=0;bool w=true,ok=true;
    void raw(void*p,size_t n){if(w)b.append((const char*)p,n);else if(ok&&n<=b.size()-r){memcpy(p,b.data()+r,n);r+=n;}else ok=false;}
    template<class T>void v(T&x){static_assert(std::is_trivially_copyable<T>::value,"has pointers inside: save it field by field");raw((void*)&x,sizeof x);}
    uint32_t cnt(size_t n,size_t each){uint32_t k=(uint32_t)n;v(k);if(!w&&(!ok||k>(b.size()-r)/each)){ok=false;k=0;}return k;}
    void s(std::string&x){uint32_t n=cnt(x.size(),1);if(!w)x.resize(n);if(n)raw(&x[0],n);}
    template<class T>void a(std::vector<T>&x){static_assert(std::is_trivially_copyable<T>::value,"has pointers inside: save it field by field");uint32_t n=cnt(x.size(),sizeof(T));if(!w)x.resize(n);if(n)raw((void*)x.data(),n*sizeof(T));}
    void one(std::string&x){s(x);}template<class T>void one(T&x){v(x);}   // a string is written as text, not as its address in memory
    template<class K,class V>void m(std::map<K,V>&x){uint32_t n=cnt(x.size(),std::is_same<K,std::string>::value?4:sizeof(K));if(w){for(auto&p:x){K k=p.first;one(k);one(p.second);}return;}x.clear();for(uint32_t i=0;i<n&&ok;i++){K k{};V y{};one(k);one(y);if(ok)x[k]=y;}}};
