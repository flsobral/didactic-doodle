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
    private static final int NONE=0, G_CLIP=1, G_PAUSE=2, D_PAUSE=3, D_MODE=4, D_RESET=5, Q_BASE=20, Q_CLOSE=30, Q_BACKDROP=31;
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
    private boolean closed, clipEnabled=true, paused, testMode, pointerValid, sheetAnimating, captureFreeze;
    private int frameLimit, frameIndex;
    private int captureSequence, captureSequenceStep;
    private int pressedTarget, pressedPointer, heldKey, focusedProduct, selectedProduct=-1;
    private float pointerX,pointerY,sheetProgress,sheetFrom,sheetTarget;
    private static final int HISTORY_SAMPLES = 61;
    private final float[] history = new float[HISTORY_SAMPLES];
    private double seconds, modeStart;
    private float modePressure;
    private long lastSample;
    private long lastTimestamp,sheetStarted,sheetDuration,captureSequenceStarted;

    private MdbDemos(MdbSession session,MdbImage image,int scene,Product[] products){this.session=session;this.image=image;this.scene=scene;this.products=products;}

    private static void require(boolean condition,String message){if(!condition)throw new AssertionError("interaction verification failed: "+message);}
    private static void verifyInteractions(Product[] products){
        final long start=1_000_000_000L;
        MdbDemos quotes=new MdbDemos(null,null,QUOTES,products);
        require(quotes.targetAt(50,220,start)==Q_BASE,"Coffee row hit test");
        quotes.activate(Q_BASE,start);
        require(quotes.selectedProduct==0&&quotes.focusedProduct==0,"opening a product selects and focuses it");
        quotes.updateSheet(start+140_000_000L);
        require(Math.abs(quotes.sheetProgress-.75f)<.001f,"Quotes opening midpoint");
        require(Math.abs(sheetTop(quotes.sheetProgress)-278.4f)<.1f,"Quotes midpoint sheet top");
        require(Math.round(107*quotes.sheetProgress)==80,"Quotes midpoint backdrop opacity");
        require(quotes.targetAt(100,220,start+140_000_000L)==Q_BACKDROP,"outside tap targets backdrop");
        require(quotes.targetAt(50,220,start+140_000_000L)==Q_BACKDROP&&quotes.selectedProduct==0,"opening sheet blocks click-through to quote rows");
        require(quotes.targetAt(200,420,start+140_000_000L)==NONE&&quotes.sheetVisible(),"chart tap leaves the sheet open");
        quotes.updateSheet(start+280_000_000L);
        require(Math.abs(sheetTop(quotes.sheetProgress)-115.2f)<.1f,"settled sheet top");
        int close=quotes.targetAt(396,sheetTop(quotes.sheetProgress)+42,start+280_000_000L);
        require(close==Q_CLOSE,"X control hit test");
        quotes.activate(close,start+280_000_000L);
        require(quotes.focusedProduct==quotes.selectedProduct&&quotes.sheetTarget==0,"X dismissal restores product focus");
        require(quotes.targetAt(50,220,start+300_000_000L)==NONE,"closing sheet still blocks click-through");
        quotes.updateSheet(start+500_000_000L);
        require(!quotes.sheetVisible()&&quotes.targetAt(50,220,start+500_000_000L)==Q_BASE,"dismissed sheet reveals list hit targets");

        MdbDemos escape=new MdbDemos(null,null,QUOTES,products);escape.selectedProduct=1;escape.focusedProduct=1;escape.sheetProgress=1;
        escape.keyDown(27,start);
        require(escape.focusedProduct==1&&escape.sheetTarget==0,"Escape dismisses and returns focus");
        MdbDemos backdrop=new MdbDemos(null,null,QUOTES,products);backdrop.selectedProduct=2;backdrop.focusedProduct=2;backdrop.sheetProgress=1;
        require(backdrop.targetAt(150,80,start)==Q_BACKDROP,"outside tap hits exposed backdrop");
        backdrop.activate(Q_BACKDROP,start);
        require(backdrop.focusedProduct==2&&backdrop.sheetTarget==0,"backdrop dismissal returns focus");

        MdbDemos reversed=new MdbDemos(null,null,QUOTES,products);reversed.focusedProduct=2;
        reversed.requestSheet(true,start);reversed.updateSheet(start+140_000_000L);
        reversed.requestSheet(false,start+140_000_000L);reversed.updateSheet(start+222_500_000L);
        require(Math.abs(reversed.sheetProgress-.5625f)<.002f,"closing midpoint before reversal");
        reversed.requestSheet(true,start+222_500_000L);reversed.updateSheet(start+283_750_000L);
        require(reversed.sheetProgress>.56f&&reversed.sheetProgress<1&&reversed.sheetTarget==1,"mid-animation reversal continues from current progress");

        Viewport quotesViewport=Viewport.fit(1000,768,432,768);
        float qx=50*quotesViewport.sx+quotesViewport.tx,qy=220*quotesViewport.sy+quotesViewport.ty;
        qx=(qx-quotesViewport.tx)/quotesViewport.sx;qy=(qy-quotesViewport.ty)/quotesViewport.sy;
        require(Math.abs(qx-50)<.001f&&Math.abs(qy-220)<.001f&&quotes.targetAt(qx,qy,start+500_000_000L)==Q_BASE,"Quotes resize round-trip preserves hit geometry");

        MdbDemos dashboard=new MdbDemos(null,null,DASHBOARD,products);
        require(Math.abs(dashboard.pressure(4.65)-9.2f)<.001f&&pressureTenths(dashboard.pressure(4.65))/4>20,"Dashboard enters red band");
        require(Math.abs(dashboard.pressure(6.65)-5.4f)<.001f&&dashboard.pressure(6.65)<dashboard.pressure(4.65),"Dashboard red-band value falls");
        float normal=dashboard.pressure(4.65);dashboard.seconds=4.65;dashboard.lastTimestamp=start;
        dashboard.toggleMode(start);
        require(dashboard.testMode&&Math.abs(dashboard.pressure(dashboard.seconds)-normal)<.001f,"Mode toggle preserves current pressure");
        Viewport dashViewport=Viewport.fit(1000,600,800,480);
        float dx=138*dashViewport.sx+dashViewport.tx,dy=432*dashViewport.sy+dashViewport.ty;
        dx=(dx-dashViewport.tx)/dashViewport.sx;dy=(dy-dashViewport.ty)/dashViewport.sy;
        require(dashboard.targetAt(dx,dy,start)==D_PAUSE,"Dashboard resized button hit geometry");
        MdbDemos history=new MdbDemos(null,null,DASHBOARD,products);history.advanceClock(start);history.advanceClock(31_000_000_000L);
        require(Math.abs(history.seconds-30)<.001,"Dashboard clock advances to history window");
        float[] savedHistory=history.history.clone();history.paused=true;history.advanceClock(32_000_000_000L);
        require(Math.abs(history.seconds-30)<.001&&java.util.Arrays.equals(savedHistory,history.history),"pause stops dashboard clock and history");
        history.activate(D_PAUSE,32_000_000_000L);history.advanceClock(32_500_000_000L);
        require(!history.paused&&Math.abs(history.seconds-30.5)<.001,"resume continues dashboard time");

        MdbDemos gallery=new MdbDemos(null,null,GALLERY,products);gallery.clipEnabled=true;gallery.seconds=1.75;gallery.lastTimestamp=start;
        int clipOn=gallery.targetAt(700,20,start),pauseOn=gallery.targetAt(850,20,start);gallery.clipEnabled=false;
        require(clipOn==G_CLIP&&pauseOn==G_PAUSE&&gallery.targetAt(700,20,start)==clipOn&&gallery.targetAt(850,20,start)==pauseOn,"clip-off leaves Gallery controls in place");
        gallery.clipEnabled=true;gallery.activate(G_PAUSE,start);
        require(gallery.paused&&Math.abs(gallery.seconds-1.75)<.001,"Gallery pause freezes current phase");
        gallery.advanceClock(start+4_000_000_000L);
        require(Math.abs(gallery.seconds-1.75)<.001,"Gallery remains frozen while paused");
        gallery.activate(G_PAUSE,start+4_000_000_000L);gallery.advanceClock(start+4_500_000_000L);
        require(!gallery.paused&&Math.abs(gallery.seconds-2.25)<.001,"Gallery resumes from frozen phase");
        require(Math.abs(galleryRadius(2)-.5f)<.001f&&Math.abs(galleryRadius(4))<.001f&&Math.abs(galleryRadius(0))<.001f,"Gallery circle and square cycle geometry");
    }

    public static void main(String[] args)throws Exception{
        if(args.length==1&&args[0].equals("--verify-fixture")){
            Product[] p=readFixture(Path.of("examples/mdb-m4.5/demos/assets/quotes-fixture.txt"));
            float[] expected={1248,542.3f,87.4f,136.8f};for(int i=0;i<4;i++)if(Math.abs(p[i].points[29]-expected[i])>.01f)throw new AssertionError("closing value mismatch: "+p[i].name);
            MdbDemos model=new MdbDemos(null,null,DASHBOARD,p);model.testMode=true;float[] pressure={0,4,6.4f,8,12};
            for(int i=0;i<5;i++){float got=model.pressure(.65+2*i);int lit=pressureTenths(got)/4;if(Math.abs(got-pressure[i])>.001f||lit!=(int)(pressure[i]*2.5f))throw new AssertionError("pressure step mismatch: "+got+"/"+lit);}
            if (pressureTenths(6.36f) != 64 || pressureTenths(6.36f)/4 != 16)
                throw new AssertionError("display and dash thresholds diverge");
            verifyInteractions(p);
            System.out.println("fixture: quote values; dashboard steps, history, mode and hit testing; Quotes dismissal/reversal; Gallery pause/clip/morph passed");return;
        }
        if(args.length<1||args.length>2){System.err.println("usage: MdbDemos gallery|dashboard|quotes [assets-directory]");System.exit(2);}
        int scene=switch(args[0]){case "gallery"->GALLERY;case "dashboard"->DASHBOARD;case "quotes"->QUOTES;default->throw new IllegalArgumentException("unknown scene: "+args[0]);};
        Path assets=Path.of(args.length==2?args[1]:"examples/mdb-m4.5/demos/assets");
        byte[] png=Files.readAllBytes(assets.resolve("pixel-landscape.png")); Product[] products=readFixture(assets.resolve("quotes-fixture.txt"));
        int width=scene==GALLERY?960:(scene==DASHBOARD?800:432),height=scene==GALLERY?600:(scene==DASHBOARD?480:768);
        String title="MDB "+(scene==GALLERY?"Drawing Gallery":scene==DASHBOARD?"Embedded Dashboard":"Quotes")+" · Java";
        long caps=MdbSession.CAP_OWNED_WINDOW|MdbSession.CAP_CPU|MdbSession.CAP_SKIA|MdbSession.CAP_PNG_IMAGE|
            MdbSession.CAP_TEXT|MdbSession.CAP_POINTER_INPUT|MdbSession.CAP_FRAME_DISCARD|
            MdbSession.CAP_WEIGHTED_TEXT|MdbSession.CAP_FILL_POLYGON;
        try(MdbSession session=MdbRuntime.open(caps,width,height,title);MdbImage image=session.createPngImage(png,0,png.length)){
            MdbDemos demo=new MdbDemos(session,image,scene,products);
            demo.applyCaptureState(System.getenv("MDB_CAPTURE_STATE"));
            System.out.printf("MDB Java %s %dx%d; Esc exits%n",args[0],width,height);
            String limit = System.getenv("MDB_FRAME_LIMIT");
            if (limit != null) {
                demo.frameLimit = Integer.parseInt(limit);
                if (demo.frameLimit < 1 || demo.frameLimit > 1_000_000)
                    throw new IllegalArgumentException("invalid MDB_FRAME_LIMIT");
            }
            session.runFrames(limit == null ? Integer.MAX_VALUE : demo.frameLimit,demo::frame);
        }
    }

    private static Product[] readFixture(Path file)throws Exception{
        List<String> rows=Files.readAllLines(file);Product[] result=new Product[4];int n=0;
        for(String row:rows){if(row.isBlank()||row.startsWith("#"))continue;String[] fields=row.split("\\|",-1);if(fields.length!=2||n>=4)throw new IllegalArgumentException("invalid quote fixture row");
            String[] values=fields[1].split(",",-1);if(values.length!=30)throw new IllegalArgumentException("quote series must contain 30 values");
            float[] points=new float[30];for(int i=0;i<30;i++)points[i]=Float.parseFloat(values[i]);result[n++]=new Product(fields[0],points);}
        if(n!=4)throw new IllegalArgumentException("quote fixture needs four products");return result;
    }

    private void frame(){if(closed)return;long now=frameLimit==0 ? System.nanoTime() : 1_000_000_000L + frameIndex++ * 1_000_000_000L / 30;advanceClock(now);advanceCaptureSequence(now);SurfaceMetrics m=session.surfaceMetrics();Viewport input=Viewport.fit(m.logicalWidth(),m.logicalHeight(),designWidth(),designHeight());
        for(MdbEvent e:session.drainEvents(64)){handle(e,input,now);if(closed)return;}
        if (input.sx <= 0 || m.scale() <= 0) return;
        Viewport pixels=input.pixels(m.scale());
        try(MdbFrame f=session.acquireFrame()){
            f.clear(scene==DASHBOARD?DARK:PAPER);f.save();f.translate(pixels.tx,pixels.ty);f.scale(pixels.sx,pixels.sy);
            f.clipRect(0,0,designWidth(),designHeight());
            if(scene==GALLERY)drawGallery(f);else if(scene==DASHBOARD)drawDashboard(f);else drawQuotes(f,now);
            f.restore();f.present();
        }
    }
    private float designWidth(){return scene==GALLERY?960:(scene==DASHBOARD?800:432);}
    private float designHeight(){return scene==GALLERY?600:(scene==DASHBOARD?480:768);}
    private void advanceClock(long now){if(lastTimestamp!=0&&now>=lastTimestamp&&!paused&&!captureFreeze)seconds+=(now-lastTimestamp)/1_000_000_000.0;lastTimestamp=now;if(scene==DASHBOARD)samplePressure();}
    private void applyCaptureState(String state) {
        if (state == null) return;
        captureFreeze = !"1".equals(System.getenv("MDB_CAPTURE_LIVE"));
        String sequence = System.getenv("MDB_CAPTURE_SEQUENCE");
        if (sequence != null) {
            if (sequence.equals("dashboard") && scene == DASHBOARD) captureSequence = 1;
            else if (sequence.equals("quotes") && scene == QUOTES) captureSequence = 2;
            else throw new IllegalArgumentException("unsupported MDB_CAPTURE_SEQUENCE="+sequence+" for scene "+scene);
        }
        switch (state) {
            case "quotes-list" -> { focusedProduct=0; selectedProduct=-1; }
            case "quotes-coffee-mid" -> { focusedProduct=0; selectedProduct=0; sheetProgress=.75f; }
            case "quotes-coffee-open" -> { focusedProduct=0; selectedProduct=0; sheetProgress=1; }
            case "quotes-cocoa-open" -> { focusedProduct=1; selectedProduct=1; sheetProgress=1; }
            case "dashboard-33" -> seconds=33;
            case "dashboard-0" -> { seconds=0; paused=false; testMode=false; modeStart=0; modePressure=0; }
            case "dashboard-paused" -> { seconds=33; paused=true; }
            case "dashboard-reset-paused" -> paused=true;
            case "gallery-0" -> seconds=0;
            case "gallery-1" -> seconds=1;
            case "gallery-2", "gallery-clip-off" -> seconds=2;
            case "gallery-4" -> seconds=0;
            default -> throw new IllegalArgumentException("unknown MDB_CAPTURE_STATE="+state);
        }
        if (state.equals("gallery-clip-off")) clipEnabled=false;
    }
    private void handle(MdbEvent e,Viewport viewport,long now){
        if(e.type==MdbEvent.QUIT){close();return;}
        if(e.type==MdbEvent.POINTER_MOVE||e.type==MdbEvent.POINTER_DOWN||e.type==MdbEvent.POINTER_UP){if (viewport.sx <= 0) {pressedTarget=NONE;return;} pointerX=(e.x-viewport.tx)/viewport.sx;pointerY=(e.y-viewport.ty)/viewport.sy;pointerValid=true;}
        if(e.type==MdbEvent.POINTER_DOWN&&e.button==1){
            pressedTarget=targetAt(pointerX,pointerY,now);
            pressedPointer=e.pointerId;
        }
        if(e.type==MdbEvent.POINTER_UP&&e.pointerId==pressedPointer){int target=targetAt(pointerX,pointerY,now);if(e.button==1&&target==pressedTarget)activate(target,now);pressedTarget=NONE;}
        if(e.type==MdbEvent.POINTER_CANCEL||e.type==MdbEvent.FOCUS)pressedTarget=NONE;
        if(e.type==MdbEvent.FOCUS || (e.type==MdbEvent.KEY_UP && e.keyCode==heldKey)) heldKey=0;
        if(e.type==MdbEvent.KEY_DOWN && e.keyCode!=heldKey){
            heldKey=e.keyCode;
            keyDown(e.keyCode,now);
        }
    }
    private void keyDown(int key,long now){if(key==27){if(scene==QUOTES&&sheetVisible()){focusedProduct=selectedProduct;requestSheet(false,now);}else close();return;}
        if(scene==GALLERY&&(key=='c'||key=='C')){clipEnabled=!clipEnabled;return;}
        if((scene==GALLERY||scene==DASHBOARD)&&key==32){advanceClock(now);paused=!paused;return;}
        if(scene==DASHBOARD&&(key=='m'||key=='M')){toggleMode(now);return;}
        if(scene==DASHBOARD&&(key=='r'||key=='R')){resetDashboard(now);return;}
        if(scene==QUOTES&&!sheetVisible()&&(key==38||key==1073741906)){focusedProduct=(focusedProduct+3)%4;return;}
        if(scene==QUOTES&&!sheetVisible()&&(key==40||key==1073741905)){focusedProduct=(focusedProduct+1)%4;return;}
        if(scene==QUOTES&&(key==13||key==32)&&!sheetVisible()){selectedProduct=focusedProduct;requestSheet(true,now);return;}
        if(scene==QUOTES&&key==13&&sheetVisible()){focusedProduct=selectedProduct;requestSheet(false,now);}}
    private void activate(int target,long now){switch(target){case G_CLIP->clipEnabled=!clipEnabled;case G_PAUSE,D_PAUSE->{advanceClock(now);paused=!paused;}case D_MODE->toggleMode(now);case D_RESET->{resetDashboard(now);}case Q_CLOSE,Q_BACKDROP->{focusedProduct=selectedProduct;requestSheet(false,now);}default->{if(target>=Q_BASE&&target<Q_BASE+4){selectedProduct=target-Q_BASE;focusedProduct=selectedProduct;requestSheet(true,now);}}}}
    private void advanceCaptureSequence(long now) {
        if (captureSequence == 0) return;
        if (captureSequenceStarted == 0) { captureSequenceStarted = now; return; }
        double elapsed=(now-captureSequenceStarted)/1_000_000_000.0;
        if (captureSequence == 1) {
            if (captureSequenceStep == 0 && elapsed >= 5.5) { activate(D_PAUSE,now); captureSequenceStep=1; }
            else if (captureSequenceStep == 1 && elapsed >= 6.6) { activate(D_PAUSE,now); captureSequenceStep=2; }
            else if (captureSequenceStep == 2 && elapsed >= 8.8) { activate(D_PAUSE,now); captureSequenceStep=3; }
            else if (captureSequenceStep == 3 && elapsed >= 9.1) { activate(D_RESET,now); captureSequenceStep=4; }
        } else if (captureSequence == 2) {
            if (captureSequenceStep == 0 && elapsed >= 3.0) { activate(Q_BACKDROP,now); captureSequenceStep=1; }
            else if (captureSequenceStep == 1 && elapsed >= 4.2) { activate(Q_BASE+1,now); captureSequenceStep=2; }
        }
    }
    private int targetAt(float x,float y,long now){if(scene==GALLERY){if(inside(x,y,686,12,128,48))return G_CLIP;if(inside(x,y,826,12,108,48))return G_PAUSE;}
        if(scene==DASHBOARD){if(inside(x,y,12,398,252,68))return D_PAUSE;if(inside(x,y,274,398,252,68))return D_MODE;if(inside(x,y,536,398,252,68))return D_RESET;}
        if (scene == QUOTES && inside(x,y,0,0,432,768)) {
            updateSheet(now);
            if (sheetVisible()) {
                float top = sheetTop(sheetProgress);
                if (y < top) return Q_BACKDROP;
                if (inside(x,y,372,top+18,48,48)) return Q_CLOSE;
                return NONE;
            }
            for (int i = 0; i < 4; i++)
                if (inside(x,y,12,quoteRowY(i),408,94)) return Q_BASE+i;
        }
        return NONE;
    }
    private void close(){if(closed)return;image.close();session.close();closed=true;}
    private static boolean inside(float x,float y,float l,float t,float w,float h){return x>=l&&y>=t&&x<=l+w&&y<=t+h;}

    private static float ease(float x){return x*x*(3-2*x);}
    private float galleryRadius(){return galleryRadius(seconds);}
    private static float galleryRadius(double time){float p=(float)(time%4);return p<1?.22f*ease(p):p<2?.22f+.28f*ease(p-1):p<3?.5f-.28f*ease(p-2):.22f*(1-ease(p-3));}
    private static final float[] TEST_PRESSURE = {0,4,6.4f,8,12};
    private static final float[] NORMAL_PRESSURE = {3.2f,6.4f,9.2f,5.4f,1.8f};
    private float pressure(double time){float[] seq=testMode?TEST_PRESSURE:NORMAL_PRESSURE;time-=modeStart;if(time<=0)return modePressure;int step=(int)Math.floor(time/2);float phase=(float)(time%2);float from=step==0?modePressure:seq[(step-1)%5],to=seq[step%5];return phase>=.65f?to:from+(to-from)*ease(phase/.65f);}
    private void samplePressure() {
        long current = (long)(seconds*2);
        if (current-lastSample >= HISTORY_SAMPLES) lastSample = current-HISTORY_SAMPLES;
        while (lastSample < current) {
            long sample = ++lastSample;
            history[(int)(sample%HISTORY_SAMPLES)] = pressure(sample/2.0);
        }
    }

    private void toggleMode(long now) {
        advanceClock(now);
        modePressure = pressure(seconds);
        modeStart = seconds;
        testMode = !testMode;
    }

    private void resetDashboard(long now) {
        seconds = 0;
        lastTimestamp = now;
        modeStart = 0;
        modePressure = 0;
        lastSample = 0;
        java.util.Arrays.fill(history, 0);
    }

    private static float slow(double time,float[] values){int step=(int)Math.floor(time/5);float p=(float)Math.min(1,time%5);return values[step%values.length]+(values[(step+1)%values.length]-values[step%values.length])*ease(p);}
    private void updateSheet(long now){if(!sheetAnimating)return;float p=Math.min(1,(float)(now-sheetStarted)/sheetDuration);float q=sheetTarget>sheetFrom?1-(1-p)*(1-p):p*p;sheetProgress=sheetFrom+(sheetTarget-sheetFrom)*q;if(p>=1){sheetProgress=sheetTarget;sheetAnimating=false;}}
    private boolean sheetVisible(){return sheetProgress>.001f||sheetAnimating;}
    private void requestSheet(boolean open,long now){updateSheet(now);if(open&&selectedProduct<0)selectedProduct=focusedProduct;sheetFrom=sheetProgress;sheetTarget=open?1:0;sheetStarted=now;sheetDuration=(long)((open?280_000_000:220_000_000)*Math.abs(sheetTarget-sheetFrom));sheetAnimating=sheetDuration>0;if(!sheetAnimating)sheetProgress=sheetTarget;}

    private void drawGallery(MdbFrame f) {
        float phase = (float)(seconds % 4), radius = galleryRadius();
        rect(f,0,0,960,600,PAPER);
        bold(f,"Drawing Gallery",26,30,22,NAVY);
        round(f,686,12,128,48,16,clipEnabled?NAVY:MUTED);
        label(f,clipEnabled?"Clip: On":"Clip: Off",704,42,15,WHITE);
        round(f,826,12,108,48,16,paused?GOLD:CORAL);
        label(f,paused?"Resume":"Pause",846,42,15,NAVY);
        round(f,24,82,912,360,15,NAVY);
        if(clipEnabled){f.save();f.clipRect(24,82,912,360);}
        bold(f,"Magic",56,158,62,WHITE);bold(f,"Doodle",56,220,62,GOLD);bold(f,"Board",56,282,62,WHITE);
        round(f,58,316,214,14,7,CORAL);round(f,58,344,166,10,5,MINT);
        f.fillPolygon(new float[]{278,355,324,276,370,355},0,3,CORAL);
        circle(f,393,346,18,MINT);
        f.save();f.translate(560,228);f.rotate(-24);round(f,-61,-61,122,122,0,0xDDF1806A);f.restore();
        outlineRoundRect(f,398,166,148,148,20,8,WHITE,NAVY);
        f.save();f.translate(512,251);f.rotate(phase*90);round(f,-78,-78,156,156,radius*156,GOLD);f.restore();
        f.drawImage(image,727,105,142,142);circle(f,641,371,18,MINT);
        f.save();f.clipRect(720,280,216,162);
        for(int band=0;band<3;band++)for(int i=0;i<12;i++){
            double a=Math.toRadians(180+i*90.0/11);float r1=168-band*34,r2=r1-27;
            line(f,890+(float)Math.cos(a)*r1,436+(float)Math.sin(a)*r1,
                890+(float)Math.cos(a)*r2,436+(float)Math.sin(a)*r2,25,
                band==0?MINT:band==1?GOLD:CORAL);
        }
        f.restore();if(clipEnabled)f.restore();
        round(f,24,460,300,122,13,CARD);round(f,336,460,282,122,13,CARD);round(f,630,460,306,122,13,CARD);
        bold(f,"Shapes",42,487,18,NAVY);round(f,43,505,56,56,10,CORAL);circle(f,133,533,28,GOLD);
        f.fillPolygon(new float[]{177,560,205,506,233,560},0,3,MINT);
        bold(f,"Clipping",354,487,18,NAVY);f.save();f.clipRect(359,503,232,63);
        for(int i=-4;i<12;i++)line(f,360+i*22,566,404+i*22,503,7,MINT);f.restore();
        bold(f,"Image",648,487,18,NAVY);f.drawImage(image,741,488,84,84);
    }

    private static int pressureTenths(float value) {
        return (int)Math.floor(Math.min(12, Math.max(0, value))*10 + 0.5f);
    }

    private void drawGauge(MdbFrame f, float value) {
        float cx = 201, cy = 233;
        int tenths = pressureTenths(value);
        int lit = tenths / 4;
        for (int i=0; i<30; i++) {
            int active = i<10 ? MINT : i<20 ? GOLD : CORAL;
            int dim = i<10 ? 0xFF3D716C : i<20 ? 0xFF776643 : 0xFF794842;
            f.save();
            f.translate(cx, cy);
            f.rotate(135 + i*270.0f/29);
            round(f, 144, -5.5f, 24, 11, 4, i<lit ? active : dim);
            f.restore();
        }
        for (int k=0; k<=6; k++) {
            double angle = Math.toRadians(135+k*45);
            label(f, Integer.toString(k*2), cx+(float)Math.cos(angle)*116-7,
                cy+(float)Math.sin(angle)*116+6, 19, WHITE);
        }
        centerBold(f, (tenths/10)+"."+(tenths%10), cx, 251, 76, MINT);
        centerBold(f, "bar", cx, 284, 28, WHITE);
    }

    private void drawDashboard(MdbFrame f) {
        float value=pressure(seconds);rect(f,0,0,800,480,DARK);
        centerBold(f,"Embedded Dashboard",400,38,36,WHITE);rect(f,0,50,800,3,CORAL);
        round(f,404,68,384,73,12,0xFF1B3555);bold(f,"Temperature",423,114,24,WHITE);
        line(f,623,82,623,127,2,0xFF8BC4E8);
        boldRight(f,String.format(java.util.Locale.US,"%.0f °C",slow(seconds,new float[]{22,24,26,29,27,25,23})),770,121,38,GOLD);
        round(f,404,151,384,73,12,0xFF1B3555);bold(f,"Load",423,197,24,WHITE);
        line(f,623,165,623,210,2,0xFF8BC4E8);
        boldRight(f,String.format(java.util.Locale.US,"%.0f %%",slow(seconds,new float[]{18,34,48,62,55,30,22})),770,204,38,MINT);
        round(f,404,235,384,137,12,0xFF1B3555);bold(f,"Last 30 s",422,263,21,WHITE);
        f.save();f.clipRect(422,277,348,78);for(int i=0;i<=4;i++)line(f,422,277+i*19.5f,770,277+i*19.5f,1,0x334F7294);
        long first=Math.max(0,lastSample-(HISTORY_SAMPLES-1));
        float[] xy=new float[HISTORY_SAMPLES*2+4];int n=0;xy[n++]=422;xy[n++]=355;
        for(long tick=first;tick<=lastSample;tick++){
            xy[n++]=422+(tick-first)*348.0f/60;
            xy[n++]=355-history[(int)(tick%HISTORY_SAMPLES)]*6.5f;
        }
        xy[n++]=422+(lastSample-first)*348.0f/60;xy[n++]=355;
        if(n>=6)f.fillPolygon(xy,0,n/2,0x9935D6B3);
        for(long tick=first+1;tick<=lastSample;tick++){
            float x1=422+(tick-1-first)*348.0f/60,x2=422+(tick-first)*348.0f/60;
            float y1=355-history[(int)((tick-1)%HISTORY_SAMPLES)]*6.5f;
            float y2=355-history[(int)(tick%HISTORY_SAMPLES)]*6.5f;
            line(f,x1,y1,x2,y2,2.5f,MINT);
        }
        f.restore();line(f,422,355,770,355,2,PALE);line(f,422,277,422,355,2,PALE);
        drawGauge(f,value);
        round(f,12,398,252,68,12,CORAL);round(f,274,398,252,68,12,GOLD);round(f,536,398,252,68,12,MINT);
        centerBold(f,paused?"Resume":"Pause",138,442,31,WHITE);
        centerBold(f,"Mode",400,432,29,NAVY);center(f,testMode?"Test":"Normal",400,454,14,NAVY);
        centerBold(f,"Reset",662,442,31,NAVY);
    }

    private static float change(Product p,int start){return (p.points[29]-p.points[start])*100/p.points[start];}
    private static float low(Product p){float v=p.points[0];for(float x:p.points)v=Math.min(v,x);return v;}
    private static float high(Product p){float v=p.points[0];for(float x:p.points)v=Math.max(v,x);return v;}
    private static String money(float v){long whole=(long)Math.floor(v),cents=Math.round((v-whole)*100);return String.format(java.util.Locale.US,"R$%,d.%02d",whole,cents);}
    private static void spark(MdbFrame f,Product p,float x,float y,float w,float h,int start,int color){float lo=p.points[start],hi=lo;for(int i=start;i<30;i++){lo=Math.min(lo,p.points[i]);hi=Math.max(hi,p.points[i]);}if(hi-lo<.01f)hi=lo+1;for(int i=start+1;i<30;i++){float x1=x+(i-start-1)*w/(29-start),x2=x+(i-start)*w/(29-start),y1=y+h-(p.points[i-1]-lo)*h/(hi-lo),y2=y+h-(p.points[i]-lo)*h/(hi-lo);line(f,x1,y1,x2,y2,2.2f,color);}}
    private static void sparkArea(MdbFrame f,Product p,float x,float y,float w,float h,int start,int areaColor){
        float lo=p.points[start],hi=lo;for(int i=start;i<30;i++){lo=Math.min(lo,p.points[i]);hi=Math.max(hi,p.points[i]);}if(hi-lo<.01f)hi=lo+1;
        float[] xy=new float[(30-start+2)*2];int n=0;xy[n++]=x;xy[n++]=y+h;
        for(int i=start;i<30;i++){xy[n++]=x+(i-start)*w/(29-start);xy[n++]=y+h-(p.points[i]-lo)*h/(hi-lo);}
        xy[n++]=x+w;xy[n++]=y+h;f.fillPolygon(xy,0,n/2,areaColor);
        for(int i=start+1;i<30;i++){float x1=x+(i-start-1)*w/(29-start),x2=x+(i-start)*w/(29-start),y1=y+h-(p.points[i-1]-lo)*h/(hi-lo),y2=y+h-(p.points[i]-lo)*h/(hi-lo);line(f,x1,y1,x2,y2,2.7f,NAVY);}
    }
    private static final int[] PRODUCT_TILE = {GOLD, CORAL, GOLD, MINT};
    private static final int[] PRODUCT_INK = {0xFF6B3F23, 0xFF793821, 0xFF217153, 0xFF217153};

    private static void productIcon(MdbFrame f, int item, float x, float y) {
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

    private static float quoteRowY(int item) { return 194 + 107*item; }
    private static float sheetTop(float progress) { return 768 - 652.8f*progress; }

    private void quoteChange(MdbFrame f, float value, float right, float y,
                             float height, float size) {
        String text = String.format(java.util.Locale.US, "%+.2f%%", value);
        float advance = session.measureText(text, "Roboto", size, 700);
        round(f, right-advance-20, y, advance+20, height, height/2,
            value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
        bold(f, text, right-advance-10, y+(height+size)/2-2, size,
            value >= 0 ? GREEN : RED);
    }

    private void drawQuotesList(MdbFrame f) {
        rect(f, 0, 0, 432, 768, PAPER);
        round(f, 24, 39, 56, 25, 9, GOLD);
        circle(f, 41, 29, 10, GREEN);
        circle(f, 63, 26, 12, GREEN);
        bold(f, "Quotes", 24, 128, 46, NAVY);
        bold(f, "Last 7 days", 24, 163, 24, NAVY);
        for (int i=0; i<4; i++) {
            Product item = products[i];
            float y = quoteRowY(i);
            float delta = change(item, 23);
            String price = money(item.points[29]);
            if (focusedProduct == i) round(f, 12, y, 408, 94, 13, NAVY);
            round(f, 14, y+2, 404, 90, 11, CARD);
            productIcon(f, i, 24, y+19);
            bold(f, item.name, 91, y+55, 22, NAVY);
            spark(f, item, 187, y+34, 75, 32, 23, delta >= 0 ? GREEN : RED);
            bold(f, price, 408-session.measureText(price,"Roboto",20,700), y+38, 20, NAVY);
            quoteChange(f, delta, 408, y+49, 27, 16);
        }
        label(f, "Simulated data", 20, 744, 14, NAVY);
    }

    private void drawQuoteSheet(MdbFrame f, long now) {
        updateSheet(now);
        float p = sheetProgress;
        if (p <= 0) return;
        float top = sheetTop(p);
        rect(f, 0, 0, 432, 768, (Math.round(107*p)<<24)|0x00142743);
        for (int layer=6; layer>0; layer--) {
            int alpha = Math.round(p*(5+layer*4));
            round(f, 0, top-layer, 432, 676.8f, 24, (alpha<<24)|0x00142743);
        }

        Product item = products[selectedProduct];
        float delta = change(item, 0);
        f.save();
        f.clipRect(0, top, 432, 768-top);
        f.translate(0, top);
        round(f, 0, 0, 432, 676.8f, 24, PAPER);
        round(f, 183, 16, 66, 6, 3, 0xFFBDB7AD);
        circle(f, 396, 42, 20, 0xFFECE6DB);
        line(f, 389, 35, 403, 49, 2, NAVY);
        line(f, 403, 35, 389, 49, 2, NAVY);
        productIcon(f, selectedProduct, 24, 58);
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

    private void drawQuotes(MdbFrame f,long now){drawQuotesList(f);if(sheetVisible())drawQuoteSheet(f,now);}

    private static void rect(MdbFrame f,float x,float y,float w,float h,int c){f.drawRoundRect(x,y,w,h,0,c);}
    private static void round(MdbFrame f,float x,float y,float w,float h,float r,int c){f.drawRoundRect(x,y,w,h,r,c);}
    private static void circle(MdbFrame f,float x,float y,float r,int c){f.drawRoundRect(x-r,y-r,r*2,r*2,r,c);}
    private static void line(MdbFrame f,float x1,float y1,float x2,float y2,float width,int c){f.drawLine(x1,y1,x2,y2,width,c);}
    private static void outlineRoundRect(MdbFrame f,float x,float y,float w,float h,
                                         float r,float width,int c,int background){
        float half=width*0.5f;
        round(f,x-half,y-half,w+width,h+width,r+half,c);
        round(f,x+half,y+half,w-width,h-width,Math.max(0,r-half),background);
    }
    private static void label(MdbFrame f,String s,float x,float baseline,float size,int c){f.drawLabel(s,x,baseline,size,c);}
    private static void center(MdbFrame f,String s,float x,float baseline,float size,int c){label(f,s,x-f.measureText(s,size)/2,baseline,size,c);}
    private static void bold(MdbFrame f,String s,float x,float baseline,float size,int c){f.drawText(s,x,baseline,"Roboto",size,700,c);}
    private void centerBold(MdbFrame f,String s,float x,float baseline,float size,int c){bold(f,s,x-session.measureText(s,"Roboto",size,700)/2,baseline,size,c);}
    private void boldRight(MdbFrame f,String s,float right,float baseline,float size,int c){bold(f,s,right-session.measureText(s,"Roboto",size,700),baseline,size,c);}

    private record Viewport(float sx,float sy,float tx,float ty){
        static Viewport fit(float w,float h,float dw,float dh){float s=Math.min(w/dw,h/dh);return new Viewport(s,s,(w-dw*s)/2,(h-dh*s)/2);}
        Viewport pixels(float scale){return new Viewport(sx*scale,sy*scale,tx*scale,ty*scale);}
    }
}
