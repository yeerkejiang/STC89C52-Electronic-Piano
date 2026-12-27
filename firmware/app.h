enum {HOME, SONGS, STYLE, SLOTS, ACTION, CONFIRM, FREE, AUTO, GUIDE, TEST, RECORD, REPLAY, RESULT, MEMORY};
u8 state,choice,track,slot,action,key,oldKey,prevKey,button,lastButton;
u8 resultSource;
u8 score,hits,errors,goal,speed,phase,step,level;
u8 best,decay;
u8 refreshClock,panelSeconds,repairCell;
bit hadFault;
bit lastChord;
u8 used,indexPos,duration,recordNote;
u16 remaining,hold,nowTime,points;
u8 elapsed,misses,grade,countdown;
u8 code practiceRates[]={20,25,35,50,75,100};
u8 practiceIndex,perfectLimit,goodLimit;
void threeDigits(u8 x,u8 row,u8 value);
void practiceSpeed(void){
    label(48,3,35);
    threeDigits(72,3,practiceRates[practiceIndex]);
    glyph(108,3,15);
}
bit paused,dirty,answered,releaseKey;
u8 accessSlot(u8 cmd,u8 offset,u8 value){
    return iap(cmd,0x2000+(u16)slot*512+offset,value);
}
u8 songByte(u16 index){
    return readByte(0x2600+index*2);
}
bit loadSlot(void){
    u8 i,sum=0;
    used=accessSlot(1,1,0);
    if(accessSlot(1,0,0)!=0x53||!used||used>200||(used&1))return 0;
    for(i=0;i<used;i++){
        buffer[i]=accessSlot(1,i+3,0);
        if(!(i&1)&&buffer[i]>36)return 0;
        sum+=buffer[i];
    }
    return sum==accessSlot(1,2,0);
}
bit saveSlot(void){
    u8 i,sum=0;
    accessSlot(3,0,0);
    if(!used)return accessSlot(1,0,0)==255;
    for(i=0;i<used;i++){
        sum+=buffer[i];
        accessSlot(2,i+3,buffer[i]);
    }
    accessSlot(2,1,used);
    accessSlot(2,2,sum);
    accessSlot(2,0,0x53);
    return loadSlot();
}
void showLight(u8 k){
    if(k==light)return;
    lamp(light,0);light=k;lamp(k,1);
}
void enter(u8 next){
    sound(0);showLight(0);

    state=next;choice=0;paused=0;dirty=1;
    phase=0;step=0;remaining=0;goal=0;
    hits=errors=0;
    if(next!=RESULT){points=0;misses=0;grade=0;}
    countdown=next==TEST?3:0;
    if(countdown)remaining=100;
    releaseKey=1;
    zone=1;

}
u8 code counts[]={4,2,3,3,3,2};
#include "hud.h"
void progress(void){
    u8 i,end;
    if(!address)return;
    end=(u16)120*step/(offsets[track+1]-offsets[track]);
    position(3,4);
    for(i=0;i<120;i++)sendByte(i%6==5?0:i<end?0x7e:0x42);
    stopBus();
}
void compose(void){
    u8 i,n;
    if(state<=CONFIRM){drawMenu();return;}
    if(state==RESULT){
        label(8,0,score);
        if(score==22){
            threeDigits(40,0,grade);
            reverseText=1;
            glyph(99,0,grade>=95?17:grade>=90?18:grade>=80?19:grade>=70?20:grade>=60?21:22);
            reverseText=0;
            label(8,1,37);threeDigits(40,1,best);
            label(8,2,30);threeDigits(50,2,errors);
            label(8,3,31);threeDigits(50,3,misses);
        }else{
            threeDigits(0,2,hits);glyph(40,2,14);threeDigits(60,2,errors);
            if(resultSource==MEMORY){label(8,1,37);number(44,1,best);}
        }
        return;
    }
    {
        reverseText=1;
        label(2,0,state==FREE?0:state<=TEST?state-AUTO+4:state==MEMORY?3:2);
        reverseText=0;
        if(state>=AUTO&&state<=TEST)label(68,0,songLabel(track));
    }
    if(countdown){
        label(0,2,36);glyph(36,2,countdown);
    }else noteView(goal);
    if(state>=AUTO&&state<=TEST)progress();
    if(state==FREE&&goal){
        glyph(64,2,hz[goal-1]/100);
        number(76,2,hz[goal-1]%100);
    }
    if(state==GUIDE||state==TEST){
        glyph(48,2,13);
        for(i=0;i<2;i++){
            n=offsets[track]+step+i<offsets[track+1]?(songByte(offsets[track]+step+i)):0;
            n=n?(n-1)%12+1:0;
            glyph(72+24*i,2,n&&numbers[n]==numbers[n-1]?10:16);
            glyph(84+24*i,2,n?numbers[n]:11);
        }
    }
    if(state==TEST){
        if(paused)label(0,3,21);
        else if(answered)label(0,3,elapsed);
        else if(!countdown)threeDigits(0,3,step);
        practiceSpeed();
        return;
    }
    if(paused)label(0,3,21);
    else{
        if(state==MEMORY){number(0,3,level);label(60,3,37);number(90,3,bests[8]);}
        else if(state==RECORD||state==REPLAY)threeDigits(0,3,(state==RECORD?used:indexPos)/2);
        else if(state!=FREE)threeDigits(0,3,step);
        if(state==AUTO||state==REPLAY){
            label(65,3,35);number(94,3,speed);
        }
        if(state==GUIDE)threeDigits(90,3,errors);
    }
}
void draw(void){
    beginFrame();
    compose();
    flushFrame(state>=FREE&&state!=RESULT);
    if(state<=CONFIRM&&state!=SLOTS)cursor(choice-firstRow());
    if(state>=FREE&&state!=RESULT){if(sounding)decay=7;meter();}
}
void result(u8 title){
    u8 a=hits,b=errors;
    sound(0);showLight(0);
    if(state==TEST){
        updateBest(track==8?9:track,grade);
        if(grade>=95)celebrate();
    }
    if(state==MEMORY){
        updateBest(8,hits);
        if(hits==32)celebrate();
    }
    resultSource=state;
    enter(RESULT);score=title;hits=a;errors=b;
}
void finishRecord(void){
    sound(0);
    if(duration&&used<200){
        buffer[used++]=recordNote;
        buffer[used++]=duration;
    }
    hits=used/2;
    if(!used){enter(SLOTS);choice=slot;}
    else if(saveSlot())result(24);
    else result(25);
}
void parentMenu(void);
void selectItem(void){
    switch(state){
    case HOME:
        if(choice==3){enter(MEMORY);level=3;}
        else enter(choice==0?FREE:choice==1?SONGS:SLOTS);
        break;
    case SONGS:track=choice;enter(STYLE);break;
    case STYLE:enter(AUTO+choice);break;
    case SLOTS:
        slot=choice;
        if(loadSlot())enter(ACTION);
        else {enter(RECORD);used=duration=recordNote=0;}
        break;
    case ACTION:
        action=choice;
        if(!action){enter(REPLAY);indexPos=0;}
        else enter(CONFIRM);
        break;
    case CONFIRM:
        if(!choice)parentMenu();
        else if(action==1){enter(RECORD);used=duration=recordNote=0;}
        else {used=0;if(saveSlot())enter(SLOTS);else result(25);}
        break;
    }
}
void parentMenu(void){
    u8 source=state==RESULT?resultSource:state;
    if(source==HOME)return;
    if(source==RECORD && state==RECORD){
        finishRecord();
        if(state==RESULT && score==25)return;
    }
    if(source==STYLE){
        enter(SONGS);choice=track;
    }else if(source>=AUTO && source<=TEST){
        enter(STYLE);choice=source-AUTO;
    }else if(source==CONFIRM || source==REPLAY){
        enter(ACTION);choice=action;
    }else if(source==ACTION || source==RECORD){
        enter(SLOTS);choice=slot;
    }else{
        enter(HOME);
        if(source==SONGS)choice=1;
        if(source==SLOTS)choice=2;
        if(source==MEMORY)choice=3;
    }
}
void control(u8 b){
    if(b==4||b==5||state==RESULT){
        if(state==RECORD && b==4)finishRecord();
        else parentMenu();
    }else if(state<=CONFIRM){
        if(b==2)selectItem();
        else{
            choice=(choice+(b==1?counts[state]-1:1))%counts[state];
            dirty=1;
        }
    }else if(state==FREE||state==RECORD){
        zone=b-1;if(goal)goal=zone*12+(goal-1)%12+1;dirty=1;
    }else if(b==2){
        paused=!paused;sound(0);showLight(0);
        if(!paused){

            if((state==AUTO||state==REPLAY)&&remaining)sound(goal);
        }
        dirty=1;
    }else if(state==TEST){
        if(b==1&&practiceIndex>0)practiceIndex--;
        if(b==3&&practiceIndex+1<sizeof(practiceRates))practiceIndex++;
        dirty=1;
    }else if(state==GUIDE){
        if(b==1)enter(GUIDE);
        else {remaining=0;errors++;}
    }else if(state==AUTO||state==REPLAY){
        if(b==1&&speed>1)speed--;
        if(b==3&&speed<5)speed++;
        dirty=1;
    }
}
void liveNote(u8 n){
    if(n!=sounding){
        sound(n);dirty=1;
        if(n)goal=n;
    }
    if(state!=RECORD||(!recordNote&&!used&&!n))return;
    if(n!=recordNote||duration==255){
        if(duration){
            buffer[used++]=recordNote;
            buffer[used++]=duration;
            duration=0;
            if(used==200){finishRecord();return;}
        }
        recordNote=n;
    }
    duration++;
}
void play(void){
    u8 event,k,rate;
    if(countdown){
        if(!--remaining){
            countdown--;dirty=1;
            if(countdown)remaining=100;

        }
        return;
    }
    if(!remaining){
        if(state==REPLAY){
            if(indexPos>=used){parentMenu();return;}
            goal=buffer[indexPos++];
            remaining=(u16)buffer[indexPos++]*6/(speed+3);
        }else{
            if(offsets[track]+step>=offsets[track+1]){
                if(state==TEST){
                    grade=points/step;
                    result(22);
                }else result(23);
                return;
            }
            event=readByte(0x2601+2*(offsets[track]+step));
            goal=songByte(offsets[track]+step++);
            // Latch a single rate for the whole note, including both scoring windows.
            if(state==TEST){
                rate=practiceRates[practiceIndex];
                remaining=((u16)event*100+rate/2)/rate;
                perfectLimit=1000u/rate;
                goodLimit=2000u/rate;
            }else remaining=(u16)event*6/(speed+3);
        }
        if(!remaining)remaining=1;
        answered=0;elapsed=0;dirty=1;
        if(state==AUTO||state==REPLAY)sound(goal);
    }
    k=goal?(goal-1)%12+1:0;
    if(state==AUTO||state==REPLAY){
        if(remaining>2||state==REPLAY)showLight(k);
        remaining--;
        if(!remaining||(state==AUTO&&remaining==2)){sound(0);showLight(0);}
        return;
    }
    showLight(answered||(state==GUIDE&&(nowTime%50)<10)?0:k);
    sound(key?((goal-1)/12)*12+key:0);
    if(key&&key!=oldKey&&!answered){
        if(key==k){
            hits++;answered=1;
            if(state==TEST){
                elapsed=elapsed<=perfectLimit?32:elapsed<=goodLimit?33:34;
                points+=elapsed==32?100:elapsed==33?80:60;
            }
        }
        else {errors++;if(state==TEST){answered=1;elapsed=30;}}
        dirty=1;
    }
    if(state==GUIDE){
        if(answered&&!key)remaining=0;
    }else{
        if(!answered&&elapsed<255)elapsed++;
        if(!--remaining&&!answered)misses++;
    }
}
void memoryGame(void){
    if(!phase){
        for(step=level==3?0:level-1;step<level;step++)
            buffer[step]=(TL0+nowTime+step*7)%12+1;
        step=0;phase=1;dirty=1;
    }
    if(phase==1){
        if(!remaining){
            goal=buffer[step++]+12;
            showLight(goal-12);sound(goal);remaining=45;dirty=1;
        }
        if(--remaining==12){showLight(0);sound(0);}
        if(!remaining&&step==level){phase=2;step=0;goal=0;dirty=1;}
    }else{
        sound(key?key+12:0);
        if(key&&key!=oldKey){
            if(key!=buffer[step++]){errors++;result(23);}
            else if(step==level){
                hits=level;
                if(level==32)result(23);
                else {level++;phase=0;}
            }
        }
    }
}
void main(void){
    u8 sample,b,lastTick=0;
    TMOD=1;ET0=1;ET2=1;EA=1;TR0=1;
    ticks=0;while(ticks<60);
    prepareAssets();
    loadBests();
    screen();
    resetCache();beginFrame();
    label(24,1,29);
    flushFrame(0);
    for(sample=1;sample<=12;sample++){
        if(scan())break;
        showLight(sample<=6?7-sample:sample-6);lamp(13-light,1);sound(sample+12);
        ticks=0;while(ticks<14);
        lamp(13-light,0);
        showLight(0);
    }
    speed=3;practiceIndex=1;enter(HOME);
    lastTick=ticks;
    while(1){
        if((u8)(ticks-lastTick)<2)continue;
        lastTick+=2;nowTime++;
        sample=scan();
        if(sample==prevKey)key=sample;
        prevKey=sample;
        b=(~P2)&7;
        if(b==lastButton){
            if(b!=button){
                // Dispatch short presses on release so returning never also moves the cursor.
                if(button==1&&hold<70&&b!=5&&!lastChord)control(1);
                if(button==2&&hold<150)control(2);
                button=b;hold=0;

                if(b==4&&lastChord==0)control(3);
                if(!b)lastChord=0;
                if(b==5)lastChord=1;
            }
            if(button==5&&state==HOME&&hold<100&&++hold==100){
                for(sample=1;sample<=3;sample++)celebrate();
                lastTick=ticks;
            }
            if(button==1&&hold<70&&++hold==70)control(5);
            if(button==2&&hold<150&&++hold==150)control(4);
        }
        lastButton=b;
        if(!key)releaseKey=0;
        if(!paused&&!releaseKey){
            if(state==FREE||state==RECORD)liveNote(key?zone*12+key:0);
            else if(state==MEMORY)memoryGame();
            else if((state>=AUTO&&state<=TEST)||state==REPLAY)play();
        }
        oldKey=key;
        // A reset panel may still ACK but have its charge pump disabled.
        if(displayFault||!address){
            hadFault=1;
            if(++refreshClock<25){
                if(refreshClock==1)transmit('!');
                continue;
            }
            refreshClock=0;
            screen();
            if(!address)continue;
            resetCache();dirty=1;
        }else if(++refreshClock>=100){
            refreshClock=0;
            if(++panelSeconds>=3){
                panelSeconds=0;
                configurePanel();
            }
            transmit(hadFault?'R':'.');
            hadFault=0;
        }
        // Gradually rebuild display RAM after an unobserved panel reset.
        if(nowTime%10==0){
            if(shown[repairCell]!=255){
                writeCell(4+(repairCell%10)*12,repairCell/10,shown[repairCell]);
            }
            if(++repairCell==40){
                repairCell=0;
                if(state>=AUTO&&state<=TEST)progress();
                if(state>=FREE&&state!=RESULT)meter();
            }
        }
        if(dirty){dirty=0;draw();}
        else if(state<=CONFIRM&&state!=SLOTS&&nowTime%6==0)cursor(choice-firstRow());
        else if(state>=FREE&&state!=RESULT&&nowTime%6==0&&(sounding||decay)){
            if(sounding)decay=7;
            else if(decay)decay--;
            meter();
        }
    }
}
