using System;
using UnityEngine;
using static CityPopulation;
using static Pottery;

public partial class DhakaLife
{
    CityPopulation population;
    int watched = -1;
    bool heat, follow, dragging;
    float magnification = 1;
    Vector2 centre = new Vector2(.5f,.5f);
    const int Pixels=768;
    Texture2D liveLayer, residential;
    readonly Color32[] marks=new Color32[Pixels*Pixels];
    static readonly int[] tones={0x175d58,0x526f95,0x754cc2,0xd46b26,0xc93c78,0x168963,0x0264d3,0xa72e2a};
    static readonly string[] labels={"At home","Sleeping","At school","Working","Shopping","Socialising","Travelling","Eating"};
    int drawnAt=-1, drawnPerson=-1;
    Vector2 drawnCentre;
    float drawnZoom;

    void WatchNearby(Dhaka.Place area)
    {
        float nearest=float.MaxValue;
        foreach(var p in population.people)
        {
            float score=(p.position-area.Point).sqrMagnitude;
            if(p.activity!=Activity.Travel) score+=700*700;
            if(score<nearest) { nearest=score; watched=p.id; }
        }
        centre=new Vector2(.5f,.5f);
        magnification=1;
        follow=heat=false;
    }

    Vector2 MapPoint(Vector2 world) => (city.UV(world)-centre)*magnification+Vector2.one*.5f;
    void Mark(Vector2 v,int radius,Color32 tint)
    {
        int x=Mathf.RoundToInt(v.x*(Pixels-1)), y=Mathf.RoundToInt((1-v.y)*(Pixels-1));
        if(x<radius || y<radius || x>=Pixels-radius || y>=Pixels-radius) return;
        for(int a=-radius;a<=radius;a++)
            for(int b=-radius;b<=radius;b++)
                if(a*a+b*b<=radius*radius) marks[(y+a)*Pixels+x+b]=tint;
    }

    void Trace(Route route)
    {
        if(route==null) return;
        Vector2 last=MapPoint(city.Nodes[route.nodes[0]]);
        foreach(int node in route.nodes)
        {
            Vector2 next=MapPoint(city.Nodes[node]);
            int n=Mathf.CeilToInt(Vector2.Distance(last,next)*Pixels);
            for(int j=1;j<=n;j++) Mark(Vector2.Lerp(last,next,(float)j/n),2,C(ink));
            last=next;
        }
        Mark(last,6,C(cream));
        Mark(last,4,C(coral));
    }

    void PaintPopulation(Citizen chosen)
    {
        if(drawnAt==population.Clock && drawnCentre==centre && drawnPerson==watched && drawnZoom==magnification) return;
        if(!liveLayer) liveLayer=new Texture2D(Pixels,Pixels,TextureFormat.RGBA32,false);
        drawnAt=population.Clock;
        drawnCentre=centre;
        drawnPerson=watched;
        drawnZoom=magnification;
        Array.Clear(marks,0,marks.Length);
        foreach(var p in population.people)
        {
            bool moving=p.activity==Activity.Travel;
            int r=magnification>4?4:magnification>1.6f?2:1;
            Mark(MapPoint(p.position),moving?r+1:r,C(tones[(int)p.activity],(byte)(p.Outside?232:135)));
        }
        Trace(chosen.first.route);
        Trace(chosen.second.route);
        Mark(MapPoint(chosen.home),7,C(cream));
        Mark(MapPoint(chosen.home),5,C(teal));
        liveLayer.SetPixels32(marks);
        liveLayer.Apply(false);
    }

    Texture2D DensityOverlay()
    {
        if(residential) return residential;
        const int n=384;
        residential=new Texture2D(n,n,TextureFormat.RGBA32,false);
        var grid=population.density;
        var colors=new Color32[n*n];
        for(int j=0;j<n;j++) for(int i=0;i<n;i++)
        {
            var v=new Vector2((i+.5f)/n-.46f,(j+.5f)/n-.435f)*32000;
            if(v.x<grid.x-grid.dx*.5f || v.y<grid.z-grid.dz*.5f ||
                v.x>grid.x+(grid.width-.5f)*grid.dx || v.y>grid.z+(grid.height-.5f)*grid.dz) continue;
            float t=grid.Density(v)/33200f;
            colors[(n-j-1)*n+i]=t<.5f?Color.Lerp(C(0x178477,45),C(gold,182),t*2):
                Color.Lerp(C(gold,182),C(0xb5214d,235),t*2-1);
        }
        residential.SetPixels32(colors);
        residential.Apply(false,true);
        return residential;
    }

    static string When(int minute) => $"{minute/60%24:00}:{minute%60:00}";
    void CityLifePanel()
    {
        if(watched<0) WatchNearby(away??city.home);
        float x=(W-1210)/2,y=(H-792)/2;
        Card(R(x,y,1210,792));
        Label(R(x+27,y+15,234,45),"Life across Dhaka",28);
        if(Button(R(x+272,y+20,134,38),"Daily routines",!heat,16)) heat=false;
        if(Button(R(x+412,y+20,144,38),"Home density",heat,16)) heat=true;
        if(Button(R(x+1117,y+20,68,38),"Close",false,16)) ClosePanel();
        int minute=home.clock%1440;
        string day=new[]{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"}[home.clock/1440%7];
        Label(R(x+725,y+15,151,45),day+"   "+When(minute),23,ink,true);
        for(int i=0;i<4;i++)
        {
            int rate=new[]{0,1,3,8}[i];
            if(Button(R(x+886+i*51,y+20,46,38),rate==0?"II":rate+"x",speed==rate,17)) speed=rate;
        }
        var box=R(x+25,y+76,650,650);
        var selected=population.people[watched];
        if(follow) centre=city.UV(selected.position);
        if(box.Contains(pointer))
        {
            if(input.type==EventType.ScrollWheel)
            {
                var offset=(pointer-box.center)/box.width;
                float before=magnification;
                if(before>=15.99f && input.delta.y<0)
                {
                    EnterStreet(city.World(centre+offset/before));
                    input.Use();
                    return;
                }
                magnification=Mathf.Clamp(before*Mathf.Exp(-input.delta.y*.09f),1,16);
                centre+=offset*(1/before-1/magnification);
                follow=false;
                input.Use();
            }
            if(input.type==EventType.MouseDown && input.clickCount==2)
            {
                EnterStreet(city.World(centre+(pointer-box.center)/(box.width*magnification)));
                input.Use();
                return;
            }
            if(input.type==EventType.MouseDown) dragging=false;
            if(input.type==EventType.MouseDrag)
            {
                dragging=true;
                centre-=input.delta/(box.width*magnification);
                follow=false;
                input.Use();
            }
            if(input.type==EventType.MouseUp && !dragging && input.button==0)
            {
                float best=22*22;
                foreach(var p in population.people)
                {
                    float dist=(box.position+MapPoint(p.position)*box.width-pointer).sqrMagnitude;
                    if(dist<best) { best=dist; watched=p.id; selected=p; follow=false; }
                }
                input.Use();
            }
        }
        float edge=.5f/magnification;
        centre=new Vector2(Mathf.Clamp(centre.x,edge,1-edge),Mathf.Clamp(centre.y,edge,1-edge));
        var uv=R(centre.x-edge,1-centre.y-edge,2*edge,2*edge);
        GUI.DrawTextureWithTexCoords(box,map,uv);
        if(heat) GUI.DrawTextureWithTexCoords(box,DensityOverlay(),uv);
        else
        {
            if(input.type==EventType.Repaint) PaintPopulation(selected);
            if(liveLayer) GUI.DrawTexture(box,liveLayer);
        }
        var marker=box.position+MapPoint(selected.position)*box.width;
        if(box.Contains(marker))
        {
            Dot(marker.x,marker.y,22,ink);
            Dot(marker.x,marker.y,16,gold);
            Dot(marker.x,marker.y,7,ink);
        }
        if(Button(R(x+570,y+20,42,38),"-")) magnification=Mathf.Max(1,magnification/2);
        if(Button(R(x+618,y+20,42,38),magnification>=16?"3D":"+"))
        {
            if(magnification>=16) EnterStreet(city.World(centre));
            else magnification=Mathf.Min(16,magnification*2);
        }
        if(Button(R(x+666,y+20,50,38),"Fit",false,16)) { magnification=1; follow=false; }
        if(heat)
        {
            for(int i=0;i<60;i++)
            {
                Color32 c=i<30?Color.Lerp(C(0x178477),C(gold),i/30f):Color.Lerp(C(gold),C(0xb5214d),(i-30)/30f);
                Fill(R(x+28+i*4,y+743,4,13),c.r<<16|c.g<<8|c.b);
            }
            Label(R(x+286,y+732,400,31),"0 to 33,200 residents/km²   ·   WorldPop 2022",16);
        }
        else Label(R(x+26,y+733,650,28),"Select a dot for their day. Drag to pan. Scroll in or double-click anywhere for 3D.",16,ink);
        Label(R(x+26,y+757,660,24),"© OpenStreetMap contributors   ·   ODbL 1.0    /    WorldPop 2022   ·   CC BY 4.0",14,mutedInk);

        x+=704;
        Label(R(x,y+70,490,36),$"{population.people.Length:N0} simulated residents",24);
        Label(R(x,y+106,483,24),$"{population.households:N0} households   ·   150 neighbourhoods",17,mutedInk);
        for(int i=0;i<labels.Length;i++)
        {
            float u=x+i%2*243, v=y+142+i/2*33;
            Dot(u+7,v+14,13,tones[i]);
            Label(R(u+23,v,121,28),labels[i],17);
            Label(R(u+151,v,78,28),population.totals[i].ToString("N0"),18,teal);
        }
        Fill(R(x,y+284,478,2),sand);
        Label(R(x,y+296,304,34),selected.Name+"  ·  "+selected.age,23);
        if(Button(R(x+320,y+297,158,36),follow?"Following":"Follow",follow,16))
        { follow=!follow; if(follow) { magnification=6; heat=false; } }
        Label(R(x,y+333,473,23),$"{selected.district.name}   ·   Household {selected.family}   ·   {labels[(int)selected.activity]}",17,teal);
        Label(R(x,y+362,470,21),$"Home area   ·   {population.density.Density(selected.home):N0} residents/km²",16,mutedInk);
        Label(R(x,y+387,470,21),selected.thana==null?"Outside the two city corporations":
            $"{selected.thana.name} Thana   ·   {selected.thana.population:N0} residents in 2022",16,mutedInk);

        float row=y+427;
        void ActivityRow(int start,string action,string place,bool active)
        {
            Fill(R(x,row,478,53),active?teal:sand,12);
            Label(R(x+13,row,64,53),When(start),17,active?cream:ink);
            Label(R(x+86,row+3,378,24),action,17,active?cream:ink);
            Label(R(x+86,row+26,378,22),place,15,active?cream:mutedInk,false,true);
            row+=59;
        }
        if(selected.nights)
        {
            if(selected.previous.route!=null)
                ActivityRow(0,"Night shift   ·   Back by "+When(selected.previous.End),
                    selected.previous.route.venue.Label,selected.previous.Contains(minute));
            ActivityRow(selected.bed,"Daytime sleep","At home",selected.activity==Activity.Sleeping);
        }
        ActivityRow(selected.wake,"Home   ·   Dinner at "+When(selected.dinner),selected.district.name,
            !selected.Outside && selected.activity!=Activity.Sleeping);
        void Stop(Visit visit)
        {
            if(visit.route==null) return;
            ActivityRow(visit.start,labels[(int)visit.purpose]+"   ·   Back by "+When(visit.End)+(visit.End>1440?" tomorrow":""),
                visit.route.venue.Label,visit.Contains(minute));
        }
        Stop(selected.first);
        Stop(selected.second);
        if(!selected.nights) ActivityRow(selected.bed,"Sleep","At home",selected.activity==Activity.Sleeping);
        if(Button(R(x,y+670,150,37),"Household",false,16))
        {
            int next=(watched+1)%population.people.Length;
            if(population.people[next].family!=selected.family)
            {
                next=watched;
                while(next>0 && population.people[next-1].family==selected.family) next--;
            }
            watched=next; follow=true;
        }
        if(Button(R(x+158,y+670,161,37),"Next traveller",false,16))
        {
            for(int i=1;i<=population.people.Length;i++)
            {
                var p=population.people[(watched+i)%population.people.Length];
                if(p.activity!=Activity.Travel && population.totals[(int)Activity.Travel]>0) continue;
                watched=p.id; follow=true; heat=false; break;
            }
        }
        if(Button(R(x+327,y+670,151,37),"Follow in 3D",true,16)) EnterStreet(selected.position,selected.id);
        Label(R(x,y+720,482,24),$"BBS 2022   ·   {population.population:N0} in Dhaka North and South",15,mutedInk);
        Label(R(x,y+747,484,23),paused?"Paused. Press Space to resume.":"Fictional people and schedules. The game clock runs here.",15,mutedInk);
    }
}
