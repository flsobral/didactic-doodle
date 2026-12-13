/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbFrame;
import static com.totalcross.mdb.demo.MdbDemos.*;

final class Dashboard {
    private final MdbDemos d;

    Dashboard(MdbDemos demo) { d = demo; }

    static final float[] TEST_PRESSURE = {0,4,6.4f,8,12};
    static final float[] NORMAL_PRESSURE = {3.2f,6.4f,9.2f,5.4f,1.8f};
    float pressure(double time){float[] seq=d.testMode?TEST_PRESSURE:NORMAL_PRESSURE;time-=d.modeStart;if(time<=0)return d.modePressure;int step=(int)Math.floor(time/2);float phase=(float)(time%2);float from=step==0?d.modePressure:seq[(step-1)%5],to=seq[step%5];return phase>=.65f?to:from+(to-from)*ease(phase/.65f);}
    void samplePressure() {
        long current = (long)(d.seconds*2);
        if (current-d.lastSample >= HISTORY_SAMPLES) d.lastSample = current-HISTORY_SAMPLES;
        while (d.lastSample < current) {
            long sample = ++d.lastSample;
            d.history[(int)(sample%HISTORY_SAMPLES)] = pressure(sample/2.0);
        }
    }

    void toggleMode(long now) {
        d.advanceClock(now);
        d.modePressure = pressure(d.seconds);
        d.modeStart = d.seconds;
        d.testMode = !d.testMode;
    }

    void resetDashboard(long now) {
        d.seconds = 0;
        d.lastTimestamp = now;
        d.modeStart = 0;
        d.modePressure = 0;
        d.lastSample = 0;
        java.util.Arrays.fill(d.history, 0);
    }

    static float slow(double time,float[] values){int step=(int)Math.floor(time/5);float p=(float)Math.min(1,time%5);return values[step%values.length]+(values[(step+1)%values.length]-values[step%values.length])*ease(p);}

    int targetAt(float x,float y) {
        if (inside(x,y,12,398,252,68)) return D_PAUSE;
        if (inside(x,y,274,398,252,68)) return D_MODE;
        if (inside(x,y,536,398,252,68)) return D_RESET;
        return NONE;
    }

    static int pressureTenths(float value) {
        return (int)Math.floor(Math.min(12, Math.max(0, value))*10 + 0.5f);
    }

    void drawGauge(MdbFrame f, float value) {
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
        d.centerBold(f, (tenths/10)+"."+(tenths%10), cx, 251, 76, MINT);
        d.centerBold(f, "bar", cx, 284, 28, WHITE);
    }

    void drawDashboard(MdbFrame f) {
        float value=pressure(d.seconds);rect(f,0,0,800,480,DARK);
        d.centerBold(f,"Embedded Dashboard",400,38,36,WHITE);rect(f,0,50,800,3,CORAL);
        round(f,404,68,384,73,12,0xFF1B3555);bold(f,"Temperature",423,114,24,WHITE);
        line(f,623,82,623,127,2,0xFF8BC4E8);
        d.boldRight(f,String.format(java.util.Locale.US,"%.0f °C",slow(d.seconds,new float[]{22,24,26,29,27,25,23})),770,121,38,GOLD);
        round(f,404,151,384,73,12,0xFF1B3555);bold(f,"Load",423,197,24,WHITE);
        line(f,623,165,623,210,2,0xFF8BC4E8);
        d.boldRight(f,String.format(java.util.Locale.US,"%.0f %%",slow(d.seconds,new float[]{18,34,48,62,55,30,22})),770,204,38,MINT);
        round(f,404,235,384,137,12,0xFF1B3555);bold(f,"Last 30 s",422,263,21,WHITE);
        f.save();f.clipRect(422,277,348,78);for(int i=0;i<=4;i++)line(f,422,277+i*19.5f,770,277+i*19.5f,1,0x334F7294);
        long first=Math.max(0,d.lastSample-(HISTORY_SAMPLES-1));
        float[] xy=new float[HISTORY_SAMPLES*2+4];int n=0;xy[n++]=422;xy[n++]=355;
        for(long tick=first;tick<=d.lastSample;tick++){
            xy[n++]=422+(tick-first)*348.0f/60;
            xy[n++]=355-d.history[(int)(tick%HISTORY_SAMPLES)]*6.5f;
        }
        xy[n++]=422+(d.lastSample-first)*348.0f/60;xy[n++]=355;
        if(n>=6)f.fillPolygon(xy,0,n/2,0x9935D6B3);
        for(long tick=first+1;tick<=d.lastSample;tick++){
            float x1=422+(tick-1-first)*348.0f/60,x2=422+(tick-first)*348.0f/60;
            float y1=355-d.history[(int)((tick-1)%HISTORY_SAMPLES)]*6.5f;
            float y2=355-d.history[(int)(tick%HISTORY_SAMPLES)]*6.5f;
            line(f,x1,y1,x2,y2,2.5f,MINT);
        }
        f.restore();line(f,422,355,770,355,2,PALE);line(f,422,277,422,355,2,PALE);
        drawGauge(f,value);
        round(f,12,398,252,68,12,CORAL);round(f,274,398,252,68,12,GOLD);round(f,536,398,252,68,12,MINT);
        d.centerBold(f,d.paused?"Resume":"Pause",138,442,31,WHITE);
        d.centerBold(f,"Mode",400,432,29,NAVY);center(f,d.testMode?"Test":"Normal",400,454,14,NAVY);
        d.centerBold(f,"Reset",662,442,31,NAVY);
    }

    static void verify(Product[] products) {
        final long start=1_000_000_000L;
        MdbDemos dashboard=new MdbDemos(null,null,DASHBOARD,products);
        require(Math.abs(dashboard.dashboardScene.pressure(4.65)-9.2f)<.001f&&pressureTenths(dashboard.dashboardScene.pressure(4.65))/4>20,"Dashboard enters red band");
        require(Math.abs(dashboard.dashboardScene.pressure(6.65)-5.4f)<.001f&&dashboard.dashboardScene.pressure(6.65)<dashboard.dashboardScene.pressure(4.65),"Dashboard red-band value falls");
        float normal=dashboard.dashboardScene.pressure(4.65);dashboard.seconds=4.65;dashboard.lastTimestamp=start;
        dashboard.dashboardScene.toggleMode(start);
        require(dashboard.testMode&&Math.abs(dashboard.dashboardScene.pressure(dashboard.seconds)-normal)<.001f,"Mode toggle preserves current pressure");
        Viewport dashViewport=Viewport.fit(1000,600,800,480);
        float dx=138*dashViewport.sx()+dashViewport.tx(),dy=432*dashViewport.sy()+dashViewport.ty();
        dx=(dx-dashViewport.tx())/dashViewport.sx();dy=(dy-dashViewport.ty())/dashViewport.sy();
        require(dashboard.targetAt(dx,dy,start)==D_PAUSE,"Dashboard resized button hit geometry");
        MdbDemos history=new MdbDemos(null,null,DASHBOARD,products);history.advanceClock(start);history.advanceClock(31_000_000_000L);
        require(Math.abs(history.seconds-30)<.001,"Dashboard clock advances to history window");
        float[] savedHistory=history.history.clone();history.paused=true;history.advanceClock(32_000_000_000L);
        require(Math.abs(history.seconds-30)<.001&&java.util.Arrays.equals(savedHistory,history.history),"pause stops dashboard clock and history");
        history.activate(D_PAUSE,32_000_000_000L);history.advanceClock(32_500_000_000L);
        require(!history.paused&&Math.abs(history.seconds-30.5)<.001,"resume continues dashboard time");
    }
}
