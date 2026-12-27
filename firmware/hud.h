// Persist improvements as pairs (game id, value). A partially written pair is skipped.
u8 bests[10];
u16 nextPair;
void loadBests(void){
    u8 id,value;
    for(nextPair=0x3600;nextPair<0x3800;nextPair+=2){
        id=readByte(nextPair);
        value=readByte(nextPair+1);
        if(id==255&&value==255)break;
        if(id==10)id=7;
        else if(id==11)id=9; // Index 8 is the memory game.
        else if(id==7||id==9)continue;
        if(id<10&&value<=100&&value>bests[id])bests[id]=value;
    }
}
void appendPair(u8 id){
    iap(2,nextPair,id==7?10:id==9?11:id);
    iap(2,nextPair+1,bests[id]);
    nextPair+=2;
}
void updateBest(u8 id,u8 value){
    u8 i;
    if(value>bests[id]){
        bests[id]=value;
        if(nextPair>=0x3800){
            iap(3,0x3600,0);
            nextPair=0x3600;
            for(i=0;i<10;i++)if(bests[i])appendPair(i);
        }else appendPair(id);
    }
    best=bests[id];
}
void threeDigits(u8 x,u8 row,u8 value){
    glyph(x,row,value>=100?value/100:16);
    number(x+12,row,value%100);
}
// The rightmost three cells are a moving cursor only on the active row.
void cursor(u8 row){
    u8 x,p,d;
    if(!address)return;
    for(p=0;p<2;p++){
        position(row*2+p,88);
        for(x=0;x<36;x++){
            d=(x+36-((nowTime/6)%12)*3)%36;
            sendByte(d<7?(p?63:252):d<16?(p?7:224):(p?1:128));
        }
        stopBus();
    }
    for(x=7;x<10;x++)shown[row*10+x]=255;
}
u8 songLabel(u8 index){
    return index==8?38:index+8;
}
u8 firstRow(void){
    if(state!=SONGS||choice<4)return 0;
    return choice==8?5:4;
}
void drawMenu(void){
    u8 row,n,id,j;
    bit selected;
    for(row=0;row<counts[state]&&row<4;row++){
        n=row+firstRow();
        selected=n==choice;
        if(state==SLOTS){
            slot=n;
            glyph(0,row,selected?13:16);
            label(16,row,17);
            glyph(45,row,n+1);
            label(65,row,loadSlot()?16:20);
            continue;
        }
        id=n;
        if(state==SONGS)id=songLabel(n);
        if(state==STYLE)id+=4;
        if(state==ACTION)id+=16;
        if(state==CONFIRM)id=n?26:19;
        glyph(0,row,selected?13:16);
        reverseText=selected;
        label(24,row,id);
        for(j=0;labels[id][j];j++);
        for(;j<4;j++)glyph(24+12*j,row,16);
        reverseText=0;

    }
}
void meter(void){
    u8 bar,x,height,p,phase,dots;
    if(!address)return;
    phase=nowTime/6+goal;
    for(p=0;p<2;p++){
        position(2+p,4);
        for(bar=0;bar<15;bar++){
            height=(bar*5+phase)&15;
            if(height>7)height=15-height;
            if(height>decay)height=decay;
            if(state>=AUTO&&state<=TEST){
                dots=255<<(7-height);
            }else{
                dots=(0xffffu<<(14-2*height))>>(8*p);
            }
            for(x=0;x<8;x++)sendByte(x<6?dots:0);
        }
        stopBus();
        if(state>=AUTO&&state<=TEST)return;
    }
}
void celebrate(void){
    u8 i;
    for(i=1;i<=6;i++){
        lamp(i,1);lamp(13-i,1);
        ticks=0;while(ticks<9);
        lamp(i,0);lamp(13-i,0);
    }
}
