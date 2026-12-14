using System.Collections.Generic;
using UnityEngine;
using static StreetPlan;

public partial class DhakaLife
{
    const int night=0x102d33, mint=0x8fe4c6, haze=0xc5dfda, white=0xfffdf4;
    readonly List<Rect> placeLabels=new List<Rect>();
    bool retire;
    void Commuters()
    {
        if(input.type!=EventType.Repaint || streetSize<34 || planning) return;
        float diameter=Mathf.Lerp(6,3,Mathf.InverseLerp(40,630,streetSize));
        foreach(var p in population.people)
        {
            if(p.activity!=CityPopulation.Activity.Travel) continue;
            var pos=Pin(p.current.route.Position(city.Nodes,p.current.Progress(Minute)));
            if(pos.x<0 || pos.x>W || pos.y<0 || pos.y>H) continue;
            Fill(R(pos.x-diameter/2,pos.y-diameter/2,diameter,diameter),0x144e61,diameter/2,181);
        }
    }

    void SearchCity()
    {
        destination=System.Array.IndexOf(city.places,city.District(streetCentre/Units));
        Open(Panel.City);
    }
    void ToggleNetwork()
    {
        retire=false;
        network=!network;
        if(!network) CancelPlan();
    }
    void CancelPlan()
    {
        planning=false;
        departure=-1;
        proposal=null;
    }
    void PickStop(Vector2 point)
    {
        int node=transit.Closest(point);
        if(Vector2.Distance(point,city.Nodes[node])>Mathf.Max(100,streetSize*.7f))
        { Notify("Choose a point closer to a street"); return; }
        if(departure<0) { departure=node; return; }
        proposal=transit.Plan(departure,node);
        if(proposal==null || proposal.Length<300)
        {
            Notify("Choose a connected stop at least 300 m away");
            proposal=null;
        }
    }

    void Bar(float x,float y,float w,float h)
    {
        Fill(R(x,y+4,w,h),night,16,44);
        Fill(R(x,y,w,h),night,16,242);
    }
    bool Action(float x,float y,float w,string label,bool active=false,int size=17)
    {
        var r=R(x,y,w,39);
        Fill(r,active?mint:r.Contains(pointer)?0x407072:0x25474c,10);
        Label(R(x+6,y,w-12,39),label,size,active?night:white,true);
        return Click(r);
    }

    Vector2 Pin(Vector2 metres) => Project(At(metres*Units,.08f));
    void MapLabels()
    {
        if(input.type!=EventType.Repaint) return;
        placeLabels.Clear();
        bool wide=streetSize>50;
        foreach(var place in city.places)
        {
            if(wide?place.kind!="district":place.kind!="landmark") continue;
            if(!wide && streetSize<6) continue;
            var p=Pin(place.Point);
            float w=Mathf.Clamp(20+place.name.Length*8,75,220);
            var box=R(p.x-w*.5f,p.y-31,w,26);
            if(box.y<100 || box.yMax>H-132 || box.x<14 || box.xMax>W-14) continue;
            bool blocked=false;
            foreach(var existing in placeLabels)
                if(existing.Overlaps(box)) { blocked=true; break; }
            if(blocked) continue;
            placeLabels.Add(R(box.x-34,box.y-30,box.width+68,box.height+60));
            Fill(box,night,8,wide?(byte)192:(byte)220);
            Label(box,place.name,16,white,true);
            Dot(p.x,p.y,8,wide?cream:gold);
        }
    }
    void DrawLine(BusLine line,bool draft)
    {
        if(input.type!=EventType.Repaint) return;
        int color=draft?teal:Transit.Colors[line.color];
        Vector2 start=Pin(city.Nodes[line.nodes[0]]),a=start;
        if((network && view.orthographic) || streetSize>30)
        {
            for(int i=1;i<line.nodes.Length;i++)
            {
                var b=Pin(city.Nodes[line.nodes[i]]);
                var v=b-a;
                if(v.sqrMagnitude<9 && i<line.nodes.Length-1) continue;
                if(Mathf.Max(a.x,b.x)>0 && Mathf.Min(a.x,b.x)<W && Mathf.Max(a.y,b.y)>0 && Mathf.Min(a.y,b.y)<H)
                {
                    float angle=Mathf.Atan2(v.y,v.x)*Mathf.Rad2Deg;
                    var mid=(a+b)*.5f;
                    Stroke(mid.x,mid.y,v.magnitude+3,5,angle,color);
                }
                a=b;
            }
            StopMarker(start,color);
            StopMarker(a,color);
        }
        if(!draft && streetSize>11)
        {
            var pos=Pin(BusPoint(line));
            Dot(pos.x,pos.y,22,white);
            Dot(pos.x,pos.y,18,color);
            Label(R(pos.x-10,pos.y-11,20,22),(line.color+1).ToString(),14,white,true);
        }
    }
    void StopMarker(Vector2 p,int color)
    {
        Dot(p.x,p.y,19,white);
        Dot(p.x,p.y,14,color);
        Dot(p.x,p.y,6,white);
    }

    void DrawCityHud()
    {
        Commuters();
        MapLabels();
        foreach(var line in home.lines) DrawLine(line,false);
        if(proposal!=null) DrawLine(proposal,true);
        else if(departure>=0) StopMarker(Pin(city.Nodes[departure]),teal);
        var area=city.District(streetCentre/Units);
        Bar(22,19,329,72);
        Fill(R(39,36,5,38),mint,2);
        Label(R(58,25,272,32),streetSize>550?"Greater Dhaka":area.name,25,white);
        string road=string.IsNullOrEmpty(streets.street)?$"{population.density.Density(streetCentre/Units):N0} residents/km²":streets.street;
        Label(R(58,56,272,25),streetSize>550?"150 neighbourhoods":road,16,mint);

        float x=W*.5f-189;
        Bar(x,19,349,63);
        Label(R(x+10,28,123,44),new[]{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"}[home.clock/1440%7]+"   "+When(home.clock),20,white,true);
        int k=0;
        foreach(int rate in new[]{0,1,8,40})
            if(Action(x+135+k++*51,31,46,rate==0?"II":rate+"×",streetSpeed==rate)) streetSpeed=rate;

        x=W-468;
        Bar(x,19,446,63);
        if(Action(x+12,31,119,"Find a place")) SearchCity();
        if(Action(x+138,31,105,"Residents")) ToMap();
        if(Action(x+250,31,93,"Bus lines",network)) ToggleNetwork();
        if(Action(x+350,31,84,"Home")) Open(Panel.None);

        float y=H-103;
        Bar(22,y,811,81);
        if(network) NetworkHud(y);
        else if(tracking>=0)
        {
            var p=population.people[tracking];
            string place=p.Outside?p.current.route.venue.Label:p.district.name;
            if(p.activity==CityPopulation.Activity.Travel)
                place=Minute>=p.current.End-p.current.travel?"Returning home":"To "+place;
            Label(R(42,y+7,435,33),p.Name+"   ·   "+p.age,21,white);
            Label(R(42,y+40,435,28),labels[(int)p.activity]+"   ·   "+place,17,mint);
            if(Action(493,y+21,162,"See day")) ToMap();
            if(Action(663,y+21,151,"Unfollow",true)) Release();
        }
        else
        {
            Label(R(42,y+8,390,32),$"Tk {home.Available:N0}     ·     {population.totals[6]:N0} travelling",21,white);
            Label(R(42,y+41,390,26),OnFoot?"WASD to walk   /   Drag to look   /   Scroll to zoom":
                followingBus!=null?"Right-drag to look   /   Scroll to zoom":"WASD or drag to pan   /   Scroll to zoom",15,haze);
            if(Action(450,y+21,163,followingBus==null?"Find a walker":"Unfollow"))
            {
                if(followingBus!=null) Release();
                else Track(Nearest(streetCentre,true));
            }
            if(Action(621,y+21,193,"Run a bus line",true)) { network=true; BeginLine(); }
        }
        x=W-327;
        Bar(x,H-85,305,63);
        if(Action(x+12,H-73,41,"−",false,24)) StreetZoom(1.55f,new Vector2(W,H)*.5f);
        if(Action(x+60,H-73,93,"Citywide")) { Release(); scrollRemaining=0; streetSize=Wide; streetCentre=city.World(Vector2.one*.5f)*Units; }
        if(Action(x+160,H-73,85,"Street"))
        {
            if(planning) streetSize=14;
            else if(tracking>=0) Track(tracking);
            else if(followingBus!=null) FollowBus(followingBus);
            else StartWalk();
        }
        if(Action(x+252,H-73,41,"+",false,23)) StreetZoom(.645f,new Vector2(W,H)*.5f);
        Fill(R(W-327,H-115,305,23),night,7,184);
        Label(R(W-327,H-115,305,23),"© OpenStreetMap contributors   ·   ODbL 1.0",14,cream,true);
    }

    void BeginLine()
    {
        Release();
        CancelPlan();
        if(home.lines.Count>=Transit.Limit) { Notify("All six bus lines are in service"); return; }
        planning=true;
        retire=false;
        if(streetSize<32) streetSize=44;
    }

    void NetworkHud(float y)
    {
        float row=y+21;
        if(planning)
        {
            string caption=departure<0?"Choose a starting stop":"Choose the other terminus";
            string detail="Click a street   ·   Scroll or drag to reach another area";
            if(proposal!=null)
            {
                caption=proposal.Name;
                detail=$"{proposal.Length/1000:F1} km   ·   {transit.Demand(proposal)} riders   ·   Tk {home.Available:N0} available";
                if(Action(473,row,206,$"Launch   ·   Tk {proposal.Cost:N0}",true))
                {
                    if(transit.Launch(proposal))
                    {
                        selectedLine=home.lines.Count-1;
                        CancelPlan();
                        Play("chime");
                        if(streetSpeed==0) streetSpeed=1;
                    }
                    else Notify("Insufficient available funds. Try a shorter line.");
                }
            }
            Label(R(42,y+8,423,31),caption,21,white);
            Label(R(42,y+40,423,29),detail,16,mint);
            if(Action(689,row,125,"Cancel")) CancelPlan();
            return;
        }
        if(home.lines.Count==0)
        {
            Label(R(42,y+8,558,32),"Dhaka bus network",21,white);
            Label(R(42,y+41,558,26),"Connect two stops. Each arrival adds fares to your household wallet.",17,haze);
        }
        else
        {
            var line=home.lines[selectedLine];
            if(retire)
            {
                Label(R(42,y+7,450,33),"Retire "+line.Name+"?",21,white);
                Label(R(42,y+40,450,28),"Service will end immediately. The launch fee is nonrefundable.",16,haze);
                if(Action(505,row,135,"Retire line",true))
                {
                    if(followingBus==line) Release();
                    home.lines.RemoveAt(selectedLine);
                    selectedLine=0;
                    retire=false;
                }
                if(Action(649,row,165,"Keep running")) retire=false;
                return;
            }
            if(Action(22,y-51,127,"Retire line",false,16)) retire=true;
            if(Action(156,y-51,107,"Fit route",false,16)) FitLine(line);
            Dot(49,y+27,16,Transit.Colors[line.color]);
            Label(R(68,y+8,360,32),$"{line.color+1}   {line.Name}",21,white);
            Label(R(42,y+41,393,26),$"{line.Length/1000:F1} km   ·   {line.passengers} riders   ·   {line.journeys} trips   ·   Tk {line.earnings:N0} earned",16,mint);
            if(home.lines.Count>1 && Action(442,row,94,"Next line"))
            {
                selectedLine=(selectedLine+1)%home.lines.Count;
                FitLine(home.lines[selectedLine]);
            }
            if(home.lines.Count==1) Label(R(439,row,97,39),$"Tk {home.Available:N0}",17,haze,true);
            if(Action(543,row,122,followingBus==line?"Unfollow":"Follow bus"))
            {
                if(followingBus==line) Release();
                else FollowBus(line);
            }
        }
        if(Action(672,row,142,"New line",true)) BeginLine();
    }

    void FitLine(BusLine line)
    {
        Release();
        var bounds=new Bounds(At(city.Nodes[line.nodes[0]]*Units),Vector3.zero);
        foreach(int node in line.nodes) bounds.Encapsulate(At(city.Nodes[node]*Units));
        streetCentre=Flat(bounds.center);
        streetSize=Mathf.Clamp(bounds.extents.magnitude*1.4f,14,Wide);
    }
}
