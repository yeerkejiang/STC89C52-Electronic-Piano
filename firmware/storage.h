// STC89C52RC, 11.0592 MHz, 12T. Slots 2000-25FF, assets 2600-35FF,
// personal bests 3600-37FF. All addresses are byte addresses.
sfr ISP_DATA=0xe2;
sfr ISP_ADDRH=0xe3;
sfr ISP_ADDRL=0xe4;
sfr ISP_CMD=0xe5;
sfr ISP_TRIG=0xe6;
sfr ISP_CONTR=0xe7;
u8 xdata buffer[200];
u8 iap(u8 cmd,u16 addr,u8 value){
    bit enabled;
    enabled=EA;
    EA=0;
    ISP_CONTR=0x81;
    ISP_ADDRH=addr>>8;
    ISP_ADDRL=addr;
    ISP_DATA=value;
    ISP_CMD=cmd;
    ISP_TRIG=0x46;
    ISP_TRIG=0xb9;
    _nop_();
    value=ISP_DATA;
    ISP_CONTR=0;
    ISP_CMD=0;
    ISP_TRIG=0;
    ISP_ADDRH=0;
    EA=enabled;
    return value;
}
u8 readByte(u16 addr){
    return iap(1,addr,0);
}
bit assetsValid(void){
    u16 crc=65535,addr;
    u8 i;
    for(addr=0x2600;addr<0x3600;addr++){
        crc^=(u16)readByte(addr)<<8;
        for(i=0;i<8;i++)
            crc=(crc<<1)^((crc&0x8000)?0x1021:0);
    }
    return crc==ASSET_CRC;
}
void transmit(u8 v){
    TI=0; SBUF=v;
    while(!TI);
}
u8 receive(void){
    while(!RI);
    RI=0;
    return SBUF;
}
// Exchange 64-byte blocks, then send back the bytes actually read from EEPROM.
// A power interruption leaves the CRC invalid and makes the next boot retry.
void prepareAssets(void){
    u16 addr;
    u8 i;
    TMOD=0x21;
    TH1=TL1=0xfd;
    SCON=0x50;
    TR1=1;
    while(!assetsValid()){
        lamp(1,1);
        do{
            transmit('V');transmit('2');transmit('?');
            for(addr=0;addr<18000&&!RI;addr++)_nop_();
        }while(!RI||receive()!=0xa5);
        for(addr=0x2600;addr<0x3600;addr+=64){
            if(!(addr&511))iap(3,addr,0);
            transmit('>');
            for(i=0;i<64;i++)buffer[i]=receive();
            for(i=0;i<64;i++){
                if(buffer[i]!=255)iap(2,addr+i,buffer[i]);
                transmit(readByte(addr+i));
            }
        }
        lamp(1,0);
    }
    for(i=0;i<12;i++){
        transmit('V');transmit('2');transmit('!');
        for(addr=0;addr<4500;addr++)_nop_();
    }
    SCON=0x40; // keep 9600 baud TX for display diagnostics
}
