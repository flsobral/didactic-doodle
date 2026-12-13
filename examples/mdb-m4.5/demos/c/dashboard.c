/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { DASH_TARGET_PAUSE=1,DASH_TARGET_MODE=2,DASH_TARGET_RESET=3 };

static float dashboard_pressure_at(const MdbDemo *d,double t) {
    static const float normal[5]={3.2f,6.4f,9.2f,5.4f,1.8f};
    static const float test[5]={0.0f,4.0f,6.4f,8.0f,12.0f};
    const float *sequence=d->test_mode?test:normal;
    t -= d->mode_start;
    if(t<=0.0) return d->mode_pressure;
    const int step=(int)floor(t/2.0); const float phase=(float)fmod(t,2.0);
    const float target=sequence[step%5];
    const float from=step==0?d->mode_pressure:sequence[(step-1)%5];
    if(phase>=0.65f) return target;
    return from+(target-from)*demo_ease(phase/0.65f);
}

void dashboard_sample_pressure(MdbDemo *d) {
    const uint64_t current = (uint64_t)(d->seconds*2.0);
    if (current-d->last_sample >= HISTORY_SAMPLES)
        d->last_sample = current-HISTORY_SAMPLES;
    while (d->last_sample < current) {
        const uint64_t sample = ++d->last_sample;
        d->history[sample % HISTORY_SAMPLES] = dashboard_pressure_at(d, (double)sample/2.0);
    }
}

static void dashboard_toggle_mode(MdbDemo *d, uint64_t now) {
    demo_advance_clock(d, now);
    d->mode_pressure = dashboard_pressure_at(d, d->seconds);
    d->mode_start = d->seconds;
    d->test_mode = !d->test_mode;
}

static void dashboard_reset(MdbDemo *d, uint64_t now) {
    d->seconds = 0;
    d->last_timestamp_ns = now;
    d->mode_start = 0;
    d->mode_pressure = 0;
    d->last_sample = 0;
    memset(d->history, 0, sizeof(d->history));
}

static float dashboard_slow_value(double t,const float *values,int count) {
    const int step=(int)floor(t/5.0); const float phase=(float)fmod(t,5.0);
    const float a=values[step%count], b=values[(step+1)%count];
    const float p=fminf(1.0f,phase/1.0f); return a+(b-a)*demo_ease(p);
}

static int dashboard_pressure_tenths(float value) {
    return (int)floorf(fminf(12.0f, fmaxf(0.0f, value))*10.0f + 0.5f);
}

static void dashboard_draw_gauge(MdbDemo *d,DoodleCanvas *c,float value) {
    const float cx=201,cy=233,r=156;
    const int tenths = dashboard_pressure_tenths(value);
    const int lit = tenths / 4;
    for (int i=0; i<30; ++i) {
        float degrees = 135.0f + (float)i*270.0f/29.0f;
        uint32_t active = i<10 ? MINT : (i<20 ? GOLD : CORAL);
        uint32_t dim = i<10 ? 0xFF3D716C : (i<20 ? 0xFF776643 : 0xFF794842);
        doodle_canvas_save(c);
        doodle_canvas_translate(c, cx, cy);
        doodle_canvas_rotate(c, degrees);
        round_rect(c, r-12, -5.5f, 24, 11, 4, i<lit ? active : dim);
        doodle_canvas_restore(c);
    }
    for(int k=0;k<=6;k++){float a=(135.0f+(float)k*45.0f)*0.01745329252f;char text[8];
        (void)snprintf(text,sizeof(text),"%d",k*2);weighted_label(d,c,text,cx+cosf(a)*116-7,cy+sinf(a)*116+6,19,WHITE,700U);}
    char v[24];(void)snprintf(v,sizeof(v),"%d.%d",tenths/10,tenths%10);
    centered_bold(d,c,v,cx,251,76,MINT); centered_bold(d,c,"bar",cx,284,28,WHITE);
}

void dashboard_draw(MdbDemo *d,DoodleCanvas *c) {
    static const float temps[7]={22,24,26,29,27,25,23}; static const float loads[7]={18,34,48,62,55,30,22};
    const float value=dashboard_pressure_at(d,d->seconds); char reading[32];
    rect(c,0,0,800,480,NAVY_DARK); centered_bold(d,c,"Embedded Dashboard",400,38,36,WHITE);
    rect(c,0,50,800,3,CORAL);
    round_rect(c,404,68,384,73,12,0xFF1B3555);bold_label(d,c,"Temperature",423,114,24,WHITE);
    line(c,623,82,623,127,2,0xFF8BC4E8);
    (void)snprintf(reading,sizeof(reading),"%.0f °C",dashboard_slow_value(d->seconds,temps,7));
    bold_label(d,c,reading,770-weighted_advance(d,reading,38,700U),121,38,GOLD);
    round_rect(c,404,151,384,73,12,0xFF1B3555);bold_label(d,c,"Load",423,197,24,WHITE);
    line(c,623,165,623,210,2,0xFF8BC4E8);
    (void)snprintf(reading,sizeof(reading),"%.0f %%",dashboard_slow_value(d->seconds,loads,7));
    bold_label(d,c,reading,770-weighted_advance(d,reading,38,700U),204,38,MINT);
    round_rect(c,404,235,384,137,12,0xFF1B3555);bold_label(d,c,"Last 30 s",422,263,21,WHITE);
    doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){422,277,348,78});
    for(int i=0;i<=4;i++){float y=277+(float)i*19.5f;line(c,422,y,770,y,1,0x334F7294);}
    const uint64_t last = d->last_sample;
    const uint64_t first = last >= HISTORY_SAMPLES-1 ? last-(HISTORY_SAMPLES-1) : 0;
    DoodlePoint area[HISTORY_SAMPLES+2];int n=0;
    area[n++]=(DoodlePoint){422,355};
    for(uint64_t tick=first;tick<=last;tick++) {
        area[n++]=(DoodlePoint){422+(float)(tick-first)*348.0f/60.0f,
            355-d->history[tick%HISTORY_SAMPLES]*6.5f};
    }
    area[n++]=(DoodlePoint){422+(float)(last-first)*348.0f/60.0f,355};
    if(n>=3 && doodle_canvas_fill_polygon(c,area,(uint32_t)n,demo_color(0x9935D6B3))!=DOODLE_OK)d->callback_error=1;
    for (uint64_t tick=first+1; tick<=last; ++tick) {
        const float x1 = 422+(float)(tick-1-first)*348.0f/60.0f;
        const float x2 = 422+(float)(tick-first)*348.0f/60.0f;
        const float y1 = 355-d->history[(tick-1)%HISTORY_SAMPLES]*6.5f;
        const float y2 = 355-d->history[tick%HISTORY_SAMPLES]*6.5f;
        line(c,x1,y1,x2,y2,2.5f,MINT);
    }
    doodle_canvas_restore(c);
    line(c,422,355,770,355,2,PALE);line(c,422,277,422,355,2,PALE);
    dashboard_draw_gauge(d,c,value);
    round_rect(c,12,398,252,68,12,CORAL); round_rect(c,274,398,252,68,12,GOLD); round_rect(c,536,398,252,68,12,MINT);
    centered_bold(d,c,d->paused?"Resume":"Pause",138,442,31,WHITE);
    centered_bold(d,c,"Mode",400,432,29,NAVY);
    centered(d,c,d->test_mode?"Test":"Normal",400,454,14,NAVY);
    centered_bold(d,c,"Reset",662,442,31,NAVY);
}
int dashboard_target_at(float x,float y){if(demo_inside(x,y,12,398,252,68))return DASH_TARGET_PAUSE;if(demo_inside(x,y,274,398,252,68))return DASH_TARGET_MODE;if(demo_inside(x,y,536,398,252,68))return DASH_TARGET_RESET;return TARGET_NONE;}
void dashboard_activate(MdbDemo *d,int target,uint64_t now){if(target==DASH_TARGET_PAUSE){demo_advance_clock(d,now);d->paused=!d->paused;}else if(target==DASH_TARGET_MODE)dashboard_toggle_mode(d,now);else if(target==DASH_TARGET_RESET)dashboard_reset(d,now);}
int dashboard_key_down(MdbDemo *d,int key,uint64_t now){if(key==32||key=='m'||key=='M'||key=='r'||key=='R'){if(key==32){demo_advance_clock(d,now);d->paused=!d->paused;}else if(key=='m'||key=='M')dashboard_toggle_mode(d,now);else dashboard_reset(d,now);return 1;}return 0;}
int dashboard_apply_capture_state(MdbDemo *d,const char *state){if(!strncmp(state,"dashboard-",10)){if(!strcmp(state,"dashboard-33"))d->seconds=33;else if(!strcmp(state,"dashboard-0")){d->seconds=0;d->paused=0;d->test_mode=0;d->mode_start=0;d->mode_pressure=0;}else if(!strcmp(state,"dashboard-paused")){d->seconds=33;d->paused=1;}else if(!strcmp(state,"dashboard-reset-paused")){d->seconds=0;d->paused=1;}else return 0;return 1;}return 0;}
void dashboard_capture_action(MdbDemo *d,int action,uint64_t now){if(action==DEMO_CAPTURE_DASH_PAUSE)dashboard_activate(d,DASH_TARGET_PAUSE,now);else if(action==DEMO_CAPTURE_DASH_RESET)dashboard_activate(d,DASH_TARGET_RESET,now);}
int dashboard_verify_fixture(MdbDemo *d){const float expected[5]={0,4,6.4f,8,12};for(int i=0;i<5;i++){d->test_mode=1;float got=dashboard_pressure_at(d,0.65+2.0*i);int lit=dashboard_pressure_tenths(got)/4;int want=(int)(expected[i]*2.5f);if(fabsf(got-expected[i])>0.001f||lit!=want)return 0;}return dashboard_pressure_tenths(6.36f)==64&&dashboard_pressure_tenths(6.36f)/4==16;}
int dashboard_verify(void) {
#define CHECK(condition, message) do { if (!(condition)) { fprintf(stderr, "interaction verification failed: %s\n", message); return 0; } } while (0)
    const uint64_t start = 1000000000ULL;
    MdbDemo dashboard = {0};
    dashboard.scene = SCENE_DASHBOARD;
    CHECK(fabsf(dashboard_pressure_at(&dashboard, 4.65) - 9.2f) < 0.001f &&
          dashboard_pressure_tenths(dashboard_pressure_at(&dashboard, 4.65)) / 4 > 20,
          "Dashboard enters red band");
    CHECK(fabsf(dashboard_pressure_at(&dashboard, 6.65) - 5.4f) < 0.001f &&
          dashboard_pressure_at(&dashboard, 6.65) < dashboard_pressure_at(&dashboard, 4.65),
          "Dashboard red-band value falls");
    const float normal = dashboard_pressure_at(&dashboard, 4.65f);
    dashboard.seconds = 4.65;
    dashboard.last_timestamp_ns = start;
    dashboard_toggle_mode(&dashboard, start);
    CHECK(dashboard.test_mode &&
          fabsf(dashboard_pressure_at(&dashboard, dashboard.seconds) - normal) < 0.001f,
          "Mode toggle preserves current pressure");
    DemoViewport dash_view = demo_viewport_fit(1000, 600, 800, 480);
    float dx = 138.0f*dash_view.scale + dash_view.offset_x;
    float dy = 432.0f*dash_view.scale + dash_view.offset_y;
    demo_viewport_to_design(&dash_view, &dx, &dy);
    CHECK(dashboard_target_at(dx, dy) == DASH_TARGET_PAUSE,
          "Dashboard resized button hit geometry");

    MdbDemo history = {0};
    history.scene = SCENE_DASHBOARD;
    demo_advance_clock(&history, start);
    demo_advance_clock(&history, 31000000000ULL);
    CHECK(fabs(history.seconds - 30.0) < 0.001, "Dashboard clock advances to history window");
    float saved_history[HISTORY_SAMPLES];
    memcpy(saved_history, history.history, sizeof(saved_history));
    history.paused = 1;
    demo_advance_clock(&history, 32000000000ULL);
    CHECK(fabs(history.seconds - 30.0) < 0.001 &&
          memcmp(saved_history, history.history, sizeof(saved_history)) == 0,
          "pause stops dashboard clock and history");
    dashboard_activate(&history, DASH_TARGET_PAUSE, 32000000000ULL);
    demo_advance_clock(&history, 32500000000ULL);
    CHECK(!history.paused && fabs(history.seconds - 30.5) < 0.001,
          "resume continues dashboard time");
#undef CHECK
    return 1;
}
