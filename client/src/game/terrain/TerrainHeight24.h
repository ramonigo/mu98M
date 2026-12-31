#pragma once
#include <cstddef>
#include <cstdint>
namespace TerrainHeight24 {
inline unsigned U16(const unsigned char* p){return unsigned(p[0])|(unsigned(p[1])<<8);}
inline unsigned U32(const unsigned char* p){return U16(p)|(U16(p+2)<<16);}
inline bool Decode(const unsigned char* bmp,std::size_t size,float* out){
    if(size<54||bmp[0]!='B'||bmp[1]!='M'||U32(bmp+18)!=256||U32(bmp+22)!=256||U16(bmp+28)!=24||U32(bmp+30)!=0)return false;
    const unsigned offset=U32(bmp+10);
    if(offset<54||offset>size||size-offset<256u*256u*3u)return false;
    for(unsigned i=0;i<256u*256u;i++){
        const auto* bgr=bmp+offset+i*3;
        // MU extended height: RGB bytes encode little-endian elevation, offset -500.
        out[i]=float(unsigned(bgr[2])|(unsigned(bgr[1])<<8)|(unsigned(bgr[0])<<16))-500.0f;
    }
    return true;
}
}
