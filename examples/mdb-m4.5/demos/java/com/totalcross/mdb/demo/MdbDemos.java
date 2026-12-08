/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbEvent;
import com.totalcross.mdb.MdbFrame;
import com.totalcross.mdb.MdbImage;
import com.totalcross.mdb.MdbSession;
import com.totalcross.mdb.SurfaceMetrics;
import com.totalcross.mdb.jvm.MdbRuntime;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

/** Three independently runnable C/Java showcase scenes driven only by MDB APIs. */
public final class MdbDemos {
    private static final int GALLERY=0, DASHBOARD=1, QUOTES=2;
    private static final int NONE=0, G_CLIP=1, G_PAUSE=2, D_PAUSE=3, D_MODE=4, D_RESET=5, Q_BASE=20, Q_CLOSE=30;
    private static final int PAPER=0xFFF5F2EA, NAVY=0xFF203960, DARK=0xFF142743, MINT=0xFF83D5BF,
        GOLD=0xFFF4C96D, CORAL=0xFFF1806A, WHITE=0xFFFFFFFF, PALE=0xFFE3EBF4, MUTED=0xFF8090A2,
        GREEN=0xFF14815D, RED=0xFFC84D3C, CARD=0xFFFFFCF5;

    private static final class Product {
        final String name; final float[] points;
        Product(String name,float[] points){this.name=name;this.points=points;}
    }
    private final MdbSession session;
    private final MdbImage image;
    private final int scene;
    private final Product[] products;
    private boolean closed, clipEnabled=true, paused, testMode, pointerValid, sheetAnimating;
    private int pressedTarget, focusedProduct, selectedProduct=-1;
    private float pointerX,pointerY,seconds,sheetProgress,sheetFrom,sheetTarget;
    private long lastTimestamp,sheetStarted,sheetDuration;

    private MdbDemos(MdbSession session,MdbImage image,int scene,Product[] products){this.session=session;this.image=image;this.scene=scene;this.products=products;}

    public static void main(String[] args)throws Exception{
        if(args.length==1&&args[0].equals("--verify-fixture")){
            Product[] p=readFixture(Path.of("examples/mdb-m4.5/demos/assets/quotes-fixture.txt"));
            float[] expected={1248,542.3f,87.4f,136.8f};for(int i=0;i<4;i++)if(Math.abs(p[i].points[29]-expected[i])>.01f)throw new AssertionError("closing value mismatch: "+p[i].name);
            MdbDemos model=new MdbDemos(null,null,DASHBOARD,p);model.testMode=true;float[] pressure={0,4,6.4f,8,12};
            for(int i=0;i<5;i++){float got=model.pressure(.65+2*i);int lit=(int)Math.floor(got*2.5f+.0001f);if(Math.abs(got-pressure[i])>.001f||lit!=(int)(pressure[i]*2.5f))throw new AssertionError("pressure step mismatch: "+got+"/"+lit);}
            System.out.println("fixture: 4 products × 30 points; dashboard test steps 0/10/16/20/30 passed");return;
        }
        if(args.length<1||args.length>2){System.err.println("usage: MdbDemos gallery|dashboard|quotes [assets-directory]");System.exit(2);}
        int scene=switch(args[0]){case "gallery"->GALLERY;case "dashboard"->DASHBOARD;case "quotes"->QUOTES;default->throw new IllegalArgumentException("unknown scene: "+args[0]);};
        Path assets=Path.of(args.length==2?args[1]:"examples/mdb-m4.5/demos/assets");
        byte[] png=Files.readAllBytes(assets.resolve("alpha-gradient.png")); Product[] products=readFixture(assets.resolve("quotes-fixture.txt"));
        int width=scene==GALLERY?960:(scene==DASHBOARD?800:432),height=scene==GALLERY?600:(scene==DASHBOARD?480:768);
        String title="MDB "+(scene==GALLERY?"Drawing Gallery":scene==DASHBOARD?"Embedded Dashboard":"Quotes")+" · Java";
        long caps=MdbSession.CAP_OWNED_WINDOW|MdbSession.CAP_CPU|MdbSession.CAP_SKIA|MdbSession.CAP_PNG_IMAGE|
            MdbSession.CAP_TEXT|MdbSession.CAP_POINTER_INPUT|MdbSession.CAP_FRAME_DISCARD;
        try(MdbSession session=MdbRuntime.open(caps,width,height,title);MdbImage image=session.createPngImage(png,0,png.length)){
            MdbDemos demo=new MdbDemos(session,image,scene,products);
            System.out.printf("MDB Java %s %dx%d; Esc exits%n",args[0],width,height);
            session.runFrames(Integer.MAX_VALUE,demo::frame);
        }
    }

    private static Product[] readFixture(Path file)throws Exception{
        List<String> rows=Files.readAllLines(file);Product[] result=new Product[4];int n=0;
        for(String row:rows){if(row.isBlank()||row.startsWith("#"))continue;String[] fields=row.split("\\|",-1);if(fields.length!=2||n>=4)throw new IllegalArgumentException("invalid quote fixture row");
            String[] values=fields[1].split(",",-1);if(values.length!=30)throw new IllegalArgumentException("quote series must contain 30 values");
            float[] points=new float[30];for(int i=0;i<30;i++)points[i]=Float.parseFloat(values[i]);result[n++]=new Product(fields[0],points);}
        if(n!=4)throw new IllegalArgumentException("quote fixture needs four products");return result;
    }

    private void frame(){if(closed)return;long now=System.nanoTime();advanceClock(now);SurfaceMetrics m=session.surfaceMetrics();Viewport input=Viewport.fit(m.logicalWidth(),m.logicalHeight(),designWidth(),designHeight());
        for(MdbEvent e:session.drainEvents(64)){handle(e,input,now);if(closed)return;}
        Viewport pixels=input.pixels(m.scale());
        try(MdbFrame f=session.acquireFrame()){
            f.clear(scene==DASHBOARD?DARK:PAPER);f.save();f.translate(pixels.tx,pixels.ty);f.scale(pixels.sx,pixels.sy);
            if(scene==GALLERY)drawGallery(f);else if(scene==DASHBOARD)drawDashboard(f);else drawQuotes(f,now);
            f.restore();f.present();
        }
    }
    private float designWidth(){return scene==GALLERY?960:(scene==DASHBOARD?800:432);}
    private float designHeight(){return scene==GALLERY?600:(scene==DASHBOARD?480:768);}
    private void advanceClock(long now){if(lastTimestamp!=0&&now>=lastTimestamp&&!paused)seconds+=(now-lastTimestamp)/1_000_000_000.0f;lastTimestamp=now;}
    private void handle(MdbEvent e,Viewport viewport,long now){
        if(e.type==MdbEvent.QUIT){close();return;}
        if(e.type==MdbEvent.POINTER_MOVE||e.type==MdbEvent.POINTER_DOWN||e.type==MdbEvent.POINTER_UP){pointerX=(e.x-viewport.tx)/viewport.sx;pointerY=(e.y-viewport.ty)/viewport.sy;pointerValid=true;}
        if(e.type==MdbEvent.POINTER_DOWN&&e.button==1)pressedTarget=targetAt(pointerX,pointerY,now);
        if(e.type==MdbEvent.POINTER_UP){int target=targetAt(pointerX,pointerY,now);if(e.button==1&&target==pressedTarget)activate(target,now);pressedTarget=NONE;}
        if(e.type==MdbEvent.POINTER_CANCEL||e.type==MdbEvent.FOCUS)pressedTarget=NONE;
        if(e.type==MdbEvent.KEY_DOWN)keyDown(e.keyCode,now);
    }
    private void keyDown(int key,long now){if(key==27){if(scene==QUOTES&&sheetVisible()){focusedProduct=selectedProduct;requestSheet(false,now);}else close();return;}
        if(scene==GALLERY&&(key=='c'||key=='C')){clipEnabled=!clipEnabled;return;}
        if((scene==GALLERY||scene==DASHBOARD)&&key==32){advanceClock(now);paused=!paused;return;}
        if(scene==DASHBOARD&&(key=='m'||key=='M')){testMode=!testMode;return;}
        if(scene==DASHBOARD&&(key=='r'||key=='R')){boolean keep=paused;seconds=0;lastTimestamp=now;paused=keep;return;}
        if(scene==QUOTES&&!sheetVisible()&&(key==38||key==1073741906)){focusedProduct=(focusedProduct+3)%4;return;}
        if(scene==QUOTES&&!sheetVisible()&&(key==40||key==1073741905)){focusedProduct=(focusedProduct+1)%4;return;}
        if(scene==QUOTES&&(key==13||key==32)&&!sheetVisible()){selectedProduct=focusedProduct;requestSheet(true,now);return;}
        if(scene==QUOTES&&key==13&&sheetVisible()){focusedProduct=selectedProduct;requestSheet(false,now);}}
    private void activate(int target,long now){switch(target){case G_CLIP->clipEnabled=!clipEnabled;case G_PAUSE,D_PAUSE->{advanceClock(now);paused=!paused;}case D_MODE->testMode=!testMode;case D_RESET->{boolean keep=paused;seconds=0;lastTimestamp=now;paused=keep;}case Q_CLOSE->{focusedProduct=selectedProduct;requestSheet(false,now);}default->{if(target>=Q_BASE&&target<Q_BASE+4){selectedProduct=target-Q_BASE;focusedProduct=selectedProduct;requestSheet(true,now);}}}}
    private int targetAt(float x,float y,long now){if(scene==GALLERY){if(inside(x,y,682,28,122,52))return G_CLIP;if(inside(x,y,818,28,116,52))return G_PAUSE;}
        if(scene==DASHBOARD){if(inside(x,y,18,412,244,56))return D_PAUSE;if(inside(x,y,278,412,244,56))return D_MODE;if(inside(x,y,538,412,244,56))return D_RESET;}
        if(scene==QUOTES){updateSheet(now);if(sheetVisible()){float top=768-768*.85f*sheetProgress;if(y>=top)return inside(x,y,366,top+29,48,48)?Q_CLOSE:NONE;return Q_CLOSE;}for(int i=0;i<4;i++)if(inside(x,y,18,166+i*112,396,96))return Q_BASE+i;}return NONE;}
    private void close(){if(closed)return;image.close();session.close();closed=true;}
    private static boolean inside(float x,float y,float l,float t,float w,float h){return x>=l&&y>=t&&x<=l+w&&y<=t+h;}

    private static float ease(float x){return x*x*(3-2*x);}
    private float galleryRadius(){float p=seconds%4;return p<1?.22f*ease(p):p<2?.22f+.28f*ease(p-1):p<3?.5f-.28f*ease(p-2):.22f*(1-ease(p-3));}
    private float pressure(double time){float[] seq=testMode?new float[]{0,4,6.4f,8,12}:new float[]{3.2f,6.4f,9.2f,5.4f,1.8f};if(time<=0)return 0;int step=(int)Math.floor(time/2);float phase=(float)(time%2);float from=step==0?0:seq[(step-1)%5],to=seq[step%5];return phase>=.65f?to:from+(to-from)*ease(phase/.65f);}
    private static float slow(float time,float[] values){int step=(int)Math.floor(time/5);float p=Math.min(1,(time%5));return values[step%values.length]+(values[(step+1)%values.length]-values[step%values.length])*ease(p);}
    private void updateSheet(long now){if(!sheetAnimating)return;float p=Math.min(1,(float)(now-sheetStarted)/sheetDuration);float q=sheetTarget>sheetFrom?1-(1-p)*(1-p):p*p;sheetProgress=sheetFrom+(sheetTarget-sheetFrom)*q;if(p>=1){sheetProgress=sheetTarget;sheetAnimating=false;}}
    private boolean sheetVisible(){return sheetProgress>.001f||sheetAnimating;}
    private void requestSheet(boolean open,long now){updateSheet(now);if(open&&selectedProduct<0)selectedProduct=focusedProduct;sheetFrom=sheetProgress;sheetTarget=open?1:0;sheetStarted=now;sheetDuration=(long)((open?280_000_000:220_000_000)*Math.abs(sheetTarget-sheetFrom));sheetAnimating=sheetDuration>0;if(!sheetAnimating)sheetProgress=sheetTarget;}

    private void drawGallery(MdbFrame f){float phase=seconds%4,radius=galleryRadius();rect(f,0,0,960,600,PAPER);label(f,"Magic Doodle Board",28,42,27,NAVY);label(f,"Java  ·  SDL2 / CPU",520,42,12,NAVY);label(f,"Drawing Gallery",31,111,17,NAVY);
        round(f,682,28,122,52,18,clipEnabled?NAVY:MUTED);label(f,clipEnabled?"Clip: On":"Clip: Off",700,60,15,WHITE);round(f,818,28,116,52,18,paused?GOLD:CORAL);label(f,paused?"Resume":"Pause",840,60,15,NAVY);
        round(f,36,138,888,352,24,NAVY);if(clipEnabled){f.save();f.clipRect(36,138,888,352);}
        label(f,"Magic",72,235,66,WHITE);label(f,"Doodle",72,303,66,GOLD);label(f,"Board",72,371,66,WHITE);round(f,75,391,243,15,7,CORAL);round(f,75,419,190,10,5,MINT);
        f.save();f.translate(520,310);for(int i=0;i<12;i++){double a=Math.toRadians(i*30+phase*90);line(f,(float)Math.cos(a)*96,(float)Math.sin(a)*96,(float)Math.cos(a)*290,(float)Math.sin(a)*290,2,0xB3E3EBF4);}f.restore();
        f.save();f.translate(520,310);f.rotate(phase*90);round(f,-104,-104,208,208,radius*104,0xCCD5BF76);round(f,-88,-88,176,176,radius*88,GOLD);f.restore();circle(f,520,310,10,MINT);round(f,365,174,54,54,27,CORAL);round(f,640,384,43,43,21,MINT);
        f.drawImage(image,757,174,124,124);label(f,"Square  /  rounded square  /  circle",680,324,14,PALE);label(f,"4 second morph · one turn per cycle",680,348,12,PALE);if(clipEnabled)f.restore();
        label(f,"Magic Doodle Board",28,42,27,NAVY);label(f,"Java  ·  SDL2 / CPU",520,42,12,NAVY);label(f,"Drawing Gallery",31,111,17,NAVY);round(f,682,28,122,52,18,clipEnabled?NAVY:MUTED);label(f,clipEnabled?"Clip: On":"Clip: Off",700,60,15,WHITE);round(f,818,28,116,52,18,paused?GOLD:CORAL);label(f,paused?"Resume":"Pause",840,60,15,NAVY);
        round(f,36,510,284,64,16,CARD);round(f,338,510,284,64,16,CARD);round(f,640,510,284,64,16,CARD);label(f,"Shapes",56,535,15,NAVY);round(f,58,544,35,20,5,CORAL);circle(f,120,554,12,GOLD);round(f,151,542,30,24,3,MINT);label(f,"Clipping",358,535,15,NAVY);circle(f,390,556,14,MINT);line(f,424,544,452,568,4,NAVY);line(f,452,544,424,568,4,NAVY);label(f,"Nearest PNG",660,535,15,NAVY);f.drawImage(image,824,518,72,54);}

    private void drawGauge(MdbFrame f,float value){float cx=230,cy=242,r=145;int lit=(int)Math.floor(Math.max(0,Math.min(12,value))*2.5f+.0001f);for(int i=0;i<30;i++){double a=Math.toRadians(135+i*270.0/29);float x1=cx+(float)Math.cos(a)*(r-9),y1=cy+(float)Math.sin(a)*(r-9),x2=cx+(float)Math.cos(a)*(r+9),y2=cy+(float)Math.sin(a)*(r+9);int active=i<10?MINT:i<20?GOLD:CORAL,dim=i<10?0x5562B8A8:i<20?0x556C6344:0x556F463F;line(f,x1,y1,x2,y2,10,i<lit?active:dim);}
        for(int k=0;k<=6;k++){double a=Math.toRadians(135+k*45);label(f,Integer.toString(k*2),cx+(float)Math.cos(a)*116-7,cy+(float)Math.sin(a)*116+6,15,WHITE);}center(f,String.format(java.util.Locale.US,"%.1f",Math.max(0,Math.min(12,value))),cx,cy+16,57,MINT);center(f,"bar",cx,cy+49,22,WHITE);}
    private void drawDashboard(MdbFrame f){float value=pressure(seconds);rect(f,0,0,800,480,DARK);label(f,"Embedded Dashboard",24,38,25,WHITE);label(f,"Java  ·  SDL2 / CPU",680,38,11,PALE);round(f,454,70,322,72,18,0xFF1B3555);label(f,"Temperature",474,98,15,WHITE);label(f,String.format(java.util.Locale.US,"%.0f °C",slow(seconds,new float[]{22,24,26,29,27,25,23})),645,114,24,GOLD);
        round(f,454,153,322,72,18,0xFF1B3555);label(f,"Load",474,181,15,WHITE);label(f,String.format(java.util.Locale.US,"%.0f %%",slow(seconds,new float[]{18,34,48,62,55,30,22})),645,197,24,MINT);
        round(f,454,236,322,169,18,0xFF1B3555);label(f,"Last 30 s",472,261,14,WHITE);f.save();f.clipRect(474,271,282,116);for(int i=0;i<=6;i++)line(f,476,280+i*16,754,280+i*16,1,0x334F7294);double windowStart=Math.max(0,seconds-30);int first=(int)Math.floor(windowStart*2),last=(int)Math.floor(seconds*2);for(int tick=first+1;tick<=last;tick++){double t=(tick-1)*.5,t2=t+.5;float x1=476+(float)((t-windowStart)*278/30),x2=476+(float)((t2-windowStart)*278/30);line(f,x1,383-pressure(t)*8.2f,x2,383-pressure(t2)*8.2f,2,MINT);}f.restore();line(f,474,386,758,386,2,PALE);line(f,474,278,474,386,2,PALE);drawGauge(f,value);
        round(f,18,412,244,56,14,CORAL);round(f,278,412,244,56,14,GOLD);round(f,538,412,244,56,14,MINT);center(f,paused?"Resume":"Pause",140,449,19,WHITE);center(f,testMode?"Mode: Test":"Mode: Normal",400,449,17,NAVY);center(f,"Reset",660,449,19,NAVY);}

    private static float change(Product p,int start){return (p.points[29]-p.points[start])*100/p.points[start];}
    private static float low(Product p){float v=p.points[0];for(float x:p.points)v=Math.min(v,x);return v;}
    private static float high(Product p){float v=p.points[0];for(float x:p.points)v=Math.max(v,x);return v;}
    private static String money(float v){long whole=(long)Math.floor(v),cents=Math.round((v-whole)*100);return String.format(java.util.Locale.US,"R$ %,d.%02d",whole,cents);}
    private static void spark(MdbFrame f,Product p,float x,float y,float w,float h,int start,int color){float lo=p.points[start],hi=lo;for(int i=start;i<30;i++){lo=Math.min(lo,p.points[i]);hi=Math.max(hi,p.points[i]);}if(hi-lo<.01f)hi=lo+1;for(int i=start+1;i<30;i++){float x1=x+(i-start-1)*w/(29-start),x2=x+(i-start)*w/(29-start),y1=y+h-(p.points[i-1]-lo)*h/(hi-lo),y2=y+h-(p.points[i]-lo)*h/(hi-lo);line(f,x1,y1,x2,y2,2,color);}}
    private void drawQuotesList(MdbFrame f){rect(f,0,0,432,768,PAPER);label(f,"Magic Doodle Board",24,43,14,NAVY);label(f,"Java",313,43,14,NAVY);label(f,"Quotes",26,110,32,NAVY);label(f,"Last 7 days",28,140,18,NAVY);line(f,374,44,405,44,4,NAVY);line(f,374,54,405,54,4,NAVY);line(f,374,64,405,64,4,NAVY);int[] colors={GOLD,CORAL,GOLD,MINT};for(int i=0;i<4;i++){float y=166+i*112;Product p=products[i];round(f,18,y,396,96,18,focusedProduct==i?0xFFF0E9D9:CARD);circle(f,54,y+46,23,colors[i]);label(f,p.name,88,y+45,18,NAVY);spark(f,p,190,y+31,94,38,23,change(p,23)>=0?GREEN:CORAL);label(f,money(p.points[29]),292,y+41,15,NAVY);round(f,298,y+51,102,31,15,change(p,23)>=0?0xFFDDF4E8:0xFFFCE2D9);label(f,String.format(java.util.Locale.US,"%+.2f%%",change(p,23)),310,y+72,13,change(p,23)>=0?GREEN:RED);}label(f,"Simulated data",25,738,14,NAVY);}
    private void drawQuoteSheet(MdbFrame f,long now){updateSheet(now);float p=sheetProgress,top=768-768*.85f*p;if(p<=.001f)return;rect(f,0,0,432,768,0x6B142743);Product item=products[Math.max(0,selectedProduct)];for(int layer=6;layer>0;layer--)round(f,0,top-layer,432,653,24,((5+layer*4)<<24)|0x00142743);f.save();f.clipRect(0,top,432,768-top);round(f,0,top,432,653,24,PAPER);round(f,191,top+15,50,5,3,0xFFBDB7AD);circle(f,390,top+53,21,0xFFECE6DB);line(f,383,top+46,397,top+60,2,NAVY);line(f,397,top+46,383,top+60,2,NAVY);label(f,item.name,28,top+105,27,NAVY);label(f,money(item.points[29]),28,top+151,25,NAVY);float delta=change(item,0);round(f,279,top+124,126,36,18,delta>=0?0xFFDDF4E8:0xFFFCE2D9);label(f,String.format(java.util.Locale.US,"%+.2f%%",delta),292,top+148,15,delta>=0?GREEN:RED);label(f,"Last 30 days",28,top+196,16,NAVY);round(f,24,top+211,384,206,12,CARD);spark(f,item,39,top+231,354,159,0,NAVY);round(f,24,top+434,384,84,14,0xFFEDE6D9);label(f,"Low",38,top+462,12,NAVY);label(f,"High",166,top+462,12,NAVY);label(f,"Change",290,top+462,12,NAVY);label(f,money(low(item)),38,top+494,13,NAVY);label(f,money(high(item)),166,top+494,13,NAVY);label(f,String.format(java.util.Locale.US,"%+.2f%%",delta),290,top+494,13,delta>=0?GREEN:RED);label(f,"Simulated data",26,747,14,NAVY);f.restore();}
    private void drawQuotes(MdbFrame f,long now){drawQuotesList(f);if(sheetVisible())drawQuoteSheet(f,now);}

    private static void rect(MdbFrame f,float x,float y,float w,float h,int c){f.drawRoundRect(x,y,w,h,0,c);}
    private static void round(MdbFrame f,float x,float y,float w,float h,float r,int c){f.drawRoundRect(x,y,w,h,r,c);}
    private static void circle(MdbFrame f,float x,float y,float r,int c){f.drawRoundRect(x-r,y-r,r*2,r*2,r,c);}
    private static void line(MdbFrame f,float x1,float y1,float x2,float y2,float width,int c){f.drawLine(x1,y1,x2,y2,width,c);}
    private static void label(MdbFrame f,String s,float x,float baseline,float size,int c){f.drawLabel(s,x,baseline,size,c);}
    private static void center(MdbFrame f,String s,float x,float baseline,float size,int c){label(f,s,x-f.measureText(s,size)/2,baseline,size,c);}

    private record Viewport(float sx,float sy,float tx,float ty){
        static Viewport fit(float w,float h,float dw,float dh){float s=Math.min(w/dw,h/dh);return new Viewport(s,s,(w-dw*s)/2,(h-dh*s)/2);}
        Viewport pixels(float scale){return new Viewport(sx*scale,sy*scale,tx*scale,ty*scale);}
    }
}
