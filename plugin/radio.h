// SPDX-License-Identifier: GPL-2.0-or-later
#include <windows.h>
extern "C" {
#include <hidsdi.h>
}
#include <array>
#include <numeric>
#include <map>
#include <vector>
#include <algorithm>
#include "layout.h"

using Byte = unsigned char;
using Frame = std::array<unsigned,80>;
using Packet = std::array<Byte,20>;
inline Byte checksum(const Packet& p) {
    return Byte(std::accumulate(p.begin(),p.end()-1,0));
}
inline int distanceRGB(unsigned a,unsigned b) {
    int total=0;
    for(int shift : {0,8,16}) {
        int d=int((a>>shift)&255)-int((b>>shift)&255);
        total+=d*d;
    }
    return total;
}
inline std::vector<Packet> encode(Frame colors) {
    unsigned first=colors.front();
    if(std::all_of(colors.begin(),colors.end(),[first](unsigned c){return c==first;})) {
        Packet p{19,136,1,0,35,Byte(first),Byte(first>>8),Byte(first>>16)};
        p[19]=checksum(p);
        return {p};
    }
    bool black=std::find(colors.begin(),colors.end(),0)!=colors.end();
    std::vector<unsigned> palette{black?0u:first};
    while(palette.size()<8) {
        int farthest=0;
        unsigned choice=0;
        for(auto c:colors) {
            int nearest=INT_MAX;
            for(auto p:palette) nearest=std::min(nearest,distanceRGB(c,p));
            if(nearest>farthest) { farthest=nearest; choice=c; }
        }
        if(!farthest) break;
        palette.push_back(choice);
    }
    std::map<unsigned,std::vector<Byte>> groups;
    std::vector<unsigned> order;
    for(size_t i=0;i<80;i++) {
        unsigned c=colors[i];
        if(c) c=*std::min_element(palette.begin()+black,palette.end(),
            [c](unsigned a,unsigned b){return distanceRGB(c,a)<distanceRGB(c,b);});
        if(groups[c].empty()) order.push_back(c);
        groups[c].push_back(keys[i]);
    }
    std::vector<Byte> data;
    for(auto c:order) {
        auto& group=groups[c];
        data.insert(data.end(),{Byte(c),Byte(c>>8),Byte(c>>16),Byte(group.size())});
        data.insert(data.end(),group.begin(),group.end());
    }
    std::vector<Packet> packets((data.size()+13)/14);
    for(size_t i=0;i<packets.size();i++) {
        size_t n=std::min<size_t>(14,data.size()-14*i);
        auto& p=packets[i];
        p={19,136,Byte(packets.size()),Byte(i),Byte(16+n)};
        std::copy_n(data.begin()+14*i,n,p.begin()+5);
        p[19]=checksum(p);
    }
    return packets;
}

struct Radio {
    struct Info {
        char* path; USHORT vid,pid; wchar_t* serial; USHORT revision;
        wchar_t *manufacturer,*product; USHORT page,usage; int iface; Info* next;
    };
    HMODULE lib=GetModuleHandleW(L"hidapi-hotplug.dll");
    template<class T> T symbol(const char* name) {
        return lib?reinterpret_cast<T>(GetProcAddress(lib,name)):nullptr;
    }
    using Device=void*;
    Info* (*enumerate)(USHORT,USHORT)=symbol<decltype(enumerate)>("hid_enumerate");
    void (*freeList)(Info*)=symbol<decltype(freeList)>("hid_free_enumeration");
    Device (*openPath)(const char*)=symbol<decltype(openPath)>("hid_open_path");
    void (*closeDevice)(Device)=symbol<decltype(closeDevice)>("hid_close");
    int (*descriptor)(Device,Byte*,size_t)=symbol<decltype(descriptor)>("hid_get_report_descriptor");
    int (*write)(Device,const Byte*,size_t)=symbol<decltype(write)>("hid_write");
    int (*read)(Device,Byte*,size_t,int)=symbol<decltype(read)>("hid_read_timeout");
    Device dev=nullptr;
    ~Radio(){ reset(); }
    void reset(){ if(dev) closeDevice(dev); dev=nullptr; }
    static bool caps(const char* path) {
        HANDLE h=CreateFileA(path,0,3,nullptr,OPEN_EXISTING,0,nullptr);
        if(h==INVALID_HANDLE_VALUE) return false;
        PHIDP_PREPARSED_DATA data=nullptr;
        HIDP_CAPS c{};
        bool ok=HidD_GetPreparsedData(h,&data) && HidP_GetCaps(data,&c)==HIDP_STATUS_SUCCESS;
        if(data) HidD_FreePreparsedData(data);
        CloseHandle(h);
        return ok && c.UsagePage==0xff02 && c.Usage==2 && c.InputReportByteLength==20 &&
               c.OutputReportByteLength==20 && !c.FeatureReportByteLength;
    }
    bool connect() {
        reset();
        if(!enumerate||!freeList||!openPath||!closeDevice||!descriptor||!write||!read) return false;
        Info* list=enumerate(0x3554,0xfa09);
        std::vector<std::string> matches;
        for(auto i=list;i;i=i->next)
            if(i->revision==0x3000 && i->iface==1 && i->page==0xff02 && i->usage==2 &&
               i->path && caps(i->path)) matches.emplace_back(i->path);
        if(list) freeList(list);
        if(matches.size()!=1 || !(dev=openPath(matches[0].c_str()))) return false;
        constexpr Byte expected[]={6,2,255,9,2,161,1,133,19,9,2,21,0,38,255,0,117,8,149,19,129,0,9,2,21,0,38,255,0,117,8,149,19,145,0,192};
        Byte buf[256]{};
        Packet query{19,5,1};
        query[19]=checksum(query);
        if(descriptor(dev,buf,sizeof buf)==sizeof expected && !memcmp(buf,expected,sizeof expected)
           && write(dev,query.data(),20)==20) {
            for(int i=0;i<4;i++) {
                if(read(dev,buf,sizeof buf,250)!=20) continue;
                Packet reply{};
                std::copy_n(buf,20,reply.begin());
                if(memcmp(buf,query.data(),4) || checksum(reply)!=reply[19]) continue;
                if(reply[10]==0xcd) return true;
                break;
            }
        }
        reset();
        return false;
    }
};
