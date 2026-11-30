#include "Core.hpp"
#include <iostream>
#include <stdexcept>

static void check(bool result,const char* message){if(!result)throw std::runtime_error(message);}
static void seal(std::vector<unsigned char>& b,size_t start){unsigned s=0;for(size_t k=start;k<start+127;k++)s+=b[k];b[start+127]=static_cast<unsigned char>(0u-s);}
static void le(std::vector<unsigned char>& b,size_t p,unsigned v){b[p]=v&255;b[p+1]=v>>8;}
static std::vector<unsigned char> makeEdid(unsigned ext=0){
    std::vector<unsigned char>b((ext+1)*128);const unsigned char magic[]={0,255,255,255,255,255,255,0};std::copy(magic,magic+8,b.begin());
    unsigned m=(7<<10)|(19<<5)|13; b[8]=m>>8;b[9]=m&255;le(b,10,0x5b09);b[12]=1;b[16]=32;b[17]=35;b[18]=1;b[19]=4;b[21]=80;b[22]=34;b[126]=ext;
    // First DTD: 3440 x 1440, image size 800 x 335 mm.
    b[54]=1;b[56]=3440&255;b[58]=(3440>>8)<<4;b[59]=1440&255;b[61]=(1440>>8)<<4;b[66]=800&255;b[67]=335&255;b[68]=((800>>8)<<4)|(335>>8);
    b[75]=0xfc; const char name[]="Test display";std::copy(name,name+12,b.begin()+77);b[89]=10;
    seal(b,0);return b;
}
static void testClassification(){struct Test{unsigned w,h;bool in,virt,tv,proj;int id;};
    const Test cases[]={{0,0,false,false,false,false,0},{1280,1024,false,false,false,false,1},{1920,1080,false,false,false,false,2},{3440,1440,false,false,false,false,3},{5120,1440,false,false,false,false,4},{1080,1920,false,false,false,false,5},{1920,1200,true,false,false,false,6},{3840,2160,false,false,true,false,7},{1920,1080,false,false,false,true,8},{1920,1080,false,true,false,false,9}};
    for(auto c:cases){Info i;classify(i,c.w,c.h,c.in,c.virt,c.tv,c.proj);check(i.at(L"displaytypeid").number==c.id,"classification");check(i.at(L"displaytype").number==c.id,"paired type ID");}
    Info i;classify(i,3440,1440,false,false);check(i.at(L"aspectratio").text==L"21:9","approximate ratio");check(i.at(L"aspectratioexact").text==L"43:18","exact ratio");
    Info j;classify(j,1920,1080,false,false,false,false,3440,1440);check(j.at(L"displaytypeid").number==3,"native form factor");
    Info k;classify(k,1440,3440,false,false,false,false,3440,1440);check(k.at(L"aspectratio").text==L"9:21","portrait ratio");
    check(connection(18)==L"DisplayPort USB Tunnel","connection mapping");check(internal(0x80000000u),"internal output");
}
static void testEdid(){
    Info i;auto b=makeEdid();auto e=parseEdid(b,i);check(i.at(L"manufacturerid").text==L"GSM","manufacturer code");check(i.at(L"manufacturer").text==L"LG Electronics","manufacturer name");check(i.at(L"productid").text==L"5B09","product ID");check(i.at(L"name").text==L"Test display","name descriptor");check(i.at(L"manufactureyear").number==2025,"year");check(e.nativeW==3440&&e.nativeH==1440,"DTD resolution");check(std::abs(e.w-80)<1e-8&&std::abs(e.h-33.5)<1e-8,"physical dimensions");check(e.hdrKnown&&!e.hdr,"non-HDR base EDID");
    b[20]++;Info bad;auto badE=parseEdid(b,bad);check(bad.empty()&&badE.w==0,"reject invalid checksum");
    Info shortI;parseEdid(std::vector<unsigned char>(127),shortI);check(shortI.empty(),"reject truncated base block");
    auto hdr=makeEdid(1);hdr[128]=2;hdr[129]=3;hdr[130]=7;hdr[132]=(7<<5)|2;hdr[133]=6;hdr[134]=4;seal(hdr,128);Info h;auto he=parseEdid(hdr,h);check(he.hdr&&he.hdrKnown,"CTA HDR PQ");
    hdr.resize(128);Info trunc;auto te=parseEdid(hdr,trunc);check(!te.hdrKnown,"missing extension must remain unknown");
}
static void testDisplayId(){
    auto b=makeEdid(1); size_t p=128;b[p]=0x70;b[p+1]=0x20;b[p+2]=32;b[p+3]=3;b[p+5]=0x21;b[p+6]=0x80;b[p+7]=29;
    le(b,p+8,800);le(b,p+10,335);le(b,p+12,3440);le(b,p+14,1440);
    unsigned sum=0;for(size_t k=p+1;k<p+37;k++)sum+=b[k];b[p+37]=static_cast<unsigned char>(0u-sum);seal(b,p);
    Info i;auto e=parseEdid(b,i);check(e.television&&e.displayIdNative,"DisplayID 2 TV/native flag");check(e.nativeW==3440&&e.nativeH==1440,"DisplayID native pixels");check(std::abs(e.w-80)<1e-8&&std::abs(e.h-33.5)<1e-8,"DisplayID size");check(!e.hdrKnown,"unknown HDR on unparsed DisplayID HDR blocks");
    auto q=makeEdid(1);q[p]=0x70;q[p+1]=0x13;q[p+2]=16;q[p+3]=3;q[p+5]=0x0c;q[p+7]=13;q[p+9]=0xb0;sum=0;for(size_t k=p+1;k<p+21;k++)sum+=q[k];q[p+21]=static_cast<unsigned char>(0u-sum);seal(q,p);Info j;check(parseEdid(q,j).projector,"DisplayID projection flag");
}
int main(){try{testClassification();testEdid();testDisplayId();std::cout<<"PASS: classification (all 10 IDs), aspect ratios, EDID base/CTA HDR, malformed EDID, DisplayID TV/projector.\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
