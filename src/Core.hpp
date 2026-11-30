#pragma once
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <iomanip>
#include <map>
#include <numeric>
#include <string>
#include <sstream>
#include <vector>
#include <cstdint>
#include <utility>
#include <initializer_list>
using S = std::wstring;
struct Value { double number=-1; S text=L"Unknown"; bool numeric=false; };
using Info=std::map<S,Value>;
static S lower(S s) { for(auto &c:s)c=static_cast<wchar_t>(towlower(c)); return s; }
static void str(Info& i,const wchar_t* k,S v,double n=-1) { if(!v.empty()) i[lower(k)]={n,std::move(v),false}; }
static void num(Info& i,const wchar_t* k,double v) { i[lower(k)]={v,L"",true}; }
static S hex4(unsigned v) { std::wostringstream o; o<<std::uppercase<<std::hex<<std::setw(4)<<std::setfill(L'0')<<v; return o.str(); }
static S res(unsigned w,unsigned h) { return std::to_wstring(w)+L"x"+std::to_wstring(h); }
static S edidText(const unsigned char* p) { S s; for(int j=5;j<18 && p[j]!=10 && p[j]!=0;j++) if(p[j]>=32 && p[j]<127) s+=wchar_t(p[j]); while(!s.empty()&&s.back()==L' ')s.pop_back(); return s; }
static bool validBlock(const unsigned char* p) { unsigned sum=0; for(int j=0;j<128;j++)sum+=p[j]; return (sum&255)==0; }
struct Edid { double w=0,h=0; unsigned nativeW=0,nativeH=0; bool hdr=false,hdrKnown=false,television=false,projector=false,displayIdNative=false; };
static Edid parseEdid(const std::vector<unsigned char>& b,Info& i) {
    Edid e; const unsigned char magic[]={0,255,255,255,255,255,255,0};
    if(b.size()<128||!std::equal(magic,magic+8,b.begin())||!validBlock(b.data()))return e;
    unsigned m=(b[8]<<8)|b[9]; S vendor; for(int shift:{10,5,0}) { unsigned v=(m>>shift)&31; if(v<1||v>26){vendor.clear();break;} vendor+=wchar_t(L'A'+v-1); }
    static const std::map<S,S> manufacturers={{L"GSM",L"LG Electronics"},{L"DEL",L"Dell"},{L"SAM",L"Samsung"},{L"ACR",L"Acer"},{L"AUS",L"ASUS"},{L"APP",L"Apple"},{L"HWP",L"HP"},{L"HPN",L"HP"},{L"LEN",L"Lenovo"},{L"BNQ",L"BenQ"},{L"PHL",L"Philips"},{L"SNY",L"Sony"},{L"AOC",L"AOC"},{L"MSI",L"MSI"},{L"BOE",L"BOE"},{L"AUO",L"AU Optronics"},{L"CMN",L"Innolux"},{L"EIZ",L"EIZO"},{L"VSC",L"ViewSonic"},{L"IVM",L"iiyama"}};
    str(i,L"ManufacturerID",vendor); auto it=manufacturers.find(vendor); if(it!=manufacturers.end())str(i,L"Manufacturer",it->second); else str(i,L"Manufacturer",vendor);
    str(i,L"ProductID",hex4(b[10]|(b[11]<<8)));
    uint32_t serial=uint32_t(b[12])|(uint32_t(b[13])<<8)|(uint32_t(b[14])<<16)|(uint32_t(b[15])<<24); if(serial&&serial!=0xffffffffu)str(i,L"SerialNumber",std::to_wstring(serial));
    if(b[16]>=1&&b[16]<=53)num(i,L"ManufactureWeek",b[16]); if(b[16]!=255 && b[17])num(i,L"ManufactureYear",1990+b[17]);
    str(i,L"EDIDVersion",std::to_wstring(b[18])+L"."+std::to_wstring(b[19]));
    if(b[21]&&b[22]){e.w=b[21];e.h=b[22];}
    for(int k=54;k<=108;k+=18){ const auto*p=&b[k]; if(p[0]||p[1]){
        if(k==54){ e.nativeW=p[2]|((p[4]&240)<<4); e.nativeH=p[5]|((p[7]&240)<<4); unsigned w=p[12]|((p[14]&240)<<4),h=p[13]|((p[14]&15)<<8); if(w&&h){e.w=w/10.0;e.h=h/10.0;} }
    }else if(p[2]==0){ if(p[3]==0xfc&&i.find(L"name")==i.end())str(i,L"Name",edidText(p)); if(p[3]==0xff)str(i,L"SerialNumber",edidText(p)); }}
    // EDID extension data: validated CTA-861 and DisplayID blocks.
    bool complete=b.size()/128>=size_t(b[126])+1; bool unparsed=false;
    for(size_t j=1;j<=b[126]&&j<b.size()/128;j++) {
        const auto*p=&b[j*128]; if(!validBlock(p)){complete=false;continue;}
        if(p[0]==0x70){
            // DisplayID 1.x/2.x carried in EDID. Check its own checksum too.
            unsigned version=p[1], length=p[2];
            if(length>121 || (version>>4!=1 && version>>4!=2)){complete=false;continue;}
            unsigned checksum=0; for(unsigned k=1;k<=5+length;k++)checksum+=p[k];
            if(checksum&255){complete=false;continue;}
            if((version<0x20&&p[3]==4)||(version>=0x20&&p[3]==3))e.television=true;
            // Some HDR characteristics can be represented by DisplayID, so
            // absence of an HDR flag in CTA alone is not sufficient here.
            unparsed=true;
            for(unsigned k=5,end=5+length;k+3<=end;){
                unsigned tag=p[k],rev=p[k+1],len=p[k+2]; if(k+3+len>end){complete=false;break;}
                const auto* q=p+k+3; auto le16=[](const unsigned char* a){return unsigned(a[0])|(unsigned(a[1])<<8);};
                if((version<0x20&&tag==0x01&&len==12)||(version>=0x20&&tag==0x21&&len==29)){
                    unsigned ww=le16(q),hh=le16(q+2),pw=le16(q+4),ph=le16(q+6);
                    double factor=(version>=0x20&&(rev&0x80))?0.1:0.01;
                    if(ww&&hh){e.w=ww*factor;e.h=hh*factor;}
                    if(pw&&ph){e.nativeW=pw;e.nativeH=ph;e.displayIdNative=true;}
                }
                if(version<0x20&&tag==0x0c&&len==13){ unsigned mode=q[1]>>4; if(mode>=0x0b&&mode<=0x0d)e.projector=true; }
                k+=3+len;
            }
            continue;
        }
        if(p[0]!=0x02){unparsed=true;continue;} unsigned end=p[2]; if(end==0)continue; if(end<4||end>127){complete=false;continue;}
        for(unsigned k=4;k<end;){unsigned len=p[k]&31,tag=p[k]>>5;if(k+1+len>end){complete=false;break;} if(tag==7&&len>=2&&p[k+1]==0x06&&(p[k+2]&0x0c))e.hdr=true; k+=1+len;}
    }
    e.hdrKnown=e.hdr||(complete&&!unparsed); return e;
}
static S connection(uint32_t n) { switch(n){case 0:return L"VGA";case 1:return L"S-Video";case 2:return L"Composite Video";case 3:return L"Component Video";case 4:return L"DVI";case 5:return L"HDMI";case 6:return L"LVDS";case 8:return L"D-JPN";case 9:return L"SDI";case 10:return L"DisplayPort External";case 11:return L"DisplayPort Embedded";case 12:return L"UDI External";case 13:return L"UDI Embedded";case 14:return L"SDTV Dongle";case 15:return L"Miracast";case 16:return L"Indirect Wired";case 17:return L"Indirect Virtual";case 18:return L"DisplayPort USB Tunnel";case 0x80000000u:return L"Internal";case 0xffffffffu:return L"Other";default:return L"Unknown";} }
static bool internal(uint32_t n){return n==6||n==11||n==13||n==0x80000000u;}
static void classify(Info& i,unsigned w,unsigned h,bool in,bool virt,bool television=false,bool projector=false,unsigned nativeW=0,unsigned nativeH=0){
    double r=h?double(w)/h:0; double form=(nativeW&&nativeH)?double(std::max(nativeW,nativeH))/std::min(nativeW,nativeH):r; int type=0; const wchar_t* label=L"Unknown Display";
    if(virt){type=9;label=L"Virtual Display";}else if(in){type=6;label=L"Internal Display";}else if(projector){type=8;label=L"Projector";}else if(television){type=7;label=L"Television";}else if(r>0&&r<1){type=5;label=L"Portrait Monitor";}else if(form>=3.0){type=4;label=L"Super Ultrawide Monitor";}else if(form>=2.0){type=3;label=L"Ultrawide Monitor";}else if(form>=1.5){type=2;label=L"Widescreen Monitor";}else if(form>=1){type=1;label=L"Standard Monitor";}
    // TV/projector only when explicit DisplayID declarations are present.
    str(i,L"DisplayType",label,type);num(i,L"DisplayTypeID",type);
    if(w&&h){unsigned g=std::gcd(w,h);str(i,L"AspectRatioExact",std::to_wstring(w/g)+L":"+std::to_wstring(h/g));double rr=std::max(r,1/r);struct Ratio{unsigned a,b;}; const Ratio list[]={{4,3},{5,4},{3,2},{16,10},{16,9},{21,9},{32,9},{1,1}}; double best=1e9;Ratio choice{w/g,h/g};for(auto q:list){double d=std::abs(rr-double(q.a)/q.b)/rr;if(d<best){best=d;choice=q;}} if(best<=0.06){if(r<1)std::swap(choice.a,choice.b);str(i,L"AspectRatio",std::to_wstring(choice.a)+L":"+std::to_wstring(choice.b));}else str(i,L"AspectRatio",std::to_wstring(w/g)+L":"+std::to_wstring(h/g));}
}
