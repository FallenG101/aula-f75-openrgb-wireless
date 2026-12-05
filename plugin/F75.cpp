// SPDX-License-Identifier: GPL-2.0-or-later
#include "OpenRGBPluginInterface.h"
#include <QTimer>
#include <QPointer>
#include <thread>
#include <mutex>
#include <atomic>
#include "radio.h"

class F75 : public QObject, public OpenRGBPluginInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID OpenRGBPluginInterface_IID FILE "metadata.json")
    Q_INTERFACES(OpenRGBPluginInterface)
    OpenRGBPluginAPIInterface* api=nullptr;
    RGBControllerInterface* controller=nullptr;
    std::mutex gate;
    Frame latest{};
    bool active=false;
    std::atomic<bool> running{false};
    std::atomic<int> status{0};
    std::thread worker;
    QPointer<QLabel> label;
    static void update(void* ptr) {
        auto& self=*static_cast<F75*>(ptr);
        std::lock_guard<std::mutex> lock(self.gate);
        if(!self.running || !self.controller) return;
        for(int i=0;i<80;i++) self.latest[i]=self.controller->GetColor(i)&0xffffff;
        self.active=true;
    }
    static void partial(void* ptr,int) { update(ptr); }
    void run() {
        using namespace std::chrono;
        using Clock=steady_clock;
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
        auto waitUntil=[&](Clock::time_point end) {
            while(running && Clock::now()<end) {
                auto left=std::min<int64_t>(250000,duration_cast<nanoseconds>(end-Clock::now()).count()/100);
                if(left<=0) continue;
                LARGE_INTEGER time{};
                time.QuadPart=-left;
                if(timer && SetWaitableTimer(timer,&time,0,nullptr,nullptr,FALSE)) WaitForSingleObject(timer,100);
                else Sleep(1);
            }
        };
        HANDLE guard=nullptr;
        Radio radio;
        bool mock=qEnvironmentVariableIsSet("F75_PLUGIN_MOCK");
        while(running) {
            if(!mock && !guard) {
                guard=CreateMutexW(nullptr,FALSE,L"Local\\F75WirelessBridge02");
                if(!guard || GetLastError()==ERROR_ALREADY_EXISTS) {
                    if(guard) CloseHandle(guard);
                    guard=nullptr;
                    status=1;
                    waitUntil(Clock::now()+seconds(2));
                    continue;
                }
            }
            if(!mock && !radio.dev && !radio.connect()) {
                status=2;
                waitUntil(Clock::now()+seconds(2));
                continue;
            }
            Frame frame;
            bool ready;
            {
                std::lock_guard<std::mutex> lock(gate);
                ready=active;
                frame=latest;
            }
            status=mock?5:(ready?4:3);
            if(!ready) { waitUntil(Clock::now()+milliseconds(25)); continue; }
            auto packets=encode(frame);
            if(mock && !qEnvironmentVariableIsEmpty("F75_TEST_OUTPUT")) {
                FILE* output=nullptr;
                if(!_wfopen_s(&output,qEnvironmentVariable("F75_TEST_OUTPUT").toStdWString().c_str(),L"wb")) {
                    fwrite(packets.data(),sizeof(Packet),packets.size(),output);
                    fclose(output);
                }
            }
            auto start=Clock::now();
            auto next=start;
            for(auto& packet:packets) {
                waitUntil(next);
                if(!running) break;
                next=Clock::now()+milliseconds(15);
                if(!mock && radio.write(radio.dev,packet.data(),20)!=20) {
                    radio.reset();
                    status=2;
                    waitUntil(Clock::now()+seconds(2));
                    break;
                }
            }
            waitUntil(std::max(Clock::now()+milliseconds(15),
                start+microseconds(std::max<int64_t>(100000,(packets.size()*1000000+59)/60))));
        }
        radio.reset();
        if(guard) CloseHandle(guard);
        if(timer) CloseHandle(timer);
    }
public:
    ~F75() override { Unload(); }
    OpenRGBPluginInfo GetPluginInfo() override {
        OpenRGBPluginInfo info{};
        info.Name="F75 Wireless";
        info.Description="AULA F75 Pro 2.4 GHz lighting";
        info.Version="0.1.0";
        info.Location=OPENRGB_PLUGIN_LOCATION_SETTINGS;
        info.Label="F75 Wireless";
        return info;
    }
    unsigned GetPluginAPIVersion() override { return OPENRGB_PLUGIN_API_VERSION; }
    void Load(OpenRGBPluginAPIInterface* host) override {
        if(running) return;
        api=host;
        RGBController_Setup s{};
        s.name="AULA F75 Pro (2.4 GHz)";
        s.vendor="AULA";
        s.description="F75 Pro wireless keyboard";
        s.location="USB 3554:FA09 / model CD";
        s.type=DEVICE_TYPE_KEYBOARD;
        s.flags=0; // Physical receiver exposed through the plugin API.
        mode direct;
        direct.name="Direct";
        direct.flags=MODE_FLAG_HAS_PER_LED_COLOR;
        direct.color_mode=MODE_COLORS_PER_LED;
        s.modes.push_back(direct);
        zone z;
        z.name="Keyboard";
        z.type=ZONE_TYPE_MATRIX;
        z.leds_count=z.leds_min=z.leds_max=80;
        unsigned map[90];
        std::fill_n(map,90,UINT_MAX);
        for(unsigned i=0;i<80;i++) {
            led key;
            key.name=names[i];
            key.value=keys[i];
            s.leds.push_back(key);
            unsigned row=keys[i]%6;
            unsigned col=keys[i]/6;
            if(row==3 && col==13) col=12;
            if(row==5) {
                constexpr unsigned bottom[]={0,1,2,6,9,10,12,13,14};
                col=bottom[i-71];
            }
            map[row*15+col]=i;
        }
        z.matrix_map.Set(6,15,map);
        s.zones.push_back(z);
        s.object_ptr=this;
        s.DeviceUpdateLEDs=update;
        s.DeviceUpdateSingleLED=s.DeviceUpdateZoneLEDs=partial;
        controller=api->CreateVirtualRGBController(&s);
        if(!controller) return;
        active=false;
        running=true;
        worker=std::thread(&F75::run,this);
        api->RegisterVirtualRGBController(controller);
        if(qEnvironmentVariableIsSet("F75_PLUGIN_MOCK")) {
            for(int stage=0;stage<3;stage++) {
                QTimer::singleShot(600+stage*1000,this,[this,stage] {
                    if(!running) return;
                    auto devices=api->GetRGBControllers();
                    if(std::find(devices.begin(),devices.end(),controller)==devices.end()) return;
                    if(controller->GetLEDCount()!=80 || controller->GetLEDName(79)!="Right Arrow") return;
                    if(stage==0) controller->SetAllColors(0x123456);
                    if(stage==1) {
                        controller->SetAllColors(0);
                        controller->SetColor(0,255);
                    }
                    if(stage==2) for(unsigned i=0;i<80;i++) controller->SetColor(i,i);
                    controller->UpdateLEDs();
                });
            }
        }
    }
    void Unload() override {
        if(!running.exchange(false)) return;
        worker.join();
        { std::lock_guard<std::mutex> lock(gate); active=false; }
        api->UnregisterVirtualRGBController(controller);
        api->DeleteVirtualRGBController(controller);
        controller=nullptr;
    }
    QWidget* GetWidget() override {
        if(label) return label;
        label=new QLabel;
        label->setMargin(20);
        auto timer=new QTimer(label);
        connect(timer,&QTimer::timeout,this,[this] {
            const char* messages[]={"Starting F75 Wireless","Exit the F75 tray bridge to enable wireless lighting.",
                "Waiting for model CD. Wake the keyboard in 2.4 GHz mode.",
                "Receiver ready. Select the F75 in Devices or Effects.","Wireless lighting active - Smooth","Simulation mode"};
            if(label) label->setText(messages[status.load()]);
        });
        timer->start(500);
        return label;
    }
    QMenu* GetTrayMenu() override {return nullptr;}
    void OnProfileAboutToLoad() override {}
    void OnProfileLoad(nlohmann::json) override {}
    nlohmann::json OnProfileSave() override {return nlohmann::json::object();}
    unsigned char* OnSDKCommand(unsigned,unsigned char*,unsigned* size) override {
        if(size) *size=0;
        return nullptr;
    }
    void ProfileManagerUpdated(unsigned) override {}
    void ResourceManagerUpdated(unsigned) override {}
    void SettingsManagerUpdated(unsigned) override {}
};
#include "F75.moc"
