/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_app.h>
#include <board/board_backend.h>
#include <doodle/doodle_canvas.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_renderer.h>
#include <doodle/doodle_renderer_provider.h>
#include <doodle/doodle_text.h>
#include <magic/magic_context.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#endif

enum { SCENE_GALLERY, SCENE_DASHBOARD, SCENE_QUOTES };
enum { HISTORY_SAMPLES = 61 };
enum { TARGET_NONE, TARGET_GALLERY_CLIP, TARGET_GALLERY_PAUSE,
       TARGET_DASH_PAUSE, TARGET_DASH_MODE, TARGET_DASH_RESET,
       TARGET_QUOTE_0 = 20, TARGET_SHEET_CLOSE = 30, TARGET_BACKDROP = 31 };
enum { PAPER = 0xFFF5F2EA, NAVY = 0xFF203960, NAVY_DARK = 0xFF142743,
       MINT = 0xFF83D5BF, GOLD = 0xFFF4C96D, CORAL = 0xFFF1806A,
       WHITE = 0xFFFFFFFF, PALE = 0xFFE3EBF4, INK = 0xFF203960,
       CARD = 0xFFFFFCF5, MUTED = 0xFF8090A2, GREEN = 0xFF14815D,
       RED = 0xFFC84D3C };

typedef struct MdbProduct { char name[24]; float points[30]; } MdbProduct;
typedef struct MdbDemo {
    BoardBackend *backend; BoardApp *app; MagicContext *magic;
    DoodleRenderer *renderer; DoodleImage *image;
    int scene; int callback_error; int clip_enabled; int paused; int test_mode; int capture_freeze;
    int frame_limit, frame_index;
    int capture_sequence; int capture_sequence_step;
    int pressed_target; uint32_t pressed_pointer; int focused_product; int selected_product;
    float pointer_x, pointer_y; int pointer_valid;
    double seconds; uint64_t last_timestamp_ns, capture_sequence_started_ns;
    double mode_start;
    float mode_pressure;
    float history[HISTORY_SAMPLES];
    uint64_t last_sample;
    float sheet_from, sheet_target, sheet_progress; uint64_t sheet_started_ns;
    uint64_t sheet_duration_ns; int sheet_animating;
    MdbProduct products[4];
} MdbDemo;

static DoodleColor color(uint32_t value) {
    return (DoodleColor){((value >> 16U) & 255U) / 255.0f,
                         ((value >> 8U) & 255U) / 255.0f,
                         (value & 255U) / 255.0f,
                         ((value >> 24U) & 255U) / 255.0f};
}
static void rect(DoodleCanvas *c, float x, float y, float w, float h, uint32_t col) {
    doodle_canvas_draw_rect(c, (DoodleRect){x,y,w,h},
        (DoodlePaint){color(col),1.0f,DOODLE_PAINT_FILL});
}
static void round_rect(DoodleCanvas *c,float x,float y,float w,float h,float r,uint32_t col) {
    doodle_canvas_draw_round_rect(c,(DoodleRect){x,y,w,h},r,
        (DoodlePaint){color(col),1.0f,DOODLE_PAINT_FILL});
}
static void line(DoodleCanvas *c,float x1,float y1,float x2,float y2,float width,uint32_t col) {
    doodle_canvas_draw_line(c,(DoodlePoint){x1,y1},(DoodlePoint){x2,y2},
        (DoodlePaint){color(col),width,DOODLE_PAINT_STROKE});
}
static void circle(DoodleCanvas *c,float x,float y,float r,uint32_t col) {
    doodle_canvas_draw_circle(c,(DoodlePoint){x,y},r,(DoodlePaint){color(col),1.0f,DOODLE_PAINT_FILL});
}
static void label(DoodleCanvas *c,const char *text,float x,float baseline,float size,uint32_t col) {
    doodle_canvas_draw_text(c,text,x,baseline,(DoodleTextStyle){color(col),size,"Roboto"});
}
static void centered(MdbDemo *d,DoodleCanvas *c,const char *text,float cx,float baseline,float size,uint32_t col) {
    DoodleTextLayout *layout=NULL; DoodleTextMetrics m={0};
    m.struct_size=sizeof(m); m.abi_version=DOODLE_ABI_VERSION;
    if (doodle_text_layout_create(d->renderer,text,(DoodleTextStyle){color(col),size,"Roboto"},&layout)==DOODLE_OK) {
        if(doodle_text_layout_query_metrics(layout,DOODLE_ABI_VERSION,&m)==DOODLE_OK)
            (void)doodle_canvas_draw_text_layout(c,layout,cx-m.advance*0.5f,baseline);
        else d->callback_error=1;
        doodle_text_layout_release(layout);
    } else d->callback_error=1;
}
static void weighted_label(MdbDemo *d,DoodleCanvas *c,const char *text,float x,
                           float baseline,float size,uint32_t col,uint32_t weight) {
    DoodleTextLayout *layout=NULL;
    DoodleResult result=doodle_text_layout_create_weighted(d->renderer,text,
        (DoodleTextStyle){color(col),size,"Roboto"},weight,&layout);
    if(result!=DOODLE_OK){d->callback_error=1;return;}
    result=doodle_canvas_draw_text_layout(c,layout,x,baseline);
    if(result!=DOODLE_OK)d->callback_error=1;
    doodle_text_layout_release(layout);
}
static void bold_label(MdbDemo *d,DoodleCanvas *c,const char *text,float x,
                       float baseline,float size,uint32_t col) {
    weighted_label(d,c,text,x,baseline,size,col,700U);
}
static float weighted_advance(MdbDemo *d,const char *text,float size,uint32_t weight) {
    DoodleTextLayout *layout=NULL;
    DoodleTextMetrics metrics={sizeof(metrics),DOODLE_ABI_VERSION};
    DoodleResult result=doodle_text_layout_create_weighted(d->renderer,text,
        (DoodleTextStyle){color(NAVY),size,"Roboto"},weight,&layout);
    if(result==DOODLE_OK){result=doodle_text_layout_query_metrics(layout,DOODLE_ABI_VERSION,&metrics);doodle_text_layout_release(layout);}
    if(result!=DOODLE_OK)d->callback_error=1;
    return metrics.advance;
}
static void centered_bold(MdbDemo *d,DoodleCanvas *c,const char *text,float cx,
                          float baseline,float size,uint32_t col) {
    bold_label(d,c,text,cx-weighted_advance(d,text,size,700U)*0.5f,baseline,size,col);
}
static int inside(float x,float y,float left,float top,float w,float h) {
    return x>=left && y>=top && x<=left+w && y<=top+h;
}
typedef struct DemoViewport { float scale, offset_x, offset_y; } DemoViewport;
static DemoViewport demo_viewport_fit(float sw,float sh,float dw,float dh) {
    const float scale=fminf(sw/dw,sh/dh);
    return (DemoViewport){scale,(sw-dw*scale)*0.5f,(sh-dh*scale)*0.5f};
}
static void demo_viewport_to_design(const DemoViewport *v,float *x,float *y) {
    *x=(*x-v->offset_x)/v->scale;
    *y=(*y-v->offset_y)/v->scale;
}
static int read_file(const char *path,uint8_t **bytes,uint64_t *length) {
    FILE *f=fopen(path,"rb"); long n; uint8_t *p;
    if(!f) return 0;
    if(fseek(f,0,SEEK_END)!=0||(n=ftell(f))<=0||fseek(f,0,SEEK_SET)!=0){fclose(f);return 0;}
    p=(uint8_t*)malloc((size_t)n); if(!p){fclose(f);return 0;}
    if(fread(p,1,(size_t)n,f)!=(size_t)n){free(p);fclose(f);return 0;}
    fclose(f); *bytes=p; *length=(uint64_t)n; return 1;
}
static int load_quotes(MdbDemo *d,const char *path) {
    static const char *names[4]={"Coffee","Cocoa","Corn","Soybeans"};
    FILE *f=fopen(path,"r"); char row[2048]; int n=0;
    if(!f) return 0;
    while(fgets(row,sizeof(row),f) && n<4) {
        char *sep,*value,*save=NULL; int count=0;
        if(row[0]=='#'||row[0]=='\n') continue;
        row[strcspn(row,"\r\n")]=0; sep=strchr(row,'|'); if(!sep) {fclose(f);return 0;}
        *sep++=0; if(strcmp(row,names[n])!=0) {fclose(f);return 0;}
        value=strtok_r(sep,",",&save);
        while(value && count<30) { d->products[n].points[count++]=strtof(value,NULL); value=strtok_r(NULL,",",&save); }
        if(count!=30||value) {fclose(f);return 0;}
        (void)snprintf(d->products[n].name,sizeof(d->products[n].name),"%s",row); ++n;
    }
    fclose(f); return n==4;
}
static int register_roboto(const char *regular_path, const char *bold_path) {
#ifdef __APPLE__
    const char *paths[2]={regular_path,bold_path};
    for(int i=0;i<2;i++) {
        CFURLRef url=CFURLCreateFromFileSystemRepresentation(kCFAllocatorDefault,
            (const UInt8*)paths[i],(CFIndex)strlen(paths[i]),false);
        if(!url)return 0;
        CFErrorRef error=NULL;
        Boolean registered=CTFontManagerRegisterFontsForURL(url,kCTFontManagerScopeProcess,&error);
        if(error)CFRelease(error);CFRelease(url);
        if(!registered)return 0;
    }
    return 1;
#else
    (void)regular_path;(void)bold_path;return 1;
#endif
}
static void sample_pressure(MdbDemo *d);

static void advance_clock(MdbDemo *d,uint64_t now) {
    if(d->last_timestamp_ns && now>=d->last_timestamp_ns && !d->paused && !d->capture_freeze)
        d->seconds+=(double)(now-d->last_timestamp_ns)/1000000000.0;
    d->last_timestamp_ns=now;
    if (d->scene == SCENE_DASHBOARD) sample_pressure(d);
}
static float ease(float x) { return x*x*(3.0f-2.0f*x); }
static float gallery_radius(double t) {
    const float phase=(float)fmod(t,4.0); float x;
    if(phase<1.0f) x=0.22f*ease(phase);
    else if(phase<2.0f) x=0.22f+0.28f*ease(phase-1.0f);
    else if(phase<3.0f) x=0.50f-0.28f*ease(phase-2.0f);
    else x=0.22f*(1.0f-ease(phase-3.0f));
    return x;
}
static float pressure_at(const MdbDemo *d,double t) {
    static const float normal[5]={3.2f,6.4f,9.2f,5.4f,1.8f};
    static const float test[5]={0.0f,4.0f,6.4f,8.0f,12.0f};
    const float *sequence=d->test_mode?test:normal;
    t -= d->mode_start;
    if(t<=0.0) return d->mode_pressure;
    const int step=(int)floor(t/2.0); const float phase=(float)fmod(t,2.0);
    const float target=sequence[step%5];
    const float from=step==0?d->mode_pressure:sequence[(step-1)%5];
    if(phase>=0.65f) return target;
    return from+(target-from)*ease(phase/0.65f);
}
static void sample_pressure(MdbDemo *d) {
    const uint64_t current = (uint64_t)(d->seconds*2.0);
    if (current-d->last_sample >= HISTORY_SAMPLES)
        d->last_sample = current-HISTORY_SAMPLES;
    while (d->last_sample < current) {
        const uint64_t sample = ++d->last_sample;
        d->history[sample % HISTORY_SAMPLES] = pressure_at(d, (double)sample/2.0);
    }
}

static void toggle_mode(MdbDemo *d, uint64_t now) {
    advance_clock(d, now);
    d->mode_pressure = pressure_at(d, d->seconds);
    d->mode_start = d->seconds;
    d->test_mode = !d->test_mode;
}

static void reset_dashboard(MdbDemo *d, uint64_t now) {
    d->seconds = 0;
    d->last_timestamp_ns = now;
    d->mode_start = 0;
    d->mode_pressure = 0;
    d->last_sample = 0;
    memset(d->history, 0, sizeof(d->history));
}

static float slow_value(double t,const float *values,int count) {
    const int step=(int)floor(t/5.0); const float phase=(float)fmod(t,5.0);
    const float a=values[step%count], b=values[(step+1)%count];
    const float p=fminf(1.0f,phase/1.0f); return a+(b-a)*ease(p);
}
static void sheet_progress(MdbDemo *d,uint64_t now) {
    if(!d->sheet_animating) return;
    if(now<=d->sheet_started_ns) return;
    const float p=fminf(1.0f,(float)(now-d->sheet_started_ns)/(float)d->sheet_duration_ns);
    const float eased=d->sheet_target>d->sheet_from?1.0f-(1.0f-p)*(1.0f-p):p*p;
    d->sheet_progress=d->sheet_from+(d->sheet_target-d->sheet_from)*eased;
    if(p>=1.0f){d->sheet_progress=d->sheet_target;d->sheet_animating=0;}
}
static void sheet_request(MdbDemo *d,int open,uint64_t now) {
    sheet_progress(d,now); if(open && d->selected_product<0) d->selected_product=d->focused_product;
    d->sheet_from=d->sheet_progress; d->sheet_target=open?1.0f:0.0f; d->sheet_started_ns=now;
    d->sheet_duration_ns=(uint64_t)((open?280000000.0:220000000.0)*fabs(d->sheet_target-d->sheet_from));
    if(!d->sheet_duration_ns){d->sheet_progress=d->sheet_target;d->sheet_animating=0;}
    else d->sheet_animating=1;
}
static int sheet_is_visible(const MdbDemo *d) { return d->sheet_progress>0.001f||d->sheet_animating; }
static float quote_percent(const MdbProduct *p,int start) {
    const float base=p->points[start]; return base==0?0:(p->points[29]-base)*100.0f/base;
}
static void money(char *out,size_t cap,float value) {
    const unsigned long whole=(unsigned long)floorf(value), cents=(unsigned long)lroundf((value-(float)floorf(value))*100.0f);
    if(whole>=1000UL)(void)snprintf(out,cap,"R$%lu,%03lu.%02lu",whole/1000UL,whole%1000UL,cents);
    else (void)snprintf(out,cap,"R$%lu.%02lu",whole,cents);
}
static void draw_gallery(MdbDemo *d,DoodleCanvas *c,uint64_t now) {
    const float phase=(float)fmod(d->seconds,4.0); const float radius=gallery_radius(d->seconds);
    (void)now;
    rect(c,0,0,960,600,PAPER);
    bold_label(d,c,"Drawing Gallery",26,30,22,NAVY);
    round_rect(c,686,12,128,48,16,d->clip_enabled?NAVY:MUTED);
    label(c,d->clip_enabled?"Clip: On":"Clip: Off",704,42,15,WHITE);
    round_rect(c,826,12,108,48,16,d->paused?GOLD:CORAL);
    label(c,d->paused?"Resume":"Pause",846,42,15,NAVY);
    round_rect(c,24,82,912,360,15,NAVY);
    if(d->clip_enabled){doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){24,82,912,360});}
    bold_label(d,c,"Magic",56,158,62,WHITE);
    bold_label(d,c,"Doodle",56,220,62,GOLD);
    bold_label(d,c,"Board",56,282,62,WHITE);
    round_rect(c,58,316,214,14,7,CORAL);round_rect(c,58,344,166,10,5,MINT);
    DoodlePoint triangle[3]={{278,355},{324,276},{370,355}};
    if(doodle_canvas_fill_polygon(c,triangle,3,color(CORAL))!=DOODLE_OK)d->callback_error=1;
    circle(c,393,346,18,MINT);
    doodle_canvas_save(c);doodle_canvas_translate(c,560,228);doodle_canvas_rotate(c,-24);
    round_rect(c,-61,-61,122,122,0,0xDDF1806A);doodle_canvas_restore(c);
    doodle_canvas_draw_round_rect(c,(DoodleRect){398,166,148,148},20,
        (DoodlePaint){color(WHITE),8.0f,DOODLE_PAINT_STROKE});
    doodle_canvas_save(c);doodle_canvas_translate(c,512,251);doodle_canvas_rotate(c,phase*90.0f);
    round_rect(c,-78,-78,156,156,radius*156.0f,GOLD);doodle_canvas_restore(c);
    doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){720,280,216,162});
    for(int band=0;band<3;band++)for(int i=0;i<12;i++){
        float a=(180.0f+(float)i*90.0f/11.0f)*0.01745329252f;
        float r1=168.0f-(float)band*34.0f,r2=r1-27.0f;
        line(c,890+cosf(a)*r1,436+sinf(a)*r1,890+cosf(a)*r2,436+sinf(a)*r2,25,
            band==0?MINT:(band==1?GOLD:CORAL));
    }
    doodle_canvas_restore(c);
    if(d->image && doodle_canvas_draw_image(c,d->image,(DoodleRect){727,105,142,142},DOODLE_IMAGE_SAMPLING_NEAREST)!=DOODLE_OK)d->callback_error=1;
    circle(c,641,371,18,MINT);
    if(d->clip_enabled)doodle_canvas_restore(c);
    round_rect(c,24,460,300,122,13,CARD);round_rect(c,336,460,282,122,13,CARD);round_rect(c,630,460,306,122,13,CARD);
    bold_label(d,c,"Shapes",42,487,18,NAVY);round_rect(c,43,505,56,56,10,CORAL);circle(c,133,533,28,GOLD);
    DoodlePoint tiny[3]={{177,560},{205,506},{233,560}};(void)doodle_canvas_fill_polygon(c,tiny,3,color(MINT));
    bold_label(d,c,"Clipping",354,487,18,NAVY);
    doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){359,503,232,63});
    for(int i=-4;i<12;i++)line(c,360+i*22,566,404+i*22,503,7,MINT);
    doodle_canvas_restore(c);
    bold_label(d,c,"Image",648,487,18,NAVY);
    if(d->image && doodle_canvas_draw_image(c,d->image,(DoodleRect){741,488,84,84},DOODLE_IMAGE_SAMPLING_NEAREST)!=DOODLE_OK)d->callback_error=1;
}
static int pressure_tenths(float value) {
    return (int)floorf(fminf(12.0f, fmaxf(0.0f, value))*10.0f + 0.5f);
}

static void draw_gauge(MdbDemo *d,DoodleCanvas *c,float value) {
    const float cx=201,cy=233,r=156;
    const int tenths = pressure_tenths(value);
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
static void draw_dashboard(MdbDemo *d,DoodleCanvas *c) {
    static const float temps[7]={22,24,26,29,27,25,23}; static const float loads[7]={18,34,48,62,55,30,22};
    const float value=pressure_at(d,d->seconds); char reading[32];
    rect(c,0,0,800,480,NAVY_DARK); centered_bold(d,c,"Embedded Dashboard",400,38,36,WHITE);
    rect(c,0,50,800,3,CORAL);
    round_rect(c,404,68,384,73,12,0xFF1B3555);bold_label(d,c,"Temperature",423,114,24,WHITE);
    line(c,623,82,623,127,2,0xFF8BC4E8);
    (void)snprintf(reading,sizeof(reading),"%.0f °C",slow_value(d->seconds,temps,7));
    bold_label(d,c,reading,770-weighted_advance(d,reading,38,700U),121,38,GOLD);
    round_rect(c,404,151,384,73,12,0xFF1B3555);bold_label(d,c,"Load",423,197,24,WHITE);
    line(c,623,165,623,210,2,0xFF8BC4E8);
    (void)snprintf(reading,sizeof(reading),"%.0f %%",slow_value(d->seconds,loads,7));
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
    if(n>=3 && doodle_canvas_fill_polygon(c,area,(uint32_t)n,color(0x9935D6B3))!=DOODLE_OK)d->callback_error=1;
    for (uint64_t tick=first+1; tick<=last; ++tick) {
        const float x1 = 422+(float)(tick-1-first)*348.0f/60.0f;
        const float x2 = 422+(float)(tick-first)*348.0f/60.0f;
        const float y1 = 355-d->history[(tick-1)%HISTORY_SAMPLES]*6.5f;
        const float y2 = 355-d->history[tick%HISTORY_SAMPLES]*6.5f;
        line(c,x1,y1,x2,y2,2.5f,MINT);
    }
    doodle_canvas_restore(c);
    line(c,422,355,770,355,2,PALE);line(c,422,277,422,355,2,PALE);
    draw_gauge(d,c,value);
    round_rect(c,12,398,252,68,12,CORAL); round_rect(c,274,398,252,68,12,GOLD); round_rect(c,536,398,252,68,12,MINT);
    centered_bold(d,c,d->paused?"Resume":"Pause",138,442,31,WHITE);
    centered_bold(d,c,"Mode",400,432,29,NAVY);
    centered(d,c,d->test_mode?"Test":"Normal",400,454,14,NAVY);
    centered_bold(d,c,"Reset",662,442,31,NAVY);
}
static void draw_sparkline(DoodleCanvas *c,const MdbProduct *p,float x,float y,float w,float h,int start,uint32_t col) {
    float lo=p->points[start],hi=lo; for(int i=start;i<30;i++){lo=fminf(lo,p->points[i]);hi=fmaxf(hi,p->points[i]);}
    if(hi-lo<0.01f) hi=lo+1.0f;
    for(int i=start+1;i<30;i++){float x1=x+(float)(i-start-1)*w/(float)(29-start),x2=x+(float)(i-start)*w/(float)(29-start);
        float y1=y+h-(p->points[i-1]-lo)*h/(hi-lo),y2=y+h-(p->points[i]-lo)*h/(hi-lo);line(c,x1,y1,x2,y2,2.2f,col);}
}
static void draw_sparkline_area(MdbDemo *d,DoodleCanvas *c,const MdbProduct *p,
                                float x,float y,float w,float h,int start,uint32_t col) {
    float lo=p->points[start],hi=lo;
    for(int i=start;i<30;i++){lo=fminf(lo,p->points[i]);hi=fmaxf(hi,p->points[i]);}
    if(hi-lo<0.01f)hi=lo+1.0f;
    DoodlePoint points[32];int n=0;
    points[n++]=(DoodlePoint){x,y+h};
    for(int i=start;i<30;i++){
        float px=x+(float)(i-start)*w/(float)(29-start);
        float py=y+h-(p->points[i]-lo)*h/(hi-lo);
        points[n++]=(DoodlePoint){px,py};
    }
    points[n++]=(DoodlePoint){x+w,y+h};
    if(doodle_canvas_fill_polygon(c,points,(uint32_t)n,color(col))!=DOODLE_OK)d->callback_error=1;
    for(int i=start+1;i<30;i++){
        float x1=x+(float)(i-start-1)*w/(float)(29-start),x2=x+(float)(i-start)*w/(float)(29-start);
        float y1=y+h-(p->points[i-1]-lo)*h/(hi-lo),y2=y+h-(p->points[i]-lo)*h/(hi-lo);
        line(c,x1,y1,x2,y2,2.7f,NAVY);
    }
}
static float product_low(const MdbProduct *p){float v=p->points[0];for(int i=1;i<30;i++)v=fminf(v,p->points[i]);return v;}
static float product_high(const MdbProduct *p){float v=p->points[0];for(int i=1;i<30;i++)v=fmaxf(v,p->points[i]);return v;}
static void product_icon(DoodleCanvas *c, int item, float x, float y) {
    static const uint32_t tile[] = { GOLD, CORAL, GOLD, MINT };
    static const uint32_t ink[] = { 0xFF6B3F23, 0xFF793821, 0xFF217153, 0xFF217153 };
    round_rect(c, x, y, 56, 56, 10, tile[item]);
    if (item == 0) {
        round_rect(c, x+13, y+20, 24, 26, 12, ink[item]);
        round_rect(c, x+28, y+10, 18, 22, 9, ink[item]);
        line(c, x+17, y+38, x+36, y+19, 2, GOLD);
    } else if (item == 1) {
        round_rect(c, x+17, y+10, 22, 36, 11, ink[item]);
        line(c, x+28, y+15, x+28, y+41, 2, CORAL);
    } else if (item == 2) {
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 2; ++col)
                circle(c, x+24+8*col, y+14+8*row, 3, 0xFF8B561D);
        line(c, x+15, y+31, x+28, y+46, 6, ink[item]);
        line(c, x+28, y+46, x+40, y+31, 6, ink[item]);
    } else {
        round_rect(c, x+9, y+19, 38, 18, 9, ink[item]);
        for (int i = 0; i < 3; ++i) circle(c, x+17+11*i, y+28, 4, MINT);
    }
}

static float quote_row_y(int item) { return 194.0f + 107.0f * item; }
static float sheet_top(float progress) { return 768.0f - 652.8f * progress; }

static void quote_price(MdbDemo *d, DoodleCanvas *c, const char *text,
                        float right, float baseline, float size) {
    bold_label(d,c,text,right-weighted_advance(d,text,size,700U),baseline,size,NAVY);
}

static void quote_change(MdbDemo *d, DoodleCanvas *c, float value,
                         float right, float y, float height, float size) {
    char text[32];
    (void)snprintf(text, sizeof(text), "%+.2f%%", value);
    float advance = weighted_advance(d,text,size,700U);
    round_rect(c, right-advance-20, y, advance+20, height, height*0.5f,
        value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
    bold_label(d,c,text,right-advance-10,y+(height+size)*0.5f-2,size,
        value >= 0 ? GREEN : RED);
}

static void draw_quotes_list(MdbDemo *d, DoodleCanvas *c) {
    rect(c, 0, 0, 432, 768, PAPER);
    round_rect(c, 24, 39, 56, 25, 9, GOLD);
    circle(c, 41, 29, 10, GREEN);
    circle(c, 63, 26, 12, GREEN);
    bold_label(d,c, "Quotes", 24, 128, 46, NAVY);
    bold_label(d,c, "Last 7 days", 24, 163, 24, NAVY);
    for (int i = 0; i < 4; ++i) {
        const MdbProduct *p = &d->products[i];
        float y = quote_row_y(i);
        float change = quote_percent(p, 23);
        char price[48];
        money(price, sizeof(price), p->points[29]);
        if (d->focused_product == i)
            round_rect(c, 12, y, 408, 94, 13, NAVY);
        round_rect(c, 14, y+2, 404, 90, 11, CARD);
        product_icon(c, i, 24, y+19);
        bold_label(d,c, p->name, 91, y+55, 22, NAVY);
        draw_sparkline(c, p, 187, y+34, 75, 32, 23, change >= 0 ? GREEN : RED);
        quote_price(d, c, price, 408, y+38, 20);
        quote_change(d, c, change, 408, y+49, 27, 16);
    }
    label(c, "Simulated data", 20, 744, 14, NAVY);
}

static void draw_quote_sheet(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    sheet_progress(d, now);
    const float p = d->sheet_progress;
    if (p <= 0) return;
    const float top = sheet_top(p);
    rect(c, 0, 0, 432, 768, ((uint32_t)lroundf(107*p)<<24U)|0x00142743U);
    for (int layer = 6; layer > 0; --layer) {
        uint32_t alpha = (uint32_t)lroundf(p*(5+layer*4));
        round_rect(c, 0, top-layer, 432, 676.8f, 24, (alpha<<24U)|0x00142743U);
    }

    const int product = d->selected_product;
    const MdbProduct *item = &d->products[product];
    const float change = quote_percent(item, 0);
    char price[48], low[48], high[48], change_text[32];
    money(price, sizeof(price), item->points[29]);
    money(low, sizeof(low), product_low(item));
    money(high, sizeof(high), product_high(item));
    (void)snprintf(change_text, sizeof(change_text), "%+.2f%%", change);

    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){0, top, 432, 768-top});
    doodle_canvas_translate(c, 0, top);
    round_rect(c, 0, 0, 432, 676.8f, 24, PAPER);
    round_rect(c, 183, 16, 66, 6, 3, 0xFFBDB7AD);
    circle(c, 396, 42, 20, 0xFFECE6DB);
    line(c, 389, 35, 403, 49, 2, NAVY);
    line(c, 403, 35, 389, 49, 2, NAVY);
    product_icon(c, product, 24, 58);
    bold_label(d,c, item->name, 96, 103, 36, NAVY);
    bold_label(d,c, price, 24, 178, 40, NAVY);
    quote_change(d, c, change, 408, 145, 33, 19);
    bold_label(d,c, "Last 30 days", 24, 226, 23, NAVY);
    draw_sparkline_area(d,c,item,22,248,388,196,0,change>=0?0xA683D5BF:0xA6F1806A);
    round_rect(c, 16, 468, 400, 80, 12, 0xFFEDE6D9);
    line(c, 150, 481, 150, 535, 1, MUTED);
    line(c, 286, 481, 286, 535, 1, MUTED);
    label(c, "Low", 28, 491, 14, NAVY);
    label(c, "High", 162, 491, 14, NAVY);
    label(c, "Change", 298, 491, 14, NAVY);
    bold_label(d,c, low, 28, 524, 19, NAVY);
    bold_label(d,c, high, 162, 524, 19, NAVY);
    bold_label(d,c, change_text, 298, 524, 19, change >= 0 ? GREEN : RED);
    doodle_canvas_restore(c);
    label(c, "Simulated data", 20, 747, 14, NAVY);
}
static void draw_quotes(MdbDemo *d,DoodleCanvas *c,uint64_t now) { draw_quotes_list(d,c); if(sheet_is_visible(d))draw_quote_sheet(d,c,now); }
static int target_at(MdbDemo *d,float x,float y,uint64_t now) {
    if(d->scene==SCENE_GALLERY){if(inside(x,y,686,12,128,48))return TARGET_GALLERY_CLIP;if(inside(x,y,826,12,108,48))return TARGET_GALLERY_PAUSE;}
    if(d->scene==SCENE_DASHBOARD){if(inside(x,y,12,398,252,68))return TARGET_DASH_PAUSE;if(inside(x,y,274,398,252,68))return TARGET_DASH_MODE;if(inside(x,y,536,398,252,68))return TARGET_DASH_RESET;}
    if(d->scene==SCENE_QUOTES){float p=d->sheet_progress;if(d->sheet_animating){sheet_progress(d,now);p=d->sheet_progress;}
        if (!inside(x,y,0,0,432,768)) return TARGET_NONE;
        if (sheet_is_visible(d)) {
            const float top = sheet_top(p);
            if (y < top) return TARGET_BACKDROP;
            if (inside(x,y,372,top+18,48,48)) return TARGET_SHEET_CLOSE;
            return TARGET_NONE;
        }
        for(int i=0;i<4;i++)if(inside(x,y,12,quote_row_y(i),408,94))return TARGET_QUOTE_0+i;}
    return TARGET_NONE;
}
static void activate_target(MdbDemo *d,int target,uint64_t now) {
    if(target==TARGET_GALLERY_CLIP)d->clip_enabled=!d->clip_enabled;
    else if(target==TARGET_GALLERY_PAUSE||target==TARGET_DASH_PAUSE){advance_clock(d,now);d->paused=!d->paused;}
    else if(target==TARGET_DASH_MODE)toggle_mode(d,now);
    else if(target==TARGET_DASH_RESET)reset_dashboard(d,now);
    else if(target>=TARGET_QUOTE_0&&target<TARGET_QUOTE_0+4){d->selected_product=target-TARGET_QUOTE_0;d->focused_product=d->selected_product;sheet_request(d,1,now);}
    else if(target==TARGET_SHEET_CLOSE||target==TARGET_BACKDROP){d->focused_product=d->selected_product;sheet_request(d,0,now);}
}
static void on_event(void *data,const BoardEvent *e) {
    MdbDemo *d=(MdbDemo*)data;if(!d||!e)return;
    if(e->type==BOARD_EVENT_RESIZE||e->type==BOARD_EVENT_SCALE_CHANGED){if(magic_context_resize(d->magic,e->data.resize.width,e->data.resize.height,e->data.resize.scale)!=MAGIC_OK){d->callback_error=1;board_app_request_quit(d->app);}return;}
    if(e->type==BOARD_EVENT_POINTER_MOVE||e->type==BOARD_EVENT_POINTER_DOWN||e->type==BOARD_EVENT_POINTER_UP){
        BoardSurfaceMetrics m={sizeof(m),BOARD_ABI_VERSION};float sw=960,sh=600;
        if(board_surface_query_metrics(board_backend_surface(d->backend),BOARD_ABI_VERSION,&m)==BOARD_OK){sw=m.logical_width;sh=m.logical_height;}
        const float dw=d->scene==SCENE_GALLERY?960.0f:(d->scene==SCENE_DASHBOARD?800.0f:432.0f);
        const float dh=d->scene==SCENE_GALLERY?600.0f:(d->scene==SCENE_DASHBOARD?480.0f:768.0f);
        const DemoViewport viewport=demo_viewport_fit(sw,sh,dw,dh);
        if (viewport.scale <= 0) { d->pressed_target = TARGET_NONE; d->pointer_valid = 0; return; }
        d->pointer_x=e->data.pointer.x;d->pointer_y=e->data.pointer.y;
        demo_viewport_to_design(&viewport,&d->pointer_x,&d->pointer_y);d->pointer_valid=1;}
    if (e->type == BOARD_EVENT_POINTER_CANCEL || e->type == BOARD_EVENT_FOCUS)
        d->pressed_target = TARGET_NONE;
    if (e->type == BOARD_EVENT_POINTER_DOWN && e->data.pointer.button == BOARD_POINTER_BUTTON_LEFT) {
        d->pressed_target = target_at(d, d->pointer_x, d->pointer_y, e->timestamp_ns);
        d->pressed_pointer = e->data.pointer.pointer_id;
    }
    if(e->type==BOARD_EVENT_POINTER_UP && e->data.pointer.pointer_id == d->pressed_pointer){int t=target_at(d,d->pointer_x,d->pointer_y,e->timestamp_ns);if(e->data.pointer.button==BOARD_POINTER_BUTTON_LEFT&&t==d->pressed_target){
        activate_target(d,t,e->timestamp_ns);
    }d->pressed_target=TARGET_NONE;}
    if(e->type==BOARD_EVENT_KEY_DOWN&&!e->data.key.repeat){int k=e->data.key.key;
        if(k==27){if(d->scene==SCENE_QUOTES&&sheet_is_visible(d)){d->focused_product=d->selected_product;sheet_request(d,0,e->timestamp_ns);}else board_app_request_quit(d->app);}
        else if(d->scene==SCENE_GALLERY&&(k=='c'||k=='C'))d->clip_enabled=!d->clip_enabled;
        else if((d->scene==SCENE_GALLERY||d->scene==SCENE_DASHBOARD)&&k==32){advance_clock(d,e->timestamp_ns);d->paused=!d->paused;}
        else if(d->scene==SCENE_DASHBOARD&&(k=='m'||k=='M'))toggle_mode(d,e->timestamp_ns);
        else if(d->scene==SCENE_DASHBOARD&&(k=='r'||k=='R')){reset_dashboard(d,e->timestamp_ns);}
        else if(d->scene==SCENE_QUOTES&&(!sheet_is_visible(d))&&(k==38||k==1073741906)){d->focused_product=(d->focused_product+3)%4;}
        else if(d->scene==SCENE_QUOTES&&(!sheet_is_visible(d))&&(k==40||k==1073741905)){d->focused_product=(d->focused_product+1)%4;}
        else if(d->scene==SCENE_QUOTES&&(k==13||k==32)&&!sheet_is_visible(d)){d->selected_product=d->focused_product;sheet_request(d,1,e->timestamp_ns);}
        else if(d->scene==SCENE_QUOTES&&k==13&&sheet_is_visible(d)){d->focused_product=d->selected_product;sheet_request(d,0,e->timestamp_ns);}
    }
}
static void advance_capture_sequence(MdbDemo *d,uint64_t now) {
    if(!d||!d->capture_sequence)return;
    if(!d->capture_sequence_started_ns){d->capture_sequence_started_ns=now;return;}
    const double elapsed=(double)(now-d->capture_sequence_started_ns)/1000000000.0;
    if(d->capture_sequence==1){
        if(d->capture_sequence_step==0&&elapsed>=5.5){activate_target(d,TARGET_DASH_PAUSE,now);d->capture_sequence_step=1;}
        else if(d->capture_sequence_step==1&&elapsed>=6.6){activate_target(d,TARGET_DASH_PAUSE,now);d->capture_sequence_step=2;}
        else if(d->capture_sequence_step==2&&elapsed>=8.8){activate_target(d,TARGET_DASH_PAUSE,now);d->capture_sequence_step=3;}
        else if(d->capture_sequence_step==3&&elapsed>=9.1){activate_target(d,TARGET_DASH_RESET,now);d->capture_sequence_step=4;}
    }else if(d->capture_sequence==2){
        if(d->capture_sequence_step==0&&elapsed>=3.0){activate_target(d,TARGET_BACKDROP,now);d->capture_sequence_step=1;}
        else if(d->capture_sequence_step==1&&elapsed>=4.2){activate_target(d,TARGET_QUOTE_0+1,now);d->capture_sequence_step=2;}
    }
}
static void on_frame(void *data,uint64_t now,double delta) {
    MdbDemo *d=(MdbDemo*)data;(void)delta;if(!d||!d->app)return;
    if (d->frame_limit) now = 1000000000ULL + (uint64_t)d->frame_index * 1000000000ULL / 30;
    advance_clock(d,now);advance_capture_sequence(d,now);
    MagicFrame *mf=NULL;DoodleCanvas *c=NULL;
    if(magic_context_begin_frame(d->magic,&mf)!=MAGIC_OK||!mf){d->callback_error=1;board_app_request_quit(d->app);return;}
    if(doodle_renderer_begin_frame(d->renderer,mf,&c)!=DOODLE_OK||!c){(void)magic_context_discard_frame(d->magic,mf);d->callback_error=1;board_app_request_quit(d->app);return;}
    BoardSurfaceMetrics m={sizeof(m),BOARD_ABI_VERSION};float sw=960,sh=600,surface_scale=1;
    if(board_surface_query_metrics(board_backend_surface(d->backend),BOARD_ABI_VERSION,&m)==BOARD_OK&&m.logical_width>0&&m.logical_height>0){sw=m.logical_width;sh=m.logical_height;surface_scale=m.scale>0?m.scale:1;}
    float design_w=d->scene==SCENE_GALLERY?960:(d->scene==SCENE_DASHBOARD?800:432);
    float design_h=d->scene==SCENE_GALLERY?600:(d->scene==SCENE_DASHBOARD?480:768);
    float fit=fminf(sw/design_w,sh/design_h);float ox=(sw-design_w*fit)*0.5f,oy=(sh-design_h*fit)*0.5f;
    doodle_canvas_clear(c,color(d->scene==SCENE_DASHBOARD?NAVY_DARK:PAPER));doodle_canvas_save(c);
    doodle_canvas_translate(c,ox*surface_scale,oy*surface_scale);doodle_canvas_scale(c,fit*surface_scale,fit*surface_scale);
    doodle_canvas_clip_rect(c,(DoodleRect){0,0,design_w,design_h});
    if(d->scene==SCENE_GALLERY)draw_gallery(d,c,now);else if(d->scene==SCENE_DASHBOARD)draw_dashboard(d,c);else draw_quotes(d,c,now);
    doodle_canvas_restore(c);
    DoodleResult draw_result = doodle_renderer_end_frame(d->renderer, c);
    if (d->callback_error || draw_result != DOODLE_OK) {
        (void)magic_context_discard_frame(d->magic, mf);
        d->callback_error = 1;
        board_app_request_quit(d->app);
        return;
    }
    if (magic_context_end_frame(d->magic, mf) != MAGIC_OK) {
        d->callback_error = 1;
        board_app_request_quit(d->app);
    }
    if (d->frame_limit && ++d->frame_index >= d->frame_limit) board_app_request_quit(d->app);
}
static const char *scene_name(int scene){return scene==SCENE_GALLERY?"Drawing Gallery":(scene==SCENE_DASHBOARD?"Embedded Dashboard":"Quotes");}
static void apply_capture_state(MdbDemo *d) {
    const char *state=getenv("MDB_CAPTURE_STATE");
    if(!state)return;
    const char *live=getenv("MDB_CAPTURE_LIVE");
    d->capture_freeze=!(live&&strcmp(live,"1")==0);
    const char *sequence=getenv("MDB_CAPTURE_SEQUENCE");
    if(sequence&&strcmp(sequence,"dashboard")==0&&d->scene==SCENE_DASHBOARD)d->capture_sequence=1;
    else if(sequence&&strcmp(sequence,"quotes")==0&&d->scene==SCENE_QUOTES)d->capture_sequence=2;
    else if(sequence){fprintf(stderr,"unsupported MDB_CAPTURE_SEQUENCE=%s for scene %d\n",sequence,d->scene);d->callback_error=1;}
    if(strcmp(state,"quotes-list")==0){d->focused_product=0;d->selected_product=-1;}
    else if(strcmp(state,"quotes-coffee-mid")==0){d->focused_product=0;d->selected_product=0;d->sheet_progress=0.75f;}
    else if(strcmp(state,"quotes-coffee-open")==0){d->focused_product=0;d->selected_product=0;d->sheet_progress=1.0f;}
    else if(strcmp(state,"quotes-cocoa-open")==0){d->focused_product=1;d->selected_product=1;d->sheet_progress=1.0f;}
    else if(strcmp(state,"dashboard-33")==0){d->seconds=33.0;}
    else if(strcmp(state,"dashboard-0")==0){d->seconds=0.0;d->paused=0;d->test_mode=0;d->mode_start=0.0;d->mode_pressure=0.0f;}
    else if(strcmp(state,"dashboard-paused")==0){d->seconds=33.0;d->paused=1;}
    else if(strcmp(state,"dashboard-reset-paused")==0){d->seconds=0.0;d->paused=1;}
    else if(strcmp(state,"gallery-0")==0){d->seconds=0.0;}
    else if(strcmp(state,"gallery-1")==0){d->seconds=1.0;}
    else if(strcmp(state,"gallery-2")==0){d->seconds=2.0;}
    else if(strcmp(state,"gallery-4")==0){d->seconds=0.0;}
    else if(strcmp(state,"gallery-clip-off")==0){d->seconds=2.0;d->clip_enabled=0;}
    else {fprintf(stderr,"unknown MDB_CAPTURE_STATE=%s\n",state);d->callback_error=1;}
}
static int verify_interactions(const MdbDemo *fixture) {
#define CHECK(condition, message) do { if(!(condition)){fprintf(stderr,"interaction verification failed: %s\n",message);return 0;} } while(0)
    const uint64_t start=1000000000ULL;
    MdbDemo quotes=*fixture;quotes.scene=SCENE_QUOTES;quotes.focused_product=0;quotes.selected_product=-1;
    CHECK(target_at(&quotes,50,220,start)==TARGET_QUOTE_0,"Coffee row hit test");
    activate_target(&quotes,TARGET_QUOTE_0,start);
    CHECK(quotes.selected_product==0&&quotes.focused_product==0,"opening a product selects and focuses it");
    sheet_progress(&quotes,start+140000000ULL);
    CHECK(fabsf(quotes.sheet_progress-0.75f)<0.001f,"Quotes opening midpoint");
    CHECK(fabsf(sheet_top(quotes.sheet_progress)-278.4f)<0.1f,"Quotes midpoint sheet top");
    CHECK((int)lroundf(107.0f*quotes.sheet_progress)==80,"Quotes midpoint backdrop opacity");
    CHECK(target_at(&quotes,100,220,start+140000000ULL)==TARGET_BACKDROP,"outside tap targets backdrop");
    CHECK(target_at(&quotes,50,220,start+140000000ULL)==TARGET_BACKDROP&&quotes.selected_product==0,"opening sheet blocks click-through to quote rows");
    CHECK(target_at(&quotes,200,420,start+140000000ULL)==TARGET_NONE&&sheet_is_visible(&quotes),"chart tap leaves the sheet open");
    sheet_progress(&quotes,start+280000000ULL);
    CHECK(fabsf(sheet_top(quotes.sheet_progress)-115.2f)<0.1f,"settled sheet top");
    CHECK(target_at(&quotes,396,sheet_top(quotes.sheet_progress)+42,start+280000000ULL)==TARGET_SHEET_CLOSE,"X control hit test");
    activate_target(&quotes,TARGET_SHEET_CLOSE,start+280000000ULL);
    CHECK(quotes.focused_product==quotes.selected_product&&quotes.sheet_target==0.0f,"X dismissal restores product focus");
    CHECK(target_at(&quotes,50,220,start+300000000ULL)==TARGET_NONE,"closing sheet still blocks click-through");
    sheet_progress(&quotes,start+500000000ULL);
    CHECK(!sheet_is_visible(&quotes)&&target_at(&quotes,50,220,start+500000000ULL)==TARGET_QUOTE_0,"dismissed sheet reveals list hit targets");

    MdbDemo escape=*fixture;escape.scene=SCENE_QUOTES;escape.selected_product=1;escape.focused_product=1;escape.sheet_progress=1.0f;
    BoardEvent key={0};key.struct_size=sizeof(key);key.abi_version=BOARD_ABI_VERSION;key.type=BOARD_EVENT_KEY_DOWN;key.timestamp_ns=start;key.data.key.key=27;
    on_event(&escape,&key);
    CHECK(escape.focused_product==1&&escape.sheet_target==0.0f,"Escape dismisses and returns focus");
    MdbDemo backdrop=*fixture;backdrop.scene=SCENE_QUOTES;backdrop.selected_product=2;backdrop.focused_product=2;backdrop.sheet_progress=1.0f;
    CHECK(target_at(&backdrop,150,80,start)==TARGET_BACKDROP,"outside tap hits exposed backdrop");
    activate_target(&backdrop,TARGET_BACKDROP,start);
    CHECK(backdrop.focused_product==2&&backdrop.sheet_target==0.0f,"backdrop dismissal returns focus");

    MdbDemo reversed=*fixture;reversed.scene=SCENE_QUOTES;reversed.focused_product=2;reversed.selected_product=-1;
    sheet_request(&reversed,1,start);sheet_progress(&reversed,start+140000000ULL);
    sheet_request(&reversed,0,start+140000000ULL);sheet_progress(&reversed,start+222500000ULL);
    CHECK(fabsf(reversed.sheet_progress-0.5625f)<0.002f,"closing midpoint before reversal");
    sheet_request(&reversed,1,start+222500000ULL);sheet_progress(&reversed,start+283750000ULL);
    CHECK(reversed.sheet_progress>0.56f&&reversed.sheet_progress<1.0f&&reversed.sheet_target==1.0f,"mid-animation reversal continues from current progress");

    DemoViewport quotes_view=demo_viewport_fit(1000,768,432,768);
    float qx=50.0f*quotes_view.scale+quotes_view.offset_x,qy=220.0f*quotes_view.scale+quotes_view.offset_y;
    demo_viewport_to_design(&quotes_view,&qx,&qy);
    CHECK(fabsf(qx-50.0f)<0.001f&&fabsf(qy-220.0f)<0.001f&&target_at(&quotes,qx,qy,start+500000000ULL)==TARGET_QUOTE_0,"Quotes resize round-trip preserves hit geometry");

    MdbDemo dashboard={0};dashboard.scene=SCENE_DASHBOARD;
    CHECK(fabsf(pressure_at(&dashboard,4.65)-9.2f)<0.001f&&pressure_tenths(pressure_at(&dashboard,4.65))/4>20,"Dashboard enters red band");
    CHECK(fabsf(pressure_at(&dashboard,6.65)-5.4f)<0.001f&&pressure_at(&dashboard,6.65)<pressure_at(&dashboard,4.65),"Dashboard red-band value falls");
    const float normal=pressure_at(&dashboard,4.65f);
    dashboard.seconds=4.65;dashboard.last_timestamp_ns=start;
    toggle_mode(&dashboard,start);
    CHECK(dashboard.test_mode&&fabsf(pressure_at(&dashboard,dashboard.seconds)-normal)<0.001f,"Mode toggle preserves current pressure");
    DemoViewport dash_view=demo_viewport_fit(1000,600,800,480);
    float dx=138.0f*dash_view.scale+dash_view.offset_x,dy=432.0f*dash_view.scale+dash_view.offset_y;
    demo_viewport_to_design(&dash_view,&dx,&dy);
    CHECK(target_at(&dashboard,dx,dy,start)==TARGET_DASH_PAUSE,"Dashboard resized button hit geometry");
    MdbDemo history={0};history.scene=SCENE_DASHBOARD;advance_clock(&history,start);advance_clock(&history,31000000000ULL);
    CHECK(fabs(history.seconds-30.0)<0.001,"Dashboard clock advances to history window");
    float saved_history[HISTORY_SAMPLES];memcpy(saved_history,history.history,sizeof(saved_history));
    history.paused=1;advance_clock(&history,32000000000ULL);
    CHECK(fabs(history.seconds-30.0)<0.001&&memcmp(saved_history,history.history,sizeof(saved_history))==0,"pause stops dashboard clock and history");
    activate_target(&history,TARGET_DASH_PAUSE,32000000000ULL);advance_clock(&history,32500000000ULL);
    CHECK(!history.paused&&fabs(history.seconds-30.5)<0.001,"resume continues dashboard time");

    MdbDemo gallery={0};gallery.scene=SCENE_GALLERY;gallery.clip_enabled=1;gallery.seconds=1.75;gallery.last_timestamp_ns=start;
    const int clip_on=target_at(&gallery,700,20,start),pause_on=target_at(&gallery,850,20,start);
    gallery.clip_enabled=0;
    CHECK(clip_on==TARGET_GALLERY_CLIP&&pause_on==TARGET_GALLERY_PAUSE&&target_at(&gallery,700,20,start)==clip_on&&target_at(&gallery,850,20,start)==pause_on,"clip-off leaves Gallery controls in place");
    gallery.clip_enabled=1;activate_target(&gallery,TARGET_GALLERY_PAUSE,start);
    CHECK(gallery.paused&&fabs(gallery.seconds-1.75)<0.001,"Gallery pause freezes current phase");
    advance_clock(&gallery,start+4000000000ULL);
    CHECK(fabs(gallery.seconds-1.75)<0.001,"Gallery remains frozen while paused");
    activate_target(&gallery,TARGET_GALLERY_PAUSE,start+4000000000ULL);advance_clock(&gallery,start+4500000000ULL);
    CHECK(!gallery.paused&&fabs(gallery.seconds-2.25)<0.001,"Gallery resumes from frozen phase");
    CHECK(fabsf(gallery_radius(2.0)-0.5f)<0.001f&&fabsf(gallery_radius(4.0))<0.001f&&fabsf(gallery_radius(0.0))<0.001f,"Gallery circle and square cycle geometry");
#undef CHECK
    return 1;
}
int main(int argc,char **argv) {
    if(argc==2&&strcmp(argv[1],"--verify-fixture")==0){
        MdbDemo sample={0}; const char *file="examples/mdb-m4.5/demos/assets/quotes-fixture.txt";
        if(!load_quotes(&sample,file)){fprintf(stderr,"quote fixture rejected\n");return 1;}
        const float expected[5]={0,4,6.4f,8,12};
        for(int i=0;i<5;i++){sample.test_mode=1;float got=pressure_at(&sample,0.65+2.0*i);int lit=pressure_tenths(got)/4;int want=(int)(expected[i]*2.5f);
            if(fabsf(got-expected[i])>0.001f||lit!=want){fprintf(stderr,"dashboard target %d mismatch %.2f/%d\n",i,got,lit);return 1;}}
        if (pressure_tenths(6.36f) != 64 || pressure_tenths(6.36f)/4 != 16) return 1;
        const float finals[4]={1248.0f,542.3f,87.4f,136.8f};
        for(int i=0;i<4;i++)if(fabsf(sample.products[i].points[29]-finals[i])>0.01f)return 1;
        if(!verify_interactions(&sample))return 1;
        puts("fixture: quote values; dashboard steps, history, mode and hit testing; Quotes dismissal/reversal; Gallery pause/clip/morph passed");return 0;
    }
    if(argc<2||argc>3){fprintf(stderr,"usage: %s gallery|dashboard|quotes [assets-directory]\n       %s --verify-fixture\n",argv[0],argv[0]);return 2;}
    MdbDemo d={0};const char *assets=argc==3?argv[2]:"examples/mdb-m4.5/demos/assets";
    char png_path[1024],font_path[1024],bold_path[1024],fixture_path[1024],title[96];uint8_t *png=NULL;uint64_t png_size=0;int code=1;
    if(strcmp(argv[1],"gallery")==0)d.scene=SCENE_GALLERY;else if(strcmp(argv[1],"dashboard")==0)d.scene=SCENE_DASHBOARD;else if(strcmp(argv[1],"quotes")==0)d.scene=SCENE_QUOTES;else{fprintf(stderr,"unknown demo: %s\n",argv[1]);return 2;}
    d.clip_enabled=1;d.selected_product=-1;d.focused_product=0;
    const char *limit = getenv("MDB_FRAME_LIMIT");
    if (limit) {
        char *end = NULL;
        long count = strtol(limit, &end, 10);
        if (*end || count < 1 || count > 1000000) return 2;
        d.frame_limit = (int)count;
    }
    apply_capture_state(&d);
    if (d.callback_error) return 2;
    (void)snprintf(png_path,sizeof(png_path),"%s/pixel-landscape.png",assets);(void)snprintf(font_path,sizeof(font_path),"%s/Roboto-Regular.ttf",assets);(void)snprintf(bold_path,sizeof(bold_path),"%s/Roboto-Bold.ttf",assets);(void)snprintf(fixture_path,sizeof(fixture_path),"%s/quotes-fixture.txt",assets);
    if(!read_file(png_path,&png,&png_size)){fprintf(stderr,"cannot read %s\n",png_path);goto done;}
    if(!load_quotes(&d,fixture_path)){fprintf(stderr,"cannot load 4x30 quote fixture: %s\n",fixture_path);goto done;}
    if(!register_roboto(font_path,bold_path)){fprintf(stderr,"Roboto font registration failed\n");goto done;}
    BoardBackendConfig bc={sizeof(bc),BOARD_ABI_VERSION,BOARD_BACKEND_SDL2,"MDB demo C",(uint32_t)(d.scene==SCENE_GALLERY?960:(d.scene==SCENE_DASHBOARD?800:432)),(uint32_t)(d.scene==SCENE_GALLERY?600:(d.scene==SCENE_DASHBOARD?480:768)),1.0f,1U,BOARD_HOST_MODE_FULLSCREEN_OWNED};
    MagicConfig mc={sizeof(mc),MAGIC_ABI_VERSION,MAGIC_BACKEND_CPU,1U};DoodleRendererConfig dc={sizeof(dc),DOODLE_ABI_VERSION,0};
    if(board_backend_create(&bc,&d.backend)!=BOARD_OK||magic_context_create(board_backend_surface(d.backend),&mc,&d.magic)!=MAGIC_OK||doodle_renderer_create(doodle_skia_provider(),d.magic,&dc,&d.renderer)!=DOODLE_OK||doodle_image_create_png(d.renderer,png,png_size,&d.image)!=DOODLE_OK){fprintf(stderr,"MDB setup failed\n");goto done;}
    if((doodle_renderer_capabilities(d.renderer)&(DOODLE_RENDERER_CAP_WEIGHTED_TEXT|DOODLE_RENDERER_CAP_FILL_POLYGON))!=(DOODLE_RENDERER_CAP_WEIGHTED_TEXT|DOODLE_RENDERER_CAP_FILL_POLYGON)){fprintf(stderr,"Skia provider lacks M4.5 refinement capabilities\n");goto done;}
    free(png);png=NULL;
    BoardAppCallbacks callbacks={0};callbacks.struct_size=sizeof(callbacks);callbacks.abi_version=BOARD_ABI_VERSION;callbacks.on_event=on_event;callbacks.on_frame=on_frame;
    BoardAppConfig ac={0};ac.struct_size=sizeof(ac);ac.abi_version=BOARD_ABI_VERSION;ac.backend=d.backend;ac.callbacks=callbacks;ac.user_data=&d;
    if(board_app_create(&ac,&d.app)!=BOARD_OK||board_app_start(d.app)!=BOARD_OK){fprintf(stderr,"Board app start failed\n");goto done;}
    (void)snprintf(title,sizeof(title),"MDB %s · C",scene_name(d.scene));printf("%s — Esc exits\n",title);
    if(board_app_run(d.app)!=BOARD_OK||d.callback_error){fprintf(stderr,"MDB render failed\n");goto done;}code=0;
done:
    if(d.app)board_app_destroy(d.app);if(d.image)doodle_image_release(d.image);if(d.renderer)doodle_renderer_destroy(d.renderer);if(d.magic)magic_context_destroy(d.magic);if(d.backend)board_backend_destroy(d.backend);free(png);return code;
}
