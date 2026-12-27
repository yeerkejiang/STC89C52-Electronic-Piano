#include <REG52.H>
#include <intrins.h>
#include "tables.h"
typedef unsigned char u8;
typedef unsigned int u16;
sbit buzzer=P2^5;
sbit scl=P1^0;
sbit sda=P1^1;
volatile u8 ticks;
u8 address, sounding, zone, light;
u8 code keyMasks[]={64,128,4,8,16,32,64,128,8,16,64,128};
u8 code numbers[]={0,1,1,2,2,3,4,4,5,5,6,6,7};
void clockTick(void) interrupt 1 {
    TH0=0xee; TL0=0; // about 5 ms, 12T
    ticks++;
}
void waveform(void) interrupt 5 {
    TF2=0;
    buzzer=!buzzer;
}
void sound(u8 n){
    u16 v;
    if(n==sounding) return;
    TR2=0; TF2=0; buzzer=1;
    sounding=n;
    if(n){
        v=reloads[n-1];
        TH2=RCAP2H=v>>8;
        TL2=RCAP2L=v;
        TR2=1;
    }
}
void lamp(u8 k,bit on){
    u8 mask;
    if(!k)return;
    mask=keyMasks[k-1];
    if(k<=2){
        if(on) P1&=~mask; else P1|=mask;
    }else if(k<=8){
        if(on) P3&=~mask; else P3|=mask;
    }else{
        if(on) P2&=~mask; else P2|=mask;
    }
}
u8 scan(void){
    u8 i,v;
    lamp(light,0);
    for(i=0;i<12;i++) _nop_();
    for(i=1;i<=12;i++){
        if(i<=2)v=P1;
        else if(i<=8)v=P3;
        else v=P2;
        if(!(v&keyMasks[i-1]))break;
    }
    lamp(light,1);
    return i==13?0:i;
}
#include "storage.h"
bit reverseText,displayFault;
u8 idata shown[40];
u8 xdata frame[40];
// Leave time for the pull-ups to charge both lines. Never wait indefinitely.
bit clockHigh(void){
    u8 tries=25;
    scl=1;
    _nop_();_nop_();
    while(!scl && --tries);
    if(!scl){displayFault=1;return 0;}
    return 1;
}
void stopBus(void){
    scl=0;sda=0;
    clockHigh();
    sda=1;
    _nop_();_nop_();
    if(!sda)displayFault=1;
}
bit sendByte(u8 v){
    u8 i;
    bit ack;
    if(displayFault)return 0;
    for(i=8;i;i--){
        sda=v&128;
        _nop_();_nop_();
        scl=1;
        _nop_();_nop_();
        v<<=1;
        scl=0;
    }
    sda=1;
    _nop_();_nop_();
    clockHigh();
    ack=!sda;
    scl=0;
    if(!ack)displayFault=1;
    return ack;
}
bit startBus(void){
    if(displayFault)return 0;
    sda=1;
    if(!clockHigh()||!sda){displayFault=1;return 0;}
    sda=0;_nop_();_nop_();scl=0;
    return sendByte(address);
}
void position(u8 page,u8 x){
    if(!startBus())return;
    sendByte(0);
    sendByte(0xb0+page);sendByte(x&15);sendByte(16+(x>>4));
    stopBus();
    if(startBus())sendByte(64);
}
// Reapply charge pump, addressing and scan settings without issuing display OFF.
u8 code initBytes[]={0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,0x20,2,
    0xa1,0xc8,0xda,0x12,0x81,0x65,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0x2e,0xaf};
void configurePanel(void){
    u8 i;
    if(startBus()){
        sendByte(0);
        for(i=0;i<sizeof(initBytes);i++)sendByte(initBytes[i]);
    }
    stopBus();
}
void screen(void){
    u8 i;
    displayFault=0;
    sda=1;
    for(i=0;i<9&&!sda;i++){
        scl=0;_nop_();_nop_();
        if(!clockHigh())break;
    }
    stopBus();
    address=0x78;
    if(!startBus()){
        stopBus();displayFault=0;address=0x7a;
        if(!startBus())address=0;
    }
    stopBus();
    if(address)configurePanel();
    if(displayFault)address=0;
}
void resetCache(void){
    u8 i;
    for(i=0;i<40;i++)shown[i]=255;
}
void beginFrame(void){
    u8 i;
    for(i=0;i<40;i++)frame[i]=16;
}
void glyph(u8 x,u8 line,u8 g){
    frame[line*10+x/12]=g|(reverseText?128:0);
}
void writeCell(u8 x,u8 line,u8 cell){
    u8 g=cell&127;
    u8 p,i;
    if(!address)return;
    for(p=0;p<2;p++){
        position(line*2+p,x);
        for(i=0;i<12;i++){
            u8 dots;
            if(g<LOCAL_COUNT)dots=glyphs[g][p*12+i];
            else dots=readByte(FONT_BASE+(u16)(g-LOCAL_COUNT)*24+p*12+i);
            sendByte((cell&128)?~dots:dots);
        }
        stopBus();
    }
}
// Meter and progress share row 1. Restore those cells when leaving playback.
void flushFrame(bit playing){
    u8 i;
    if(!address)return;
    for(i=0;i<40;i++){
        if(playing&&i>=10&&i<20){shown[i]=255;continue;}
        if(frame[i]==shown[i])continue;
        writeCell(4+(i%10)*12,i/10,frame[i]);
        shown[i]=frame[i];
    }
}
void label(u8 x,u8 line,u8 id){
    u8 i;
    for(i=0;labels[id][i];i++)glyph(x+12*i,line,labels[id][i]-1);
}
void number(u8 x,u8 y,u8 n){
    glyph(x,y,n/10);glyph(x+12,y,n%10);
}
void noteView(u8 n){
    u8 k=n?(n-1)%12+1:0;
    glyph(4,2,labels[7][n?(n-1)/12:zone]-1);
    glyph(24,2,k&&numbers[k]==numbers[k-1]?10:16);
    glyph(36,2,k?numbers[k]:11);
}
#include "app.h"
