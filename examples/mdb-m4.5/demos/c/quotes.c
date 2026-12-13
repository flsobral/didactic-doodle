/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { QUOTE_TARGET_BASE=20,QUOTE_TARGET_CLOSE=30,QUOTE_TARGET_BACKDROP=31 };

static void quotes_sheet_progress(MdbDemo *d,uint64_t now) {
    if(!d->sheet_animating) return;
    if(now<=d->sheet_started_ns) return;
    const float p=fminf(1.0f,(float)(now-d->sheet_started_ns)/(float)d->sheet_duration_ns);
    const float eased=d->sheet_target>d->sheet_from?1.0f-(1.0f-p)*(1.0f-p):p*p;
    d->sheet_progress=d->sheet_from+(d->sheet_target-d->sheet_from)*eased;
    if(p>=1.0f){d->sheet_progress=d->sheet_target;d->sheet_animating=0;}
}

static void quotes_sheet_request(MdbDemo *d,int open,uint64_t now) {
    quotes_sheet_progress(d,now); if(open && d->selected_product<0) d->selected_product=d->focused_product;
    d->sheet_from=d->sheet_progress; d->sheet_target=open?1.0f:0.0f; d->sheet_started_ns=now;
    d->sheet_duration_ns=(uint64_t)((open?280000000.0:220000000.0)*fabs(d->sheet_target-d->sheet_from));
    if(!d->sheet_duration_ns){d->sheet_progress=d->sheet_target;d->sheet_animating=0;}
    else d->sheet_animating=1;
}

static int quotes_sheet_is_visible(const MdbDemo *d) { return d->sheet_progress>0.001f||d->sheet_animating; }

static float quotes_percent(const MdbProduct *p,int start) {
    const float base=p->points[start]; return base==0?0:(p->points[29]-base)*100.0f/base;
}

static void quotes_money(char *out,size_t cap,float value) {
    const unsigned long whole=(unsigned long)floorf(value), cents=(unsigned long)lroundf((value-(float)floorf(value))*100.0f);
    if(whole>=1000UL)(void)snprintf(out,cap,"R$%lu,%03lu.%02lu",whole/1000UL,whole%1000UL,cents);
    else (void)snprintf(out,cap,"R$%lu.%02lu",whole,cents);
}

static void quotes_draw_sparkline(DoodleCanvas *c,const MdbProduct *p,float x,float y,float w,float h,int start,uint32_t col) {
    float lo=p->points[start],hi=lo; for(int i=start;i<30;i++){lo=fminf(lo,p->points[i]);hi=fmaxf(hi,p->points[i]);}
    if(hi-lo<0.01f) hi=lo+1.0f;
    for(int i=start+1;i<30;i++){float x1=x+(float)(i-start-1)*w/(float)(29-start),x2=x+(float)(i-start)*w/(float)(29-start);
        float y1=y+h-(p->points[i-1]-lo)*h/(hi-lo),y2=y+h-(p->points[i]-lo)*h/(hi-lo);line(c,x1,y1,x2,y2,2.2f,col);}
}

static void quotes_draw_sparkline_area(MdbDemo *d,DoodleCanvas *c,const MdbProduct *p,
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
    if(doodle_canvas_fill_polygon(c,points,(uint32_t)n,demo_color(col))!=DOODLE_OK)d->callback_error=1;
    for(int i=start+1;i<30;i++){
        float x1=x+(float)(i-start-1)*w/(float)(29-start),x2=x+(float)(i-start)*w/(float)(29-start);
        float y1=y+h-(p->points[i-1]-lo)*h/(hi-lo),y2=y+h-(p->points[i]-lo)*h/(hi-lo);
        line(c,x1,y1,x2,y2,2.7f,NAVY);
    }
}

static float quotes_product_low(const MdbProduct *p){float v=p->points[0];for(int i=1;i<30;i++)v=fminf(v,p->points[i]);return v;}

static float quotes_product_high(const MdbProduct *p){float v=p->points[0];for(int i=1;i<30;i++)v=fmaxf(v,p->points[i]);return v;}

static void quotes_product_icon(DoodleCanvas *c, int item, float x, float y) {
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

static float quotes_row_y(int item) { return 194.0f + 107.0f * item; }

static float quotes_sheet_top(float progress) { return 768.0f - 652.8f * progress; }

static void quotes_price(MdbDemo *d, DoodleCanvas *c, const char *text,
                        float right, float baseline, float size) {
    bold_label(d,c,text,right-weighted_advance(d,text,size,700U),baseline,size,NAVY);
}

static void quotes_change(MdbDemo *d, DoodleCanvas *c, float value,
                         float right, float y, float height, float size) {
    char text[32];
    (void)snprintf(text, sizeof(text), "%+.2f%%", value);
    float advance = weighted_advance(d,text,size,700U);
    round_rect(c, right-advance-20, y, advance+20, height, height*0.5f,
        value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
    bold_label(d,c,text,right-advance-10,y+(height+size)*0.5f-2,size,
        value >= 0 ? GREEN : RED);
}

static void quotes_draw_list(MdbDemo *d, DoodleCanvas *c) {
    rect(c, 0, 0, 432, 768, PAPER);
    round_rect(c, 24, 39, 56, 25, 9, GOLD);
    circle(c, 41, 29, 10, GREEN);
    circle(c, 63, 26, 12, GREEN);
    bold_label(d,c, "Quotes", 24, 128, 46, NAVY);
    bold_label(d,c, "Last 7 days", 24, 163, 24, NAVY);
    for (int i = 0; i < 4; ++i) {
        const MdbProduct *p = &d->products[i];
        float y = quotes_row_y(i);
        float change = quotes_percent(p, 23);
        char price[48];
        quotes_money(price, sizeof(price), p->points[29]);
        if (d->focused_product == i)
            round_rect(c, 12, y, 408, 94, 13, NAVY);
        round_rect(c, 14, y+2, 404, 90, 11, CARD);
        quotes_product_icon(c, i, 24, y+19);
        bold_label(d,c, p->name, 91, y+55, 22, NAVY);
        quotes_draw_sparkline(c, p, 187, y+34, 75, 32, 23, change >= 0 ? GREEN : RED);
        quotes_price(d, c, price, 408, y+38, 20);
        quotes_change(d, c, change, 408, y+49, 27, 16);
    }
    label(c, "Simulated data", 20, 744, 14, NAVY);
}

static void quotes_draw_sheet(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    quotes_sheet_progress(d, now);
    const float p = d->sheet_progress;
    if (p <= 0) return;
    const float top = quotes_sheet_top(p);
    rect(c, 0, 0, 432, 768, ((uint32_t)lroundf(107*p)<<24U)|0x00142743U);
    for (int layer = 6; layer > 0; --layer) {
        uint32_t alpha = (uint32_t)lroundf(p*(5+layer*4));
        round_rect(c, 0, top-layer, 432, 676.8f, 24, (alpha<<24U)|0x00142743U);
    }

    const int product = d->selected_product;
    const MdbProduct *item = &d->products[product];
    const float change = quotes_percent(item, 0);
    char price[48], low[48], high[48], change_text[32];
    quotes_money(price, sizeof(price), item->points[29]);
    quotes_money(low, sizeof(low), quotes_product_low(item));
    quotes_money(high, sizeof(high), quotes_product_high(item));
    (void)snprintf(change_text, sizeof(change_text), "%+.2f%%", change);

    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){0, top, 432, 768-top});
    doodle_canvas_translate(c, 0, top);
    round_rect(c, 0, 0, 432, 676.8f, 24, PAPER);
    round_rect(c, 183, 16, 66, 6, 3, 0xFFBDB7AD);
    circle(c, 396, 42, 20, 0xFFECE6DB);
    line(c, 389, 35, 403, 49, 2, NAVY);
    line(c, 403, 35, 389, 49, 2, NAVY);
    quotes_product_icon(c, product, 24, 58);
    bold_label(d,c, item->name, 96, 103, 36, NAVY);
    bold_label(d,c, price, 24, 178, 40, NAVY);
    quotes_change(d, c, change, 408, 145, 33, 19);
    bold_label(d,c, "Last 30 days", 24, 226, 23, NAVY);
    quotes_draw_sparkline_area(d,c,item,22,248,388,196,0,change>=0?0xA683D5BF:0xA6F1806A);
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

void quotes_draw(MdbDemo *d,DoodleCanvas *c,uint64_t now) { quotes_draw_list(d,c); if(quotes_sheet_is_visible(d))quotes_draw_sheet(d,c,now); }
int quotes_target_at(MdbDemo *d,float x,float y,uint64_t now){if(d->sheet_animating)quotes_sheet_progress(d,now);if(!demo_inside(x,y,0,0,432,768))return TARGET_NONE;if(quotes_sheet_is_visible(d)){float top=quotes_sheet_top(d->sheet_progress);if(y<top)return QUOTE_TARGET_BACKDROP;if(demo_inside(x,y,372,top+18,48,48))return QUOTE_TARGET_CLOSE;return TARGET_NONE;}for(int i=0;i<4;i++)if(demo_inside(x,y,12,quotes_row_y(i),408,94))return QUOTE_TARGET_BASE+i;return TARGET_NONE;}
void quotes_activate(MdbDemo *d,int target,uint64_t now){if(target>=QUOTE_TARGET_BASE&&target<QUOTE_TARGET_BASE+4){d->selected_product=target-QUOTE_TARGET_BASE;d->focused_product=d->selected_product;quotes_sheet_request(d,1,now);}else if(target==QUOTE_TARGET_CLOSE||target==QUOTE_TARGET_BACKDROP){d->focused_product=d->selected_product;quotes_sheet_request(d,0,now);}}
int quotes_key_down(MdbDemo *d,int key,uint64_t now){if(key==27){if(quotes_sheet_is_visible(d)){d->focused_product=d->selected_product;quotes_sheet_request(d,0,now);return 1;}return 0;}if(!quotes_sheet_is_visible(d)&&(key==38||key==1073741906)){d->focused_product=(d->focused_product+3)%4;return 1;}if(!quotes_sheet_is_visible(d)&&(key==40||key==1073741905)){d->focused_product=(d->focused_product+1)%4;return 1;}if((key==13||key==32)&&!quotes_sheet_is_visible(d)){d->selected_product=d->focused_product;quotes_sheet_request(d,1,now);return 1;}if(key==13&&quotes_sheet_is_visible(d)){d->focused_product=d->selected_product;quotes_sheet_request(d,0,now);return 1;}return 0;}
int quotes_apply_capture_state(MdbDemo *d,const char *state){if(!strncmp(state,"quotes-",7)){if(!strcmp(state,"quotes-list")){d->focused_product=0;d->selected_product=-1;}else if(!strcmp(state,"quotes-coffee-mid")){d->focused_product=0;d->selected_product=0;d->sheet_progress=.75f;}else if(!strcmp(state,"quotes-coffee-open")){d->focused_product=0;d->selected_product=0;d->sheet_progress=1;}else if(!strcmp(state,"quotes-cocoa-open")){d->focused_product=1;d->selected_product=1;d->sheet_progress=1;}else return 0;return 1;}return 0;}
void quotes_capture_action(MdbDemo *d,int action,uint64_t now){if(action==DEMO_CAPTURE_QUOTE_DISMISS)quotes_activate(d,QUOTE_TARGET_BACKDROP,now);else if(action==DEMO_CAPTURE_QUOTE_COCOA)quotes_activate(d,QUOTE_TARGET_BASE+1,now);}
int quotes_verify_fixture(MdbDemo *d){const float finals[4]={1248.0f,542.3f,87.4f,136.8f};for(int i=0;i<4;i++)if(fabsf(d->products[i].points[29]-finals[i])>0.01f)return 0;return 1;}
int quotes_verify(void) {
#define CHECK(condition, message) do { if (!(condition)) { fprintf(stderr, "interaction verification failed: %s\n", message); return 0; } } while (0)
    const uint64_t start = 1000000000ULL;
    MdbDemo quotes = {0};
    quotes.scene = SCENE_QUOTES;
    quotes.focused_product = 0;
    quotes.selected_product = -1;
    CHECK(quotes_target_at(&quotes, 50, 220, start) == QUOTE_TARGET_BASE, "Coffee row hit test");
    quotes_activate(&quotes, QUOTE_TARGET_BASE, start);
    CHECK(quotes.selected_product == 0 && quotes.focused_product == 0,
          "opening a product selects and focuses it");
    quotes_sheet_progress(&quotes, start + 140000000ULL);
    CHECK(fabsf(quotes.sheet_progress - 0.75f) < 0.001f, "Quotes opening midpoint");
    CHECK(fabsf(quotes_sheet_top(quotes.sheet_progress) - 278.4f) < 0.1f,
          "Quotes midpoint sheet top");
    CHECK((int)lroundf(107.0f*quotes.sheet_progress) == 80,
          "Quotes midpoint backdrop opacity");
    CHECK(quotes_target_at(&quotes, 100, 220, start + 140000000ULL) == QUOTE_TARGET_BACKDROP,
          "outside tap targets backdrop");
    CHECK(quotes_target_at(&quotes, 50, 220, start + 140000000ULL) == QUOTE_TARGET_BACKDROP &&
          quotes.selected_product == 0, "opening sheet blocks click-through to quote rows");
    CHECK(quotes_target_at(&quotes, 200, 420, start + 140000000ULL) == TARGET_NONE &&
          quotes_sheet_is_visible(&quotes), "chart tap leaves the sheet open");
    quotes_sheet_progress(&quotes, start + 280000000ULL);
    CHECK(fabsf(quotes_sheet_top(quotes.sheet_progress) - 115.2f) < 0.1f,
          "settled sheet top");
    CHECK(quotes_target_at(&quotes, 396, quotes_sheet_top(quotes.sheet_progress)+42,
                           start + 280000000ULL) == QUOTE_TARGET_CLOSE, "X control hit test");
    quotes_activate(&quotes, QUOTE_TARGET_CLOSE, start + 280000000ULL);
    CHECK(quotes.focused_product == quotes.selected_product && quotes.sheet_target == 0.0f,
          "X dismissal restores product focus");
    CHECK(quotes_target_at(&quotes, 50, 220, start + 300000000ULL) == TARGET_NONE,
          "closing sheet still blocks click-through");
    quotes_sheet_progress(&quotes, start + 500000000ULL);
    CHECK(!quotes_sheet_is_visible(&quotes) &&
          quotes_target_at(&quotes, 50, 220, start + 500000000ULL) == QUOTE_TARGET_BASE,
          "dismissed sheet reveals list hit targets");

    MdbDemo escape = {0};
    escape.scene = SCENE_QUOTES;
    escape.selected_product = 1;
    escape.focused_product = 1;
    escape.sheet_progress = 1.0f;
    CHECK(quotes_key_down(&escape, 27, start) && escape.focused_product == 1 &&
          escape.sheet_target == 0.0f, "Escape dismisses and returns focus");
    MdbDemo backdrop = {0};
    backdrop.scene = SCENE_QUOTES;
    backdrop.selected_product = 2;
    backdrop.focused_product = 2;
    backdrop.sheet_progress = 1.0f;
    CHECK(quotes_target_at(&backdrop, 150, 80, start) == QUOTE_TARGET_BACKDROP,
          "outside tap hits exposed backdrop");
    quotes_activate(&backdrop, QUOTE_TARGET_BACKDROP, start);
    CHECK(backdrop.focused_product == 2 && backdrop.sheet_target == 0.0f,
          "backdrop dismissal returns focus");

    MdbDemo reversed = {0};
    reversed.scene = SCENE_QUOTES;
    reversed.focused_product = 2;
    reversed.selected_product = -1;
    quotes_sheet_request(&reversed, 1, start);
    quotes_sheet_progress(&reversed, start + 140000000ULL);
    quotes_sheet_request(&reversed, 0, start + 140000000ULL);
    quotes_sheet_progress(&reversed, start + 222500000ULL);
    CHECK(fabsf(reversed.sheet_progress - 0.5625f) < 0.002f,
          "closing midpoint before reversal");
    quotes_sheet_request(&reversed, 1, start + 222500000ULL);
    quotes_sheet_progress(&reversed, start + 283750000ULL);
    CHECK(reversed.sheet_progress > 0.56f && reversed.sheet_progress < 1.0f &&
          reversed.sheet_target == 1.0f, "mid-animation reversal continues from current progress");

    DemoViewport quotes_view = demo_viewport_fit(1000, 768, 432, 768);
    float qx = 50.0f*quotes_view.scale + quotes_view.offset_x;
    float qy = 220.0f*quotes_view.scale + quotes_view.offset_y;
    demo_viewport_to_design(&quotes_view, &qx, &qy);
    CHECK(fabsf(qx-50.0f) < 0.001f && fabsf(qy-220.0f) < 0.001f &&
          quotes_target_at(&quotes, qx, qy, start + 500000000ULL) == QUOTE_TARGET_BASE,
          "Quotes resize round-trip preserves hit geometry");
#undef CHECK
    return 1;
}
