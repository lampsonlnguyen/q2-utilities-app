/* SPDX-License-Identifier: GPL-3.0-only */
#include "../src/extra_tools.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void show(ExtraTools *s,ToolKind kind,int64_t now,const struct tm *today,
                 char *a,char *b,char *c) {
    extra_display(s,kind,now,today,a,96,b,96,c,96);
}
int main(void) {
    char dir[]="/tmp/q2-extra-suite-XXXXXX";
    assert(mkdtemp(dir));
    char tasks[320],counters[320];
    snprintf(tasks,sizeof tasks,"%s/tasks.tsv",dir);
    snprintf(counters,sizeof counters,"%s/counters.tsv",dir);
    ExtraTools s;
    extra_init(&s,tasks);
    assert(s.pomo.work_minutes==25 && s.pomo.break_minutes==5);
    assert(s.metro.bpm==120 && s.countdown.remaining_ms==300000);
    assert(extra_button_count(TOOL_POMODORO)==7);
    char a[96],b[96],c[96];
    const struct tm leap={.tm_year=124,.tm_mon=1,.tm_mday=29};
    extra_action(&s,TOOL_POMODORO,0,1000,&leap); /* start 25 minutes */
    extra_tick(&s,1501000);
    assert(s.pomo.sessions==1 && s.pomo.phase==1);
    show(&s,TOOL_POMODORO,1501000,&leap,a,b,c);
    assert(strstr(b,"break"));
    extra_action(&s,TOOL_POMODORO,0,1502000,&leap); /* pause */
    assert(!s.pomo.running);
    extra_action(&s,TOOL_POMODORO,2,1503000,&leap); /* back to focus */
    assert(s.pomo.phase==0 && s.pomo.remaining_ms==25*60000);

    extra_action(&s,TOOL_COUNTDOWN,3,3000,&leap);
    assert(s.countdown.remaining_ms==360000);
    extra_action(&s,TOOL_COUNTDOWN,0,4000,&leap);
    extra_tick(&s,364000);
    assert(!s.countdown.running && s.countdown.remaining_ms==0);
    extra_action(&s,TOOL_COUNTDOWN,1,365000,&leap);
    assert(s.countdown.remaining_ms==360000);

    extra_action(&s,TOOL_METRONOME,2,1000,&leap);
    assert(s.metro.bpm==121);
    show(&s,TOOL_METRONOME,1000,&leap,a,b,c);
    assert(!strcmp(a,"121 BPM   1/4"));
    extra_action(&s,TOOL_METRONOME,7,1000,&leap);
    show(&s,TOOL_METRONOME,1000,&leap,a,b,c);
    assert(strstr(a,"Muted")); /* not told by the button's label alone */
    extra_action(&s,TOOL_METRONOME,7,1000,&leap);
    extra_action(&s,TOOL_METRONOME,5,2000,&leap);
    assert(s.metro.beats_per_bar==6);
    extra_action(&s,TOOL_METRONOME,6,3000,&leap);
    extra_action(&s,TOOL_METRONOME,6,3500,&leap);
    assert(s.metro.bpm==120);
    extra_action(&s,TOOL_METRONOME,0,3600,&leap);
    int16_t regular[METRO_CLICK_FRAMES * 2], accent[METRO_CLICK_FRAMES * 2];
    metro_click_pcm(regular,false);
    metro_click_pcm(accent,true);
    assert(regular[0]==0 && accent[0]==0);
    assert(memcmp(regular,accent,sizeof regular)!=0);
    for(unsigned i=0;i<METRO_CLICK_FRAMES;i++) {
        assert(regular[2*i]==regular[2*i+1]);
        assert(accent[2*i]==accent[2*i+1]);
    }
    assert(abs(regular[METRO_CLICK_FRAMES*2-1])<20);
    assert(metro_beat_index(&s.metro,3600)==0);
    assert(metro_beat_index(&s.metro,4099)==0);
    assert(metro_beat_index(&s.metro,4100)==1);
    assert(metro_beat_index(&s.metro,6600)==6);
    extra_action(&s,TOOL_METRONOME,7,4100,&leap);
    assert(s.metro.muted);
    extra_action(&s,TOOL_METRONOME,7,4100,&leap);
    assert(!s.metro.muted);
    show(&s,TOOL_METRONOME,4100,&leap,a,b,c);
    assert(strstr(a,"BPM") && strstr(b,"ACTIVE"));

    /* Classic metronome: the pendulum angle follows beat phase, and
     * the weight rides the log tempo scale (high for slow, low for
     * fast). At 120 BPM the beat is 500 ms: centre at 0 ms, right
     * extreme at 125 ms, centre at 250 ms, left extreme at 375 ms. */
    assert(metro_pendulum_angle_deg(120,0)==0.0);
    double angle=metro_pendulum_angle_deg(120,125);
    assert(angle>23.0 && angle<25.0);
    angle=metro_pendulum_angle_deg(120,250);
    assert(angle>-1.0 && angle<1.0);
    angle=metro_pendulum_angle_deg(120,375);
    assert(angle>-25.0 && angle<-23.0);
    assert(metro_pendulum_angle_deg(60,250)>23.0);
    assert(metro_pendulum_angle_deg(0,100)==0.0);
    assert(metro_weight_dist(40)==115.0);
    assert(metro_weight_dist(208)==40.0);
    assert(metro_weight_dist(60)>metro_weight_dist(120));
    assert(metro_weight_dist(120)>metro_weight_dist(180));
    assert(metro_weight_dist(120)>63.0 && metro_weight_dist(120)<67.0);
    assert(metro_scale_y(120,192)==127);
    assert(metro_scale_y(40,192)==77);
    assert(metro_scale_y(208,192)==152);
    double sx,cy;
    metro_rod_dir(0.0,&sx,&cy);
    assert(sx==0.0 && cy>0.99 && cy<1.01);
    metro_rod_dir(90.0,&sx,&cy);
    assert(sx>0.99 && sx<1.01 && cy>-0.01 && cy<0.01);

    show(&s,TOOL_CONVERTER,0,&leap,a,b,c);
    assert(strstr(a,"km") && strstr(b,"mi"));
    extra_action(&s,TOOL_CONVERTER,0,0,&leap);
    show(&s,TOOL_CONVERTER,0,&leap,a,b,c);
    assert(strstr(a,"kg") && strstr(b,"lb"));
    /* Decimal keypad, selectable units, swap, and affine temperatures. */
    extra_action(&s,TOOL_CONVERTER,16,0,&leap);
    extra_action(&s,TOOL_CONVERTER,5,0,&leap);
    extra_action(&s,TOOL_CONVERTER,14,0,&leap);
    extra_action(&s,TOOL_CONVERTER,9,0,&leap);
    assert(!strcmp(s.converter.entry,"1.5"));
    double result;
    assert(converter_result(&s.converter,&result) && result>3.3069 && result<3.3070);
    extra_action(&s,TOOL_CONVERTER,0,0,&leap);
    strcpy(s.converter.entry,"-40");
    assert(converter_result(&s.converter,&result) && result>-40.000001 && result<-39.999999);
    extra_action(&s,TOOL_CONVERTER,3,0,&leap);
    assert(converter_result(&s.converter,&result) && result>233.14999 && result<233.15001);
    strcpy(s.converter.entry,"-274");
    assert(!converter_result(&s.converter,&result));
    extra_action(&s,TOOL_CONVERTER,1,0,&leap);
    strcpy(s.converter.entry,"273.15");
    assert(converter_result(&s.converter,&result) && result==0);
    s.converter.kind=5;s.converter.from=1;s.converter.to=0;
    strcpy(s.converter.entry,"1");
    assert(converter_result(&s.converter,&result) && result>3.78541 && result<3.78542);
    s.converter.kind=7;s.converter.from=1;s.converter.to=0;
    assert(converter_result(&s.converter,&result) && result>1.048575 && result<1.048577);

    extra_action(&s,TOOL_RANDOM,0,1000,&leap);
    assert(s.random.result>=1 && s.random.result<=100);
    extra_action(&s,TOOL_RANDOM,1,1000,&leap);
    assert(s.random.result>=1 && s.random.result<=6);
    extra_action(&s,TOOL_RANDOM,1,1000,&leap);
    assert(s.random.result==0 || s.random.result==1);

    extra_action(&s,TOOL_DATE,2,1000,&leap);
    show(&s,TOOL_DATE,0,&leap,a,b,c);
    assert(!strcmp(a,"2024-03-01"));
    extra_action(&s,TOOL_DATE,1,1000,&leap);
    assert(s.date.delta==0);
    extra_action(&s,TOOL_DATE,0,1000,&leap);
    show(&s,TOOL_DATE,0,&leap,a,b,c);
    assert(!strcmp(a,"2024-01-30"));
    extra_action(&s,TOOL_DATE,4,1000,&leap);
    assert(s.date.delta==0);

    show(&s,TOOL_ENGINEERING,0,&leap,a,b,c);
    assert(strstr(a,"2 V") && strstr(a,"0.04 W"));
    extra_action(&s,TOOL_ENGINEERING,0,0,&leap);
    show(&s,TOOL_ENGINEERING,0,&leap,a,b,c);
    assert(strstr(a,"2.5 V"));
    extra_action(&s,TOOL_ENGINEERING,0,0,&leap);
    show(&s,TOOL_ENGINEERING,0,&leap,a,b,c);
    assert(strstr(a,"15 h"));

    extra_action(&s,TOOL_COUNTER,0,0,&leap);
    extra_action(&s,TOOL_COUNTER,0,0,&leap);
    assert(s.counter.values[0]==2 && !s.counter.save_error);
    extra_action(&s,TOOL_COUNTER,3,0,&leap);
    extra_action(&s,TOOL_COUNTER,0,0,&leap);
    assert(s.counter.values[1]==1);
    ExtraTools second;
    extra_init(&second,tasks);
    assert(second.counter.values[0]==2 && second.counter.values[1]==1);
    extra_action(&second,TOOL_COUNTER,2,0,&leap);
    assert(second.counter.values[0]==0);
    assert(unlink(counters)==0);
    assert(rmdir(dir)==0);
    puts("Eight offline tools: timers, converters, RNG, Gregorian dates, engineering and SD counters passed");
    return 0;
}
