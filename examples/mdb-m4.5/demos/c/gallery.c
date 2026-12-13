/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { GALLERY_TARGET_CLIP=1, GALLERY_TARGET_PAUSE=2 };

static float gallery_radius(double t) {
    const float phase=(float)fmod(t,4.0); float x;
    if(phase<1.0f) x=0.22f*demo_ease(phase);
    else if(phase<2.0f) x=0.22f+0.28f*demo_ease(phase-1.0f);
    else if(phase<3.0f) x=0.50f-0.28f*demo_ease(phase-2.0f);
    else x=0.22f*(1.0f-demo_ease(phase-3.0f));
    return x;
}

void gallery_draw(MdbDemo *d,DoodleCanvas *c,uint64_t now) {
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
    if(doodle_canvas_fill_polygon(c,triangle,3,demo_color(CORAL))!=DOODLE_OK)d->callback_error=1;
    circle(c,393,346,18,MINT);
    doodle_canvas_save(c);doodle_canvas_translate(c,560,228);doodle_canvas_rotate(c,-24);
    round_rect(c,-61,-61,122,122,0,0xDDF1806A);doodle_canvas_restore(c);
    doodle_canvas_draw_round_rect(c,(DoodleRect){398,166,148,148},20,
        (DoodlePaint){demo_color(WHITE),8.0f,DOODLE_PAINT_STROKE});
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
    DoodlePoint tiny[3]={{177,560},{205,506},{233,560}};(void)doodle_canvas_fill_polygon(c,tiny,3,demo_color(MINT));
    bold_label(d,c,"Clipping",354,487,18,NAVY);
    doodle_canvas_save(c);doodle_canvas_clip_rect(c,(DoodleRect){359,503,232,63});
    for(int i=-4;i<12;i++)line(c,360+i*22,566,404+i*22,503,7,MINT);
    doodle_canvas_restore(c);
    bold_label(d,c,"Image",648,487,18,NAVY);
    if(d->image && doodle_canvas_draw_image(c,d->image,(DoodleRect){741,488,84,84},DOODLE_IMAGE_SAMPLING_NEAREST)!=DOODLE_OK)d->callback_error=1;
}
int gallery_target_at(float x,float y){if(demo_inside(x,y,686,12,128,48))return GALLERY_TARGET_CLIP;if(demo_inside(x,y,826,12,108,48))return GALLERY_TARGET_PAUSE;return TARGET_NONE;}
void gallery_activate(MdbDemo *d,int target,uint64_t now){if(target==GALLERY_TARGET_CLIP)d->clip_enabled=!d->clip_enabled;else if(target==GALLERY_TARGET_PAUSE){demo_advance_clock(d,now);d->paused=!d->paused;}}
int gallery_key_down(MdbDemo *d,int key,uint64_t now){if(key=='c'||key=='C'){d->clip_enabled=!d->clip_enabled;return 1;}if(key==32){demo_advance_clock(d,now);d->paused=!d->paused;return 1;}return 0;}
int gallery_apply_capture_state(MdbDemo *d,const char *state){if(!strncmp(state,"gallery-",8)){if(!strcmp(state,"gallery-0")||!strcmp(state,"gallery-4"))d->seconds=0;else if(!strcmp(state,"gallery-1"))d->seconds=1;else if(!strcmp(state,"gallery-2"))d->seconds=2;else if(!strcmp(state,"gallery-clip-off")){d->seconds=2;d->clip_enabled=0;}else return 0;return 1;}return 0;}
int gallery_verify(void) {
#define CHECK(condition, message) do { if (!(condition)) { fprintf(stderr, "interaction verification failed: %s\n", message); return 0; } } while (0)
    const uint64_t start = 1000000000ULL;
    MdbDemo gallery = {0};
    gallery.scene = SCENE_GALLERY;
    gallery.clip_enabled = 1;
    gallery.seconds = 1.75;
    gallery.last_timestamp_ns = start;
    const int clip_on = gallery_target_at(700, 20);
    const int pause_on = gallery_target_at(850, 20);
    gallery.clip_enabled = 0;
    CHECK(clip_on == GALLERY_TARGET_CLIP && pause_on == GALLERY_TARGET_PAUSE &&
          gallery_target_at(700, 20) == clip_on && gallery_target_at(850, 20) == pause_on,
          "clip-off leaves Gallery controls in place");
    gallery.clip_enabled = 1;
    gallery_activate(&gallery, GALLERY_TARGET_PAUSE, start);
    CHECK(gallery.paused && fabs(gallery.seconds - 1.75) < 0.001,
          "Gallery pause freezes current phase");
    demo_advance_clock(&gallery, start + 4000000000ULL);
    CHECK(fabs(gallery.seconds - 1.75) < 0.001, "Gallery remains frozen while paused");
    gallery_activate(&gallery, GALLERY_TARGET_PAUSE, start + 4000000000ULL);
    demo_advance_clock(&gallery, start + 4500000000ULL);
    CHECK(!gallery.paused && fabs(gallery.seconds - 2.25) < 0.001,
          "Gallery resumes from frozen phase");
    CHECK(fabsf(gallery_radius(2.0) - 0.5f) < 0.001f &&
          fabsf(gallery_radius(4.0)) < 0.001f && fabsf(gallery_radius(0.0)) < 0.001f,
          "Gallery circle and square cycle geometry");
#undef CHECK
    return 1;
}
