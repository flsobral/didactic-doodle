/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbFrame;
import static com.totalcross.mdb.demo.MdbDemos.*;

final class Gallery {
    private final MdbDemos d;

    Gallery(MdbDemos demo) { d = demo; }

    float galleryRadius(){return galleryRadius(d.seconds);}
    static float galleryRadius(double time){float p=(float)(time%4);return p<1?.22f*ease(p):p<2?.22f+.28f*ease(p-1):p<3?.5f-.28f*ease(p-2):.22f*(1-ease(p-3));}

    int targetAt(float x,float y) {
        if (inside(x,y,686,12,128,48)) return G_CLIP;
        if (inside(x,y,826,12,108,48)) return G_PAUSE;
        return NONE;
    }

    void drawGallery(MdbFrame f) {
        float phase = (float)(d.seconds % 4), radius = galleryRadius();
        rect(f,0,0,960,600,PAPER);
        bold(f,"Drawing Gallery",26,30,22,NAVY);
        round(f,686,12,128,48,16,d.clipEnabled?NAVY:MUTED);
        label(f,d.clipEnabled?"Clip: On":"Clip: Off",704,42,15,WHITE);
        round(f,826,12,108,48,16,d.paused?GOLD:CORAL);
        label(f,d.paused?"Resume":"Pause",846,42,15,NAVY);
        round(f,24,82,912,360,15,NAVY);
        if(d.clipEnabled){f.save();f.clipRect(24,82,912,360);}
        bold(f,"Magic",56,158,62,WHITE);bold(f,"Doodle",56,220,62,GOLD);bold(f,"Board",56,282,62,WHITE);
        round(f,58,316,214,14,7,CORAL);round(f,58,344,166,10,5,MINT);
        f.fillPolygon(new float[]{278,355,324,276,370,355},0,3,CORAL);
        circle(f,393,346,18,MINT);
        f.save();f.translate(560,228);f.rotate(-24);round(f,-61,-61,122,122,0,0xDDF1806A);f.restore();
        outlineRoundRect(f,398,166,148,148,20,8,WHITE,NAVY);
        f.save();f.translate(512,251);f.rotate(phase*90);round(f,-78,-78,156,156,radius*156,GOLD);f.restore();
        f.drawImage(d.image,727,105,142,142);circle(f,641,371,18,MINT);
        f.save();f.clipRect(720,280,216,162);
        for(int band=0;band<3;band++)for(int i=0;i<12;i++){
            double a=Math.toRadians(180+i*90.0/11);float r1=168-band*34,r2=r1-27;
            line(f,890+(float)Math.cos(a)*r1,436+(float)Math.sin(a)*r1,
                890+(float)Math.cos(a)*r2,436+(float)Math.sin(a)*r2,25,
                band==0?MINT:band==1?GOLD:CORAL);
        }
        f.restore();if(d.clipEnabled)f.restore();
        round(f,24,460,300,122,13,CARD);round(f,336,460,282,122,13,CARD);round(f,630,460,306,122,13,CARD);
        bold(f,"Shapes",42,487,18,NAVY);round(f,43,505,56,56,10,CORAL);circle(f,133,533,28,GOLD);
        f.fillPolygon(new float[]{177,560,205,506,233,560},0,3,MINT);
        bold(f,"Clipping",354,487,18,NAVY);f.save();f.clipRect(359,503,232,63);
        for(int i=-4;i<12;i++)line(f,360+i*22,566,404+i*22,503,7,MINT);f.restore();
        bold(f,"Image",648,487,18,NAVY);f.drawImage(d.image,741,488,84,84);
    }

    static void verify(Product[] products) {
        final long start=1_000_000_000L;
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
}
