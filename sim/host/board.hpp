#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
using std::max;
using std::min;

// A deterministic test board. All data and elapsed times are artificial.
constexpr int HIGH=1, LOW=0, INPUT=0, OUTPUT=1, INPUT_PULLUP=2, SERIAL_8N1=0;
int frame=0;
int64_t ticks=0, sleepInterval=0;
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
int64_t esp_timer_get_time() { return ++ticks; }
void delay(int ms) { ticks+=ms*1000LL; }
void delayMicroseconds(int us) { ticks+=us; }
void esp_sleep_enable_timer_wakeup(int64_t us) { sleepInterval=us; }
void esp_light_sleep_start() { ticks+=sleepInterval; }
void noInterrupts() {}
void interrupts() {}
void pinMode(int,int) {}
void analogReadResolution(int bits) { require(bits==12,"ADC width"); }
unsigned long analogReadMilliVolts(int pin) {
    require(pin==4,"Unexpected voltage input");
    return frame==2 ? 0 : 1650;
}

class String : public std::string {
public:
    using std::string::string;
    String(const std::string& s): std::string(s) {}
    String(unsigned long long n): std::string(std::to_string(n)) {}
    void trim() {
        erase(0,find_first_not_of(" \r\n\t"));
        erase(find_last_not_of(" \r\n\t")+1);
    }
    long toInt() const { return std::stol(*this); }
};
struct Port {
    std::string input;
    Port *peer=nullptr;
    void (*onWrite)()=nullptr;
    void setTX(int) {}
    void setRX(int) {}
    void begin(int,int=0,int=0,int=0) {}
    void setTimeout(int) {}
    void println(const String& text) { std::cerr<<text<<'\n'; }
    bool available() const { return !input.empty(); }
    char read() {
        char c=input.at(0);
        input.erase(0,1);
        return c;
    }
    String readStringUntil(char c) {
        auto end=input.find(c);
        String result=input.substr(0,end);
        input.erase(0,end==std::string::npos?end:end+1);
        return result;
    }
    void write(char c) {
        require(peer && onWrite,"Missing paired processor");
        peer->input+=c;
        onWrite();
    }
    template<typename... Args> void printf(const char *fmt,Args... args) {
        char line[256];
        int n=std::snprintf(line,sizeof line,fmt,args...);
        require(n>=0 && n<256,"Serial overflow");
        peer->input+=line;
    }
} Serial,Serial1;
struct File {
    bool open=false;
    operator bool() const {return open;}
    void close() {open=false;}
    bool println(const char *text) {
        require(open,"Write before open");
        std::cout<<text<<'\n';
        return std::cout.good();
    }
    void flush() {std::cout.flush();}
    bool getWriteError() {return !std::cout.good();}
};
constexpr int FILE_WRITE=1;
struct Card {
    bool begin(int cs) {return cs==10;}
    bool exists(const char *p) {return std::string(p)=="/run00000.csv";}
    File open(const char *p,int) {
        require(std::string(p)=="/run00001.csv","Overwrote earlier run");
        return {true};
    }
} SD;
struct DateTime {
    uint32_t utc;
    DateTime(uint32_t n):utc(n) {}
    uint32_t unixtime() const {return utc;}
};
struct RTC_DS3231 {
    bool begin() {return true;}
    bool lostPower() {return false;}
    DateTime now() {ticks+=100000; return DateTime(1767225600+ticks/1000000);}
    void adjust(DateTime) {}
};
struct Adafruit_BME280 {
    bool begin(int addr) {return addr==0x76;}
    float readTemperature() {return 32.5f;}
    float readHumidity() {return 43;}
    float readPressure() {return 100800;}
};
struct SpiBus {void begin(int,int,int,int) {}} SPI;

// Emulate FDC1004 word transactions. Channel codes represent +2.25 and -0.75 pF.
struct CapacitanceBus {
    std::vector<int> bytes;
    unsigned reg=0, word=0, part=0, ready=0;
    void begin(int,int) {}
    void beginTransmission(int address) {
        require(address==0x50,"I2C address");
        bytes.clear();
    }
    void write(int value) {bytes.push_back(value);}
    int endTransmission(bool=true) {
        reg=bytes.at(0);
        if (bytes.size()==3) {
            int v=(bytes[1]<<8)|bytes[2];
            if (reg==8) require(v==0x1000,"CIN1 configuration");
            if (reg==9) require(v==0x3000,"CIN2 configuration");
            if (reg==12) ready=frame==2?0:((v>>4)&12);
        }
        return 0;
    }
    int requestFrom(int,int) {
        const unsigned codes[]={1179648,0xFA0000};
        require(reg==12 || reg<4,"Invalid FDC register");
        if (reg==12) word=ready;
        else {
            require(ready==(8u>>(reg/2)),"Read before ready");
            word=reg%2 ? (codes[reg/2]<<8)&65535 : codes[reg/2]>>8;
        }
        part=0;
        return 2;
    }
    int read() {return part++ ? word&255 : word>>8;}
} Wire;

// Reconstruct bytes from ADS1256 clock edges. Reject incomplete setup writes.
struct Converter {
    bool active=false,clockHigh=false,configured=false;
    int bit=0,mosi=0,tx=0,rx=0,pair=0,conversions=0;
    std::vector<int> bytes;
    void select(bool low) {
        if (!low && active) {
            require(!bit && !bytes.empty(),"Partial SPI command");
            if (bytes[0]==0x50) {
                require(bytes.size()==6 && bytes[1]==3,"Incomplete ADS1256 register write");
                require(bytes[2]==EXPECTED_STATUS && bytes[3]==1 && bytes[4]==0 && bytes[5]==0xa1,
                        "Unexpected STATUS, MUX, gain or data rate");
                configured=true;
            }
            if (bytes[0]==0x51) {
                require(bytes.size()==3 && bytes[1]==0,"MUX length");
                pair=bytes[2]>>5;
                require(pair<4 && bytes[2]==pair*34+1,"Unexpected differential pair");
            }
            if (bytes[0]==1) {
                require(configured && bytes.size()==4,"ADC read configuration");
                ++conversions;
            }
        }
        active=low;
        bytes.clear();
    }
    void edge(int level) {
        if (active && clockHigh && !level) {
            tx=(tx<<1)|mosi;
            rx=0;
            if (!bytes.empty() && bytes[0]==1 && bytes.size()<=3) {
                const int codes[]={12345,-23456,34567,-45678};
                int value=codes[pair]*(frame==1?-1:1);
                if (EXPECTED_STATUS==0) value+=conversions%2?100:-100;
                int shift=23-8*int(bytes.size()-1)-bit;
                rx=(unsigned(value)>>shift)&1;
            }
            if (++bit==8) {
                bytes.push_back(tx);
                tx=bit=0;
            }
        }
        clockHigh=level;
    }
} converter;
bool led=false, inCompanion=false;
void digitalWrite(int pin,int level) {
#if defined(ADS_BOARD)
    if (pin==15) converter.select(!level);
    if (pin==18) converter.edge(level);
    if (pin==7) converter.mosi=level;
#else
    if (pin==15 && inCompanion) led=level;
#endif
}
int digitalRead(int pin) {
    if (pin==14) return converter.rx;
    if (pin==21) return LOW;
    return HIGH;
}
constexpr int clk_adc=0, ADC_FCS_OVER_BITS=1;
struct FifoFlags {
    unsigned value=0;
    void operator|=(int mask) {value&=~mask;}
    operator unsigned() const {return value;}
};
struct Fifo {FifoFlags fcs;} fifo;
Fifo *adc_hw=&fifo;
int sampleIndex=0;
void adc_init() {}
void adc_gpio_init(int pin) {require(pin==26,"Pico GPIO");}
void adc_select_input(int channel) {require(channel==0,"Pico ADC channel");}
void adc_fifo_setup(bool,bool,int,bool,bool) {}
void adc_fifo_drain() {sampleIndex=0;}
unsigned clock_get_hz(int) {return 48000000;}
void adc_set_clkdiv(float divider) {
    require(48000000/(divider+1)==SAMPLE_RATE,"Unexpected ADC sampling rate");
}
void adc_run(bool) {}
uint16_t adc_fifo_get_blocking() {
    ticks+=1000000/SAMPLE_RATE;
    int i=sampleIndex++;
    if (frame==3) fifo.fcs.value=1;
#ifdef INDUCTION
    require(led==(i>=1000),"LED trigger timing");
    if (i<1000) return 100;
    if (frame==2) return 4095;
    if (frame==4) return 100;
    int offset=frame==0?0:1;
    return 100+(i<1100?10+100*offset:20+500*offset);
#else
    if (frame==2 && i==1500) return 4095;
    if (frame==1 && (i==500 || i==510 || i==2000)) return 2280;
    return 2048;
#endif
}
