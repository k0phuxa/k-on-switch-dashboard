// Writing jpg for the photo booth
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "stb_image_write.h"
void jpgSave(const std::string&path,std::vector<uint8_t> p,int w,int h){mkdir(path.substr(0,path.rfind('/')).c_str(),0777);std::vector<uint8_t> o;o.reserve(400000);std::vector<uint8_t> f(w*h*3);for(int y=0;y<h;y++)for(int x=0;x<w;x++)memcpy(&f[(y*w+x)*3],&p[((h-1-y)*w+x)*4],3);
    stbi_write_jpg_to_func([](void*c,void*d,int n){auto&v=*(std::vector<uint8_t>*)c;v.insert(v.end(),(uint8_t*)d,(uint8_t*)d+n);},&o,w,h,3,f.data(),92);if(FILE*F=fopen((path+".tmp").c_str(),"wb")){fwrite(o.data(),1,o.size(),F);fclose(F);rename((path+".tmp").c_str(),path.c_str());}}
