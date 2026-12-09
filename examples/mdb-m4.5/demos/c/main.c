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
    int scene; int callback_error; int clip_enabled; int paused; int test_mode;
    int pressed_target; uint32_t pressed_pointer; int focused_product; int selected_product;
    float pointer_x, pointer_y; int pointer_valid;
    double seconds; uint64_t last_timestamp_ns;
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
static int inside(float x,float y,float left,float top,float w,float h) {
    return x>=left && y>=top && x<=left+w && y<=top+h;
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
static void register_roboto(const char *path) {
#ifdef __APPLE__
    CFURLRef url=CFURLCreateFromFileSystemRepresentation(kCFAllocatorDefault,(const UInt8*)path,
                                                         (CFIndex)strlen(path),false);
    if(url) { CFErrorRef error=NULL; (void)CTFontManagerRegisterFontsForURL(url,kCTFontManagerScopeProcess,&error);
        if(error) CFRelease(error); CFRelease(url); }
#else
    (void)path;
#endif
}
static void sample_pressure(MdbDemo *d);

static void advance_clock(MdbDemo *d,uint64_t now) {
    if(d->last_timestamp_ns && now>=d->last_timestamp_ns && !d->paused)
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
    label(c,"Magic Doodle Board",28,42,27,NAVY);label(c,"C  ·  SDL2 / CPU",520,42,12,NAVY); label(c,"Drawing Gallery",31,111,17,NAVY);
    round_rect(c,682,28,122,52,18,d->clip_enabled?NAVY:MUTED);
    label(c,d->clip_enabled?"Clip: On":"Clip: Off",700,60,15,WHITE);
    round_rect(c,818,28,116,52,18,d->paused?GOLD:CORAL);
    label(c,d->paused?"Resume":"Pause",840,60,15,NAVY);
    round_rect(c,36,138,888,352,24,NAVY);
    if(d->clip_enabled){doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){36,138,888,352});}
    label(c,"Magic",72,235,66,WHITE); label(c,"Doodle",72,303,66,GOLD); label(c,"Board",72,371,66,WHITE);
    round_rect(c,75,391,243,15,7,CORAL); round_rect(c,75,419,190,10,5,MINT);
    /* Rays deliberately cross the artboard edge so the Clip control has visible work to do. */
    for(int i=0;i<12;i++){float a=(float)i*30.0f+phase*90.0f;float r=a*0.01745329252f;
        line(c,520+cosf(r)*96,310+sinf(r)*96,520+cosf(r)*290,310+sinf(r)*290,2.0f,0xB3E3EBF4);}
    doodle_canvas_save(c); doodle_canvas_translate(c,520,310); doodle_canvas_rotate(c,phase*90.0f);
    round_rect(c,-104,-104,208,208,radius*208.0f,0xCCD5BF76);
    round_rect(c,-88,-88,176,176,radius*176.0f,GOLD);
    doodle_canvas_restore(c);
    circle(c,520,310,10,MINT); round_rect(c,365,174,54,54,27,CORAL); round_rect(c,640,384,43,43,21,MINT);
    if(d->image && doodle_canvas_draw_image(c,d->image,(DoodleRect){757,174,124,124},DOODLE_IMAGE_SAMPLING_NEAREST)!=DOODLE_OK)
        d->callback_error=1;
    label(c,"Square  /  rounded square  /  circle",680,324,14,PALE);
    label(c,"4 second morph  ·  one turn per cycle",680,348,12,PALE);
    if(d->clip_enabled) doodle_canvas_restore(c);
    /* Controls stay above uncropped artwork when the clip is turned off. */
    label(c,"Magic Doodle Board",28,42,27,NAVY);label(c,"C  ·  SDL2 / CPU",520,42,12,NAVY);label(c,"Drawing Gallery",31,111,17,NAVY);
    round_rect(c,682,28,122,52,18,d->clip_enabled?NAVY:MUTED);label(c,d->clip_enabled?"Clip: On":"Clip: Off",700,60,15,WHITE);
    round_rect(c,818,28,116,52,18,d->paused?GOLD:CORAL);label(c,d->paused?"Resume":"Pause",840,60,15,NAVY);
    round_rect(c,36,510,284,64,16,CARD); round_rect(c,338,510,284,64,16,CARD); round_rect(c,640,510,284,64,16,CARD);
    label(c,"Shapes",56,535,15,NAVY); round_rect(c,58,544,35,20,5,CORAL); circle(c,120,554,12,GOLD); round_rect(c,151,542,30,24,3,MINT);
    label(c,"Clipping",358,535,15,NAVY); circle(c,390,556,14,MINT); line(c,424,544,452,568,4,NAVY); line(c,452,544,424,568,4,NAVY);
    label(c,"Nearest PNG",660,535,15,NAVY);
    if(d->image && doodle_canvas_draw_image(c,d->image,(DoodleRect){824,515,54,54},DOODLE_IMAGE_SAMPLING_NEAREST)!=DOODLE_OK)
        d->callback_error=1;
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
        (void)snprintf(text,sizeof(text),"%d",k*2);label(c,text,cx+cosf(a)*116-7,cy+sinf(a)*116+6,15,WHITE);}
    char v[24];(void)snprintf(v,sizeof(v),"%d.%d",tenths/10,tenths%10);
    centered(d,c,v,cx,251,76,MINT); centered(d,c,"bar",cx,284,28,WHITE);
}
static void draw_dashboard(MdbDemo *d,DoodleCanvas *c) {
    static const float temps[7]={22,24,26,29,27,25,23}; static const float loads[7]={18,34,48,62,55,30,22};
    const float value=pressure_at(d,d->seconds); char reading[32];
    rect(c,0,0,800,480,NAVY_DARK); centered(d,c,"Embedded Dashboard",400,38,36,WHITE);
    rect(c,0,50,800,3,CORAL);
    round_rect(c,454,70,322,72,18,0xFF1B3555); label(c,"Temperature",474,98,15,WHITE);
    (void)snprintf(reading,sizeof(reading),"%.0f °C",slow_value(d->seconds,temps,7));label(c,reading,645,114,24,GOLD);
    round_rect(c,454,153,322,72,18,0xFF1B3555); label(c,"Load",474,181,15,WHITE);
    (void)snprintf(reading,sizeof(reading),"%.0f %%",slow_value(d->seconds,loads,7));label(c,reading,645,197,24,MINT);
    round_rect(c,454,236,322,169,18,0xFF1B3555); label(c,"Last 30 s",472,261,14,WHITE);
    doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){474,271,282,116});
    for(int i=0;i<=6;i++){float y=280+(float)i*16;line(c,476,y,754,y,1,0x334F7294);}
    const uint64_t last = d->last_sample;
    const uint64_t first = last >= HISTORY_SAMPLES-1 ? last-(HISTORY_SAMPLES-1) : 0;
    for (uint64_t tick=first+1; tick<=last; ++tick) {
        const float x1 = 476+(float)(tick-1-first)*278.0f/60.0f;
        const float x2 = 476+(float)(tick-first)*278.0f/60.0f;
        const float y1 = 383-d->history[(tick-1)%HISTORY_SAMPLES]*8.2f;
        const float y2 = 383-d->history[tick%HISTORY_SAMPLES]*8.2f;
        line(c,x1,y1,x2,y2,2,MINT);
    }
    doodle_canvas_restore(c);
    line(c,474,386,758,386,2,PALE);line(c,474,278,474,386,2,PALE);
    draw_gauge(d,c,value);
    round_rect(c,18,412,244,56,14,CORAL); round_rect(c,278,412,244,56,14,GOLD); round_rect(c,538,412,244,56,14,MINT);
    centered(d,c,d->paused?"Resume":"Pause",140,449,19,WHITE);
    centered(d,c,d->test_mode?"Mode: Test":"Mode: Normal",400,449,17,NAVY);
    centered(d,c,"Reset",660,449,19,NAVY);
}
static void draw_sparkline(DoodleCanvas *c,const MdbProduct *p,float x,float y,float w,float h,int start,uint32_t col) {
    float lo=p->points[start],hi=lo; for(int i=start;i<30;i++){lo=fminf(lo,p->points[i]);hi=fmaxf(hi,p->points[i]);}
    if(hi-lo<0.01f) hi=lo+1.0f;
    for(int i=start+1;i<30;i++){float x1=x+(float)(i-start-1)*w/(float)(29-start),x2=x+(float)(i-start)*w/(float)(29-start);
        float y1=y+h-(p->points[i-1]-lo)*h/(hi-lo),y2=y+h-(p->points[i]-lo)*h/(hi-lo);line(c,x1,y1,x2,y2,2.2f,col);}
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

static float quote_advance(MdbDemo *d, const char *text, float size) {
    DoodleTextLayout *layout = NULL;
    DoodleTextMetrics metrics = { sizeof(metrics), DOODLE_ABI_VERSION };
    DoodleResult status = doodle_text_layout_create(d->renderer, text,
        (DoodleTextStyle){ color(NAVY), size, "Roboto" }, &layout);
    if (status == DOODLE_OK) {
        status = doodle_text_layout_query_metrics(layout, DOODLE_ABI_VERSION, &metrics);
        doodle_text_layout_release(layout);
    }
    if (status != DOODLE_OK) d->callback_error = 1;
    return metrics.advance;
}

static void quote_price(MdbDemo *d, DoodleCanvas *c, const char *text,
                        float right, float baseline, float size) {
    label(c, text, right - quote_advance(d, text, size), baseline, size, NAVY);
}

static void quote_change(MdbDemo *d, DoodleCanvas *c, float value,
                         float right, float y, float height, float size) {
    char text[32];
    (void)snprintf(text, sizeof(text), "%+.2f%%", value);
    float advance = quote_advance(d, text, size);
    round_rect(c, right-advance-20, y, advance+20, height, height*0.5f,
        value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
    label(c, text, right-advance-10, y+(height+size)*0.5f-2, size,
        value >= 0 ? GREEN : RED);
}

static void draw_quotes_list(MdbDemo *d, DoodleCanvas *c) {
    rect(c, 0, 0, 432, 768, PAPER);
    round_rect(c, 24, 39, 56, 25, 9, GOLD);
    circle(c, 41, 29, 10, GREEN);
    circle(c, 63, 26, 12, GREEN);
    label(c, "Quotes", 24, 128, 46, NAVY);
    label(c, "Last 7 days", 24, 163, 24, NAVY);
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
        label(c, p->name, 91, y+55, 22, NAVY);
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
    label(c, item->name, 96, 103, 36, NAVY);
    label(c, price, 24, 178, 40, NAVY);
    quote_change(d, c, change, 408, 145, 33, 19);
    label(c, "Last 30 days", 24, 226, 23, NAVY);
    draw_sparkline(c, item, 22, 248, 388, 196, 0, NAVY);
    round_rect(c, 16, 468, 400, 80, 12, 0xFFEDE6D9);
    line(c, 150, 481, 150, 535, 1, MUTED);
    line(c, 286, 481, 286, 535, 1, MUTED);
    label(c, "Low", 28, 491, 14, NAVY);
    label(c, "High", 162, 491, 14, NAVY);
    label(c, "Change", 298, 491, 14, NAVY);
    label(c, low, 28, 524, 19, NAVY);
    label(c, high, 162, 524, 19, NAVY);
    label(c, change_text, 298, 524, 19, change >= 0 ? GREEN : RED);
    label(c, "Simulated data", 20, 625, 14, NAVY);
    doodle_canvas_restore(c);
}
static void draw_quotes(MdbDemo *d,DoodleCanvas *c,uint64_t now) { draw_quotes_list(d,c); if(sheet_is_visible(d))draw_quote_sheet(d,c,now); }
static int target_at(MdbDemo *d,float x,float y,uint64_t now) {
    if(d->scene==SCENE_GALLERY){if(inside(x,y,682,28,122,52))return TARGET_GALLERY_CLIP;if(inside(x,y,818,28,116,52))return TARGET_GALLERY_PAUSE;}
    if(d->scene==SCENE_DASHBOARD){if(inside(x,y,18,412,244,56))return TARGET_DASH_PAUSE;if(inside(x,y,278,412,244,56))return TARGET_DASH_MODE;if(inside(x,y,538,412,244,56))return TARGET_DASH_RESET;}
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
static void on_event(void *data,const BoardEvent *e) {
    MdbDemo *d=(MdbDemo*)data;if(!d||!e)return;
    if(e->type==BOARD_EVENT_RESIZE||e->type==BOARD_EVENT_SCALE_CHANGED){if(magic_context_resize(d->magic,e->data.resize.width,e->data.resize.height,e->data.resize.scale)!=MAGIC_OK){d->callback_error=1;board_app_request_quit(d->app);}return;}
    if(e->type==BOARD_EVENT_POINTER_MOVE||e->type==BOARD_EVENT_POINTER_DOWN||e->type==BOARD_EVENT_POINTER_UP){
        BoardSurfaceMetrics m={sizeof(m),BOARD_ABI_VERSION};float sw=960,sh=600;
        if(board_surface_query_metrics(board_backend_surface(d->backend),BOARD_ABI_VERSION,&m)==BOARD_OK){sw=m.logical_width;sh=m.logical_height;}
        const float dw=d->scene==SCENE_GALLERY?960.0f:(d->scene==SCENE_DASHBOARD?800.0f:432.0f);
        const float dh=d->scene==SCENE_GALLERY?600.0f:(d->scene==SCENE_DASHBOARD?480.0f:768.0f);
        const float fit=fminf(sw/dw,sh/dh),ox=(sw-dw*fit)*0.5f,oy=(sh-dh*fit)*0.5f;
        if (fit <= 0) { d->pressed_target = TARGET_NONE; d->pointer_valid = 0; return; }
        d->pointer_x=(e->data.pointer.x-ox)/fit;d->pointer_y=(e->data.pointer.y-oy)/fit;d->pointer_valid=1;}
    if (e->type == BOARD_EVENT_POINTER_CANCEL || e->type == BOARD_EVENT_FOCUS)
        d->pressed_target = TARGET_NONE;
    if (e->type == BOARD_EVENT_POINTER_DOWN && e->data.pointer.button == BOARD_POINTER_BUTTON_LEFT) {
        d->pressed_target = target_at(d, d->pointer_x, d->pointer_y, e->timestamp_ns);
        d->pressed_pointer = e->data.pointer.pointer_id;
    }
    if(e->type==BOARD_EVENT_POINTER_UP && e->data.pointer.pointer_id == d->pressed_pointer){int t=target_at(d,d->pointer_x,d->pointer_y,e->timestamp_ns);if(e->data.pointer.button==BOARD_POINTER_BUTTON_LEFT&&t==d->pressed_target){
        if(t==TARGET_GALLERY_CLIP)d->clip_enabled=!d->clip_enabled;
        else if(t==TARGET_GALLERY_PAUSE||t==TARGET_DASH_PAUSE){advance_clock(d,e->timestamp_ns);d->paused=!d->paused;}
        else if(t==TARGET_DASH_MODE){toggle_mode(d,e->timestamp_ns);}
        else if(t==TARGET_DASH_RESET){reset_dashboard(d,e->timestamp_ns);}
        else if(t>=TARGET_QUOTE_0&&t<TARGET_QUOTE_0+4){d->selected_product=t-TARGET_QUOTE_0;d->focused_product=d->selected_product;sheet_request(d,1,e->timestamp_ns);}
        else if(t==TARGET_SHEET_CLOSE||t==TARGET_BACKDROP){d->focused_product=d->selected_product;sheet_request(d,0,e->timestamp_ns);}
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
static void on_frame(void *data,uint64_t now,double delta) {
    MdbDemo *d=(MdbDemo*)data;(void)delta;if(!d||!d->app)return;advance_clock(d,now);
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
}
static const char *scene_name(int scene){return scene==SCENE_GALLERY?"Drawing Gallery":(scene==SCENE_DASHBOARD?"Embedded Dashboard":"Quotes");}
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
        puts("fixture: 4 products × 30 points; dashboard test steps 0/10/16/20/30 passed");return 0;
    }
    if(argc<2||argc>3){fprintf(stderr,"usage: %s gallery|dashboard|quotes [assets-directory]\n       %s --verify-fixture\n",argv[0],argv[0]);return 2;}
    MdbDemo d={0};const char *assets=argc==3?argv[2]:"examples/mdb-m4.5/demos/assets";
    char png_path[1024],font_path[1024],fixture_path[1024],title[96];uint8_t *png=NULL;uint64_t png_size=0;int code=1;
    if(strcmp(argv[1],"gallery")==0)d.scene=SCENE_GALLERY;else if(strcmp(argv[1],"dashboard")==0)d.scene=SCENE_DASHBOARD;else if(strcmp(argv[1],"quotes")==0)d.scene=SCENE_QUOTES;else{fprintf(stderr,"unknown demo: %s\n",argv[1]);return 2;}
    d.clip_enabled=1;d.selected_product=-1;d.focused_product=0;
    (void)snprintf(png_path,sizeof(png_path),"%s/alpha-gradient.png",assets);(void)snprintf(font_path,sizeof(font_path),"%s/Roboto-Regular.ttf",assets);(void)snprintf(fixture_path,sizeof(fixture_path),"%s/quotes-fixture.txt",assets);
    if(!read_file(png_path,&png,&png_size)){fprintf(stderr,"cannot read %s\n",png_path);goto done;}
    if(!load_quotes(&d,fixture_path)){fprintf(stderr,"cannot load 4x30 quote fixture: %s\n",fixture_path);goto done;}
    register_roboto(font_path);
    BoardBackendConfig bc={sizeof(bc),BOARD_ABI_VERSION,BOARD_BACKEND_SDL2,"MDB demo C",(uint32_t)(d.scene==SCENE_GALLERY?960:(d.scene==SCENE_DASHBOARD?800:432)),(uint32_t)(d.scene==SCENE_GALLERY?600:(d.scene==SCENE_DASHBOARD?480:768)),1.0f,1U,BOARD_HOST_MODE_FULLSCREEN_OWNED};
    MagicConfig mc={sizeof(mc),MAGIC_ABI_VERSION,MAGIC_BACKEND_CPU,1U};DoodleRendererConfig dc={sizeof(dc),DOODLE_ABI_VERSION,0};
    if(board_backend_create(&bc,&d.backend)!=BOARD_OK||magic_context_create(board_backend_surface(d.backend),&mc,&d.magic)!=MAGIC_OK||doodle_renderer_create(doodle_skia_provider(),d.magic,&dc,&d.renderer)!=DOODLE_OK||doodle_image_create_png(d.renderer,png,png_size,&d.image)!=DOODLE_OK){fprintf(stderr,"MDB setup failed\n");goto done;}
    free(png);png=NULL;
    BoardAppCallbacks callbacks={0};callbacks.struct_size=sizeof(callbacks);callbacks.abi_version=BOARD_ABI_VERSION;callbacks.on_event=on_event;callbacks.on_frame=on_frame;
    BoardAppConfig ac={0};ac.struct_size=sizeof(ac);ac.abi_version=BOARD_ABI_VERSION;ac.backend=d.backend;ac.callbacks=callbacks;ac.user_data=&d;
    if(board_app_create(&ac,&d.app)!=BOARD_OK||board_app_start(d.app)!=BOARD_OK){fprintf(stderr,"Board app start failed\n");goto done;}
    (void)snprintf(title,sizeof(title),"MDB %s · C",scene_name(d.scene));printf("%s — Esc exits\n",title);
    if(board_app_run(d.app)!=BOARD_OK||d.callback_error){fprintf(stderr,"MDB render failed\n");goto done;}code=0;
done:
    if(d.app)board_app_destroy(d.app);if(d.image)doodle_image_release(d.image);if(d.renderer)doodle_renderer_destroy(d.renderer);if(d.magic)magic_context_destroy(d.magic);if(d.backend)board_backend_destroy(d.backend);free(png);return code;
}
