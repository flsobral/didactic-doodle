/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbFrame;
import static com.totalcross.mdb.demo.MdbDemos.*;

final class Quotes {
    private final MdbDemos d;

    Quotes(MdbDemos demo) { d = demo; }

    void updateSheet(long now){if(!d.sheetAnimating)return;float p=Math.min(1,(float)(now-d.sheetStarted)/d.sheetDuration);float q=d.sheetTarget>d.sheetFrom?1-(1-p)*(1-p):p*p;d.sheetProgress=d.sheetFrom+(d.sheetTarget-d.sheetFrom)*q;if(p>=1){d.sheetProgress=d.sheetTarget;d.sheetAnimating=false;}}
    boolean sheetVisible(){return d.sheetProgress>.001f||d.sheetAnimating;}
    void requestSheet(boolean open,long now){updateSheet(now);if(open&&d.selectedProduct<0)d.selectedProduct=d.focusedProduct;d.sheetFrom=d.sheetProgress;d.sheetTarget=open?1:0;d.sheetStarted=now;d.sheetDuration=(long)((open?280_000_000:220_000_000)*Math.abs(d.sheetTarget-d.sheetFrom));d.sheetAnimating=d.sheetDuration>0;if(!d.sheetAnimating)d.sheetProgress=d.sheetTarget;}

    int targetAt(float x,float y,long now) {
        if (d.scene == QUOTES && inside(x,y,0,0,432,768)) {
            updateSheet(now);
            if (sheetVisible()) {
                float top = sheetTop(d.sheetProgress);
                if (y < top) return Q_BACKDROP;
                if (inside(x,y,372,top+18,48,48)) return Q_CLOSE;
                return NONE;
            }
            for (int i = 0; i < 4; i++)
                if (inside(x,y,12,quoteRowY(i),408,94)) return Q_BASE+i;
        }
        return NONE;
    }

    static float change(Product p,int start){return (p.points[29]-p.points[start])*100/p.points[start];}
    static float low(Product p){float v=p.points[0];for(float x:p.points)v=Math.min(v,x);return v;}
    static float high(Product p){float v=p.points[0];for(float x:p.points)v=Math.max(v,x);return v;}
    static String money(float v){long whole=(long)Math.floor(v),cents=Math.round((v-whole)*100);return String.format(java.util.Locale.US,"R$%,d.%02d",whole,cents);}
    static void spark(MdbFrame f,Product p,float x,float y,float w,float h,int start,int color){float lo=p.points[start],hi=lo;for(int i=start;i<30;i++){lo=Math.min(lo,p.points[i]);hi=Math.max(hi,p.points[i]);}if(hi-lo<.01f)hi=lo+1;for(int i=start+1;i<30;i++){float x1=x+(i-start-1)*w/(29-start),x2=x+(i-start)*w/(29-start),y1=y+h-(p.points[i-1]-lo)*h/(hi-lo),y2=y+h-(p.points[i]-lo)*h/(hi-lo);line(f,x1,y1,x2,y2,2.2f,color);}}
    static void sparkArea(MdbFrame f,Product p,float x,float y,float w,float h,int start,int areaColor){
        float lo=p.points[start],hi=lo;for(int i=start;i<30;i++){lo=Math.min(lo,p.points[i]);hi=Math.max(hi,p.points[i]);}if(hi-lo<.01f)hi=lo+1;
        float[] xy=new float[(30-start+2)*2];int n=0;xy[n++]=x;xy[n++]=y+h;
        for(int i=start;i<30;i++){xy[n++]=x+(i-start)*w/(29-start);xy[n++]=y+h-(p.points[i]-lo)*h/(hi-lo);}
        xy[n++]=x+w;xy[n++]=y+h;f.fillPolygon(xy,0,n/2,areaColor);
        for(int i=start+1;i<30;i++){float x1=x+(i-start-1)*w/(29-start),x2=x+(i-start)*w/(29-start),y1=y+h-(p.points[i-1]-lo)*h/(hi-lo),y2=y+h-(p.points[i]-lo)*h/(hi-lo);line(f,x1,y1,x2,y2,2.7f,NAVY);}
    }
    static final int[] PRODUCT_TILE = {GOLD, CORAL, GOLD, MINT};
    static final int[] PRODUCT_INK = {0xFF6B3F23, 0xFF793821, 0xFF217153, 0xFF217153};

    static void productIcon(MdbFrame f, int item, float x, float y) {
        int ink = PRODUCT_INK[item];
        round(f, x, y, 56, 56, 10, PRODUCT_TILE[item]);
        switch (item) {
            case 0 -> {
                round(f, x+13, y+20, 24, 26, 12, ink);
                round(f, x+28, y+10, 18, 22, 9, ink);
                line(f, x+17, y+38, x+36, y+19, 2, GOLD);
            }
            case 1 -> {
                round(f, x+17, y+10, 22, 36, 11, ink);
                line(f, x+28, y+15, x+28, y+41, 2, CORAL);
            }
            case 2 -> {
                for (int row=0; row<3; row++)
                    for (int col=0; col<2; col++)
                        circle(f, x+24+8*col, y+14+8*row, 3, 0xFF8B561D);
                line(f, x+15, y+31, x+28, y+46, 6, ink);
                line(f, x+28, y+46, x+40, y+31, 6, ink);
            }
            case 3 -> {
                round(f, x+9, y+19, 38, 18, 9, ink);
                for (int i=0; i<3; i++) circle(f, x+17+11*i, y+28, 4, MINT);
            }
            default -> throw new IllegalArgumentException("product index");
        }
    }

    static float quoteRowY(int item) { return 194 + 107*item; }
    static float sheetTop(float progress) { return 768 - 652.8f*progress; }

    void quoteChange(MdbFrame f, float value, float right, float y,
                             float height, float size) {
        String text = String.format(java.util.Locale.US, "%+.2f%%", value);
        float advance = d.session.measureText(text, "Roboto", size, 700);
        round(f, right-advance-20, y, advance+20, height, height/2,
            value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
        bold(f, text, right-advance-10, y+(height+size)/2-2, size,
            value >= 0 ? GREEN : RED);
    }

    void drawQuotesList(MdbFrame f) {
        rect(f, 0, 0, 432, 768, PAPER);
        round(f, 24, 39, 56, 25, 9, GOLD);
        circle(f, 41, 29, 10, GREEN);
        circle(f, 63, 26, 12, GREEN);
        bold(f, "Quotes", 24, 128, 46, NAVY);
        bold(f, "Last 7 days", 24, 163, 24, NAVY);
        for (int i=0; i<4; i++) {
            Product item = d.products[i];
            float y = quoteRowY(i);
            float delta = change(item, 23);
            String price = money(item.points[29]);
            if (d.focusedProduct == i) round(f, 12, y, 408, 94, 13, NAVY);
            round(f, 14, y+2, 404, 90, 11, CARD);
            productIcon(f, i, 24, y+19);
            bold(f, item.name, 91, y+55, 22, NAVY);
            spark(f, item, 187, y+34, 75, 32, 23, delta >= 0 ? GREEN : RED);
            bold(f, price, 408-d.session.measureText(price,"Roboto",20,700), y+38, 20, NAVY);
            quoteChange(f, delta, 408, y+49, 27, 16);
        }
        label(f, "Simulated data", 20, 744, 14, NAVY);
    }

    void drawQuoteSheet(MdbFrame f, long now) {
        updateSheet(now);
        float p = d.sheetProgress;
        if (p <= 0) return;
        float top = sheetTop(p);
        rect(f, 0, 0, 432, 768, (Math.round(107*p)<<24)|0x00142743);
        for (int layer=6; layer>0; layer--) {
            int alpha = Math.round(p*(5+layer*4));
            round(f, 0, top-layer, 432, 676.8f, 24, (alpha<<24)|0x00142743);
        }

        Product item = d.products[d.selectedProduct];
        float delta = change(item, 0);
        f.save();
        f.clipRect(0, top, 432, 768-top);
        f.translate(0, top);
        round(f, 0, 0, 432, 676.8f, 24, PAPER);
        round(f, 183, 16, 66, 6, 3, 0xFFBDB7AD);
        circle(f, 396, 42, 20, 0xFFECE6DB);
        line(f, 389, 35, 403, 49, 2, NAVY);
        line(f, 403, 35, 389, 49, 2, NAVY);
        productIcon(f, d.selectedProduct, 24, 58);
        bold(f, item.name, 96, 103, 36, NAVY);
        bold(f, money(item.points[29]), 24, 178, 40, NAVY);
        quoteChange(f, delta, 408, 145, 33, 19);
        bold(f, "Last 30 days", 24, 226, 23, NAVY);
        sparkArea(f, item, 22, 248, 388, 196, 0, delta >= 0 ? 0xA683D5BF : 0xA6F1806A);
        round(f, 16, 468, 400, 80, 12, 0xFFEDE6D9);
        line(f, 150, 481, 150, 535, 1, MUTED);
        line(f, 286, 481, 286, 535, 1, MUTED);
        label(f, "Low", 28, 491, 14, NAVY);
        label(f, "High", 162, 491, 14, NAVY);
        label(f, "Change", 298, 491, 14, NAVY);
        bold(f, money(low(item)), 28, 524, 19, NAVY);
        bold(f, money(high(item)), 162, 524, 19, NAVY);
        bold(f, String.format(java.util.Locale.US, "%+.2f%%", delta),
            298, 524, 19, delta >= 0 ? GREEN : RED);
        f.restore();
        label(f, "Simulated data", 20, 747, 14, NAVY);
    }

    void drawQuotes(MdbFrame f,long now){drawQuotesList(f);if(sheetVisible())drawQuoteSheet(f,now);}

    static void verify(Product[] products) {
        final long start=1_000_000_000L;
        MdbDemos quotes=new MdbDemos(null,null,QUOTES,products);
        require(quotes.targetAt(50,220,start)==Q_BASE,"Coffee row hit test");
        quotes.activate(Q_BASE,start);
        require(quotes.selectedProduct==0&&quotes.focusedProduct==0,"opening a product selects and focuses it");
        quotes.quotesScene.updateSheet(start+140_000_000L);
        require(Math.abs(quotes.sheetProgress-.75f)<.001f,"Quotes opening midpoint");
        require(Math.abs(sheetTop(quotes.sheetProgress)-278.4f)<.1f,"Quotes midpoint sheet top");
        require(Math.round(107*quotes.sheetProgress)==80,"Quotes midpoint backdrop opacity");
        require(quotes.targetAt(100,220,start+140_000_000L)==Q_BACKDROP,"outside tap targets backdrop");
        require(quotes.targetAt(50,220,start+140_000_000L)==Q_BACKDROP&&quotes.selectedProduct==0,"opening sheet blocks click-through to quote rows");
        require(quotes.targetAt(200,420,start+140_000_000L)==NONE&&quotes.quotesScene.sheetVisible(),"chart tap leaves the sheet open");
        quotes.quotesScene.updateSheet(start+280_000_000L);
        require(Math.abs(sheetTop(quotes.sheetProgress)-115.2f)<.1f,"settled sheet top");
        int close=quotes.targetAt(396,sheetTop(quotes.sheetProgress)+42,start+280_000_000L);
        require(close==Q_CLOSE,"X control hit test");
        quotes.activate(close,start+280_000_000L);
        require(quotes.focusedProduct==quotes.selectedProduct&&quotes.sheetTarget==0,"X dismissal restores product focus");
        require(quotes.targetAt(50,220,start+300_000_000L)==NONE,"closing sheet still blocks click-through");
        quotes.quotesScene.updateSheet(start+500_000_000L);
        require(!quotes.quotesScene.sheetVisible()&&quotes.targetAt(50,220,start+500_000_000L)==Q_BASE,"dismissed sheet reveals list hit targets");

        MdbDemos escape=new MdbDemos(null,null,QUOTES,products);escape.selectedProduct=1;escape.focusedProduct=1;escape.sheetProgress=1;
        escape.keyDown(27,start);
        require(escape.focusedProduct==1&&escape.sheetTarget==0,"Escape dismisses and returns focus");
        MdbDemos backdrop=new MdbDemos(null,null,QUOTES,products);backdrop.selectedProduct=2;backdrop.focusedProduct=2;backdrop.sheetProgress=1;
        require(backdrop.targetAt(150,80,start)==Q_BACKDROP,"outside tap hits exposed backdrop");
        backdrop.activate(Q_BACKDROP,start);
        require(backdrop.focusedProduct==2&&backdrop.sheetTarget==0,"backdrop dismissal returns focus");

        MdbDemos reversed=new MdbDemos(null,null,QUOTES,products);reversed.focusedProduct=2;
        reversed.quotesScene.requestSheet(true,start);reversed.quotesScene.updateSheet(start+140_000_000L);
        reversed.quotesScene.requestSheet(false,start+140_000_000L);reversed.quotesScene.updateSheet(start+222_500_000L);
        require(Math.abs(reversed.sheetProgress-.5625f)<.002f,"closing midpoint before reversal");
        reversed.quotesScene.requestSheet(true,start+222_500_000L);reversed.quotesScene.updateSheet(start+283_750_000L);
        require(reversed.sheetProgress>.56f&&reversed.sheetProgress<1&&reversed.sheetTarget==1,"mid-animation reversal continues from current progress");

        Viewport quotesViewport=Viewport.fit(1000,768,432,768);
        float qx=50*quotesViewport.sx()+quotesViewport.tx(),qy=220*quotesViewport.sy()+quotesViewport.ty();
        qx=(qx-quotesViewport.tx())/quotesViewport.sx();qy=(qy-quotesViewport.ty())/quotesViewport.sy();
        require(Math.abs(qx-50)<.001f&&Math.abs(qy-220)<.001f&&quotes.targetAt(qx,qy,start+500_000_000L)==Q_BASE,"Quotes resize round-trip preserves hit geometry");
    }
}
