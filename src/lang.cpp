#include "lang.h"
#include "plat.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <deque>
#include <mutex>
#include <cctype>
#include <set>
#include <unordered_map>
bool gfxSlurp(const std::string&,std::vector<uint8_t>&);std::string platSysLang();
typedef std::unordered_map<std::string,std::string> Tab;static std::deque<Tab> tabs;static const Tab*T=nullptr;static std::string cur="en";static bool one=true;static std::vector<LangInfo> L{{"en","English"}};   // old tables are kept: pointers to their strings may still be around
static void utf(std::string&o,uint32_t c){if(c<0x80)o+=(char)c;else if(c<0x800){o+=(char)(0xC0|c>>6);o+=(char)(0x80|(c&63));}else if(c<0x10000){o+=(char)(0xE0|c>>12);o+=(char)(0x80|(c>>6&63));o+=(char)(0x80|(c&63));}else{o+=(char)(0xF0|c>>18);o+=(char)(0x80|(c>>12&63));o+=(char)(0x80|(c>>6&63));o+=(char)(0x80|(c&63));}}
// flat JSON: {"key":"value",...}
static bool str(const char*&p,const char*e,std::string&o){o.clear();if(p>=e||*p!='"')return false;for(p++;p<e&&*p!='"';p++){if(*p!='\\'){o+=*p;continue;}if(++p>=e)return false;if(*p=='n')o+='\n';else if(*p=='t')o+='\t';else if(*p=='u'){auto h=[&](const char*q){uint32_t v=0;if(e-q<4)return 0u;for(int i=0;i<4;i++){char c=q[i];v=v*16+(c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0);}return v;};uint32_t c=h(p+1);p+=std::min<ptrdiff_t>(4,e-p-1);if(c>=0xD800&&c<0xDC00&&e-p>6&&p[1]=='\\'&&p[2]=='u'){uint32_t d=h(p+3);if(d>=0xDC00&&d<0xE000){c=0x10000+((c-0xD800)<<10)+(d-0xDC00);p+=6;}}utf(o,c);}else o+=*p;}if(p>=e)return false;p++;return true;}
static bool parse(const std::vector<uint8_t>&v,Tab&t){const char*p=(const char*)v.data(),*e=p+v.size();if(v.size()>=3&&!memcmp(p,"\xEF\xBB\xBF",3))p+=3;auto ws=[&]{while(p<e&&strchr(" \r\n\t",*p)&&*p)p++;};ws();if(p>=e||*p++!='{')return false;std::string k,x;for(;;){ws();if(p<e&&*p=='}')return true;if(!str(p,e,k))return false;ws();if(p>=e||*p++!=':')return false;ws();if(!str(p,e,x))return false;t[k]=x;ws();if(p<e&&*p==',')p++;else if(p>=e||*p!='}')return false;}}
// which % placeholders a string has: a translation with different ones would corrupt memory, so it is rejected
static std::string pct(const std::string&s){std::string o;for(size_t i=0;i<s.size();i++)if(s[i]=='%'){if(i+1<s.size()&&s[i+1]=='%'){i++;continue;}size_t j=i+1;while(j<s.size()&&strchr("0123456789.-+ #lhzjt",s[j]))j++;if(j<s.size()){for(size_t k=i+1;k<j;k++)if(strchr("lhzjt",s[k]))o+=s[k];o+=s[j];i=j;}}return o;}
static bool okCode(const std::string&c){if(c.empty()||c.size()>12)return false;for(char x:c)if(!(isalnum((unsigned char)x)||x=='-'))return false;return true;}
static bool load(const std::string&c,Tab&t){std::vector<uint8_t> v;Tab a;bool ok=false;if(gfxSlurp("lang/"+c+".json",v)&&parse(v,a)){t.swap(a);ok=true;}v.clear();a.clear();std::string f=platData(("lang/"+c+".json").c_str());if(FILE*h=fopen(f.c_str(),"rb")){fclose(h);if(gfxSlurp("@"+f,v)&&parse(v,a)){for(auto&x:a)t[x.first]=x.second;ok=true;}}   // a file on the card extends and overrides the built-in one: a translator does not have to build anything
    for(auto i=t.begin();i!=t.end();)if(i->first[0]!='_'&&(i->second.empty()||pct(i->first)!=pct(i->second)))i=t.erase(i);else++i;return ok;}
bool langSet(const std::string&c){if(c=="en"){T=nullptr;one=true;cur=c;return true;}if(!okCode(c))return false;Tab t;if(!load(c,t))return false;tabs.push_back(std::move(t));T=&tabs.back();auto p=T->find("_plural");one=p==T->end()||p->second!="three";cur=c;return true;}
const std::string&langCode(){return cur;}bool langOne(){return one;}
static void add(const std::string&c,const std::string&n){for(auto&l:L)if(l.code==c)return;L.push_back({c,n});}
const std::vector<LangInfo>&langList(){return L;}
void langInit(){std::vector<uint8_t> v;if(gfxSlurp("lang/index.txt",v)){std::string s(v.begin(),v.end());size_t a=0;while(a<s.size()){size_t b=s.find('\n',a);if(b==std::string::npos)b=s.size();std::string l=s.substr(a,b-a);size_t q=l.find(' ');if(q!=std::string::npos&&okCode(l.substr(0,q)))add(l.substr(0,q),l.substr(q+1));a=b+1;}}
    if(DIR*d=opendir(platData("lang").c_str())){while(dirent*e=readdir(d)){std::string n=e->d_name;if(n.size()>5&&n.substr(n.size()-5)==".json"&&okCode(n.substr(0,n.size()-5))&&L.size()<40){std::string c=n.substr(0,n.size()-5);bool was=false;for(auto&l:L)was|=l.code==c;Tab t;if(!was&&load(c,t)){auto i=t.find("_language");add(c,i==t.end()?c:i->second);}}}closedir(d);}
    std::string c;if(!platStoreGet("lang",c)||c.empty()){c=platSysLang();bool ok=false;for(auto&l:L)ok|=l.code==c;if(!ok&&c.find('-')!=std::string::npos){c=c.substr(0,c.find('-'));for(auto&l:L)ok|=l.code==c;}if(!ok)c=c=="uk"||c=="be"||c=="kk"?"ru":"en";}if(!langSet(c))langSet("en");}
// "Connect##2": the part after ## only tells apart equal English strings that other languages translate differently
static size_t tag(const char*s,size_t n){size_t i=n;while(i>0&&(islower((unsigned char)s[i-1])||isdigit((unsigned char)s[i-1])))i--;return i<n&&i>=2&&s[i-1]=='#'&&s[i-2]=='#'?i-2:n;}
static const std::string&bare(const char*s,size_t n,size_t k){static std::mutex m;static std::unordered_map<std::string,std::string> B;std::lock_guard<std::mutex> l(m);return B.emplace(std::string(s,n),std::string(s,k)).first->second;}
const char*tr(const char*s){if(!s)return s;if(T){auto i=T->find(s);if(i!=T->end())return i->second.c_str();}size_t n=strlen(s),k=tag(s,n);return k==n?s:bare(s,n,k).c_str();}
static const bool logOn=getenv("KEION_MISS")!=nullptr;static void miss(const std::string&s){static std::set<std::string> m;int a=0;for(unsigned char c:s){if(c>=128)return;a+=isalpha(c)!=0;}if(a>2&&m.insert(s).second)fprintf(stderr,"MISS %s\n",s.c_str());}
const std::string&trs(const std::string&s){if(s.empty())return s;if(T){auto i=T->find(s);if(i!=T->end())return i->second;if(logOn)miss(s);}size_t k=tag(s.data(),s.size());return k==s.size()?s:bare(s.data(),s.size(),k);}
