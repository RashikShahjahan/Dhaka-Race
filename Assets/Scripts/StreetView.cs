using UnityEngine;
using static CityPopulation;
using static StreetPlan;

public partial class DhakaLife
{
    Neighbourhood streets;
    Vector2 streetCentre;
    float streetSize,streetYaw=-27;
    int streetSpeed=1, tracking=-1;
    bool streetDrag;
    Vector2 press;
    const float Wide=25,Close=1.37f;
    float Minute => home.clock%1440+fraction;

    int Nearest(Vector2 point,bool walkersOnly=false,int skip=-1,Dhaka.Place area=null)
    {
        float best=float.MaxValue;
        int id=-1;
        foreach(var p in population.people)
        {
            if(p.id==skip || walkersOnly && p.activity!=Activity.Travel) continue;
            var pos=streets.plan.Position(p,Minute);
            float d=(pos-point).sqrMagnitude;
            if(d<best && (area==null || city.District(pos/Units)==area)) { best=d; id=p.id; }
        }
        return id;
    }

    void EnterStreet(Vector2 metres,int resident=-1,bool frameLocal=false)
    {
        if(streets==null) streets=new Neighbourhood(city,population,clay,view);
        streetCentre=metres*Units;
        streetYaw=-27;
        streetSize=resident>=0?2.45f:frameLocal?13:Wide;
        tracking=resident;
        if(frameLocal)
        {
            var area=city.District(metres);
            int nearest=Nearest(streetCentre);
            var target=streets.plan.Position(population.people[nearest],Minute);
            if(Vector2.Distance(streetCentre,target)>10)
            {
                // Sparse neighbourhoods can have several empty blocks. Aim
                // toward the closest occupied street within the selected area.
                int local=Nearest(streetCentre,area:area);
                if(local>=0) target=streets.plan.Position(population.people[local],Minute);
                float distance=Vector2.Distance(streetCentre,target);
                streetSize=Mathf.Clamp(distance*.72f,13,Wide);
                var shifted=Vector2.MoveTowards(target,streetCentre,streetSize*.7f);
                if(city.District(shifted/Units)==area) streetCentre=shifted;
                else if(local>=0) streetCentre=target;
            }
        }
        if(tracking>=0) watched=tracking;
        streetSpeed=speed==0?0:1;
        streetDrag=false;
        if(Event.current!=null) GUI.FocusControl(null);
        Open(Panel.Street);
    }

    void ToMap()
    {
        watched=tracking>=0?tracking:Nearest(streetCentre);
        centre=city.UV(streetCentre/Units);
        magnification=16;
        follow=tracking>=0;
        heat=false;
        Open(Panel.Life);
    }

    void StreetFrame(float dt)
    {
        streets.minute=Minute;
        if(tracking>=0) streetCentre=streets.plan.Position(population.people[tracking],Minute);
        streets.Render(streetCentre,streetYaw,streetSize,Mathf.Min(streetSpeed,2)*dt,tracking);
    }

    Vector2 GroundDelta(Vector2 delta) => Flat(Quaternion.Euler(0,streetYaw,0)*
        new Vector3(delta.x,0,delta.y/view.transform.forward.y))*(2*streetSize/H);

    void Pan(Vector2 movement)
    {
        var uv=city.UV((streetCentre+movement)/Units);
        streetCentre=city.World(new Vector2(Mathf.Clamp01(uv.x),Mathf.Clamp01(uv.y)))*Units;
    }

    void StreetZoom(float factor,Vector2 anchor)
    {
        if(factor>1 && streetSize>=Wide-.01f) { ToMap(); return; }
        float before=streetSize;
        streetSize=Mathf.Clamp(streetSize*factor,Close,Wide);
        if(tracking<0) Pan(GroundDelta(anchor-new Vector2(W,H)*.5f)*(before/streetSize-1));
    }

    void Track(int id)
    {
        tracking=watched=id;
        streetSize=Mathf.Min(streetSize,2.45f);
    }

    void StreetPanel()
    {
        var area=city.District(streetCentre/Units);
        Card(R(22,19,382,76));
        Label(R(41,25,336,34),area.name,25);
        Label(R(41,59,342,26),string.IsNullOrEmpty(streets.street)?"Dhaka   ·   Neighbourhood view":streets.street,17,teal);
        float x=W*.5f-185;
        Card(R(x,19,370,63));
        Label(R(x+15,27,127,46),When(home.clock)+"   ·   "+new[]{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"}[home.clock/1440%7],20,ink,true);
        int i=0;
        foreach(int rate in new[]{0,1,8,40})
        {
            if(Button(R(x+149+51*i++,31,47,39),rate==0?"II":rate+"x",streetSpeed==rate,16)) streetSpeed=rate;
        }
        Card(R(W-383,19,361,63));
        if(Button(R(W-370,31,137,39),"Find a place",true,17))
        {
            destination=System.Array.IndexOf(city.places,area);
            Open(Panel.City);
        }
        if(Button(R(W-225,31,97,39),"Live map",false,16)) ToMap();
        if(Button(R(W-120,31,85,39),"Home",false,16)) Open(Panel.None);

        float y=H-111;
        Card(R(22,y,626,92));
        if(tracking>=0)
        {
            var p=population.people[tracking];
            Label(R(43,y+9,327,35),p.Name+"   ·   "+p.age,22);
            var route=p.current;
            string place=p.Outside?route.route.venue.Label:p.district.name;
            if(p.activity==Activity.Travel)
                place=Minute>=route.End-route.travel?"Returning home":"To "+place;
            Label(R(43,y+45,330,31),labels[(int)p.activity]+"   ·   "+place,17,teal);
            if(Button(R(381,y+24,119,44),"See day",false,16)) ToMap();
            if(Button(R(509,y+24,122,44),"Unfollow",true,16)) tracking=-1;
        }
        else
        {
            Label(R(42,y+8,334,34),"Click a resident to follow",21);
            Label(R(42,y+43,342,32),"Drag to pan   ·   Right-drag to turn   ·   Scroll to zoom",15,mutedInk);
            if(Button(R(394,y+24,237,44),"Find nearest resident",true,17)) Track(Nearest(streetCentre));
        }
        if(population.totals[(int)Activity.Travel]>0 && Button(R(661,y+24,183,44),"Find a walker",true,17))
        {
            int id=Nearest(streetCentre,true,tracking);
            if(id>=0) Track(id);
        }
        Card(R(W-250,H-89,228,70));
        if(Button(R(W-236,H-76,49,44),"-")) StreetZoom(1.36f,new Vector2(W,H)*.5f);
        if(Button(R(W-181,H-76,90,44),"Reset",false,16)) { streetSize=13; streetYaw=-27; }
        if(Button(R(W-85,H-76,49,44),"+")) StreetZoom(.72f,new Vector2(W,H)*.5f);
        Fill(R(W-457,H-120,431,24),ink,11,184);
        Label(R(W-451,H-120,419,24),"© OpenStreetMap contributors   ·   ODbL    /    Simulated residents",14,cream,true);
        if(panel!=Panel.Street) return;

        if(input.type==EventType.KeyDown)
        {
            if(input.keyCode==KeyCode.Space) streetSpeed=streetSpeed==0?1:0;
            if(input.keyCode==KeyCode.M)
            {
                destination=System.Array.IndexOf(city.places,area);
                Open(Panel.City);
            }
            if(input.keyCode==KeyCode.L) ToMap();
            if(input.keyCode==KeyCode.N) Open(Panel.None);
            input.Use();
        }
        if(input.type==EventType.MouseDown)
        {
            streetDrag=false;
            press=pointer;
        }
        if(input.type==EventType.MouseDrag)
        {
            streetDrag=true;
            if(input.button==1) streetYaw+=input.delta.x*.36f;
            else
            {
                tracking=-1;
                Pan(-GroundDelta(input.delta));
            }
            input.Use();
        }
        if(input.type==EventType.ScrollWheel)
        {
            StreetZoom(Mathf.Exp(input.delta.y*.08f),pointer);
            input.Use();
        }

        int over=-1;
        float best=float.MaxValue;
        foreach(var item in streets.visible)
        {
            Vector2 feet=Project(item.Value.root.position);
            Vector2 head=Project(item.Value.Head);
            float h=Mathf.Max(18,feet.y-head.y);
            var d=pointer-(feet+head)*.5f;
            if(Mathf.Abs(d.x)>Mathf.Max(12,h*.33f) || Mathf.Abs(d.y)>h*.58f) continue;
            if(d.sqrMagnitude<best) { best=d.sqrMagnitude; over=item.Key; }
        }
        if(over>=0 && pointer.y>97 && pointer.y<y)
        {
            var p=population.people[over];
            Hint(Project(streets.visible[over].Head),p.Name+"  ·  "+labels[(int)p.activity]);
            if(input.type==EventType.MouseUp && !streetDrag && input.button==0 && (pointer-press).sqrMagnitude<36)
            { Track(over); input.Use(); }
        }
        if(tracking>=0 && streets.visible.TryGetValue(tracking,out var person))
        {
            var p=Project(person.Head);
            Stroke(p.x-5,p.y-7,17,7,38,teal);
            Stroke(p.x+5,p.y-7,17,7,-38,teal);
            Stroke(p.x-5,p.y-10,17,6,38,gold);
            Stroke(p.x+5,p.y-10,17,6,-38,gold);
        }
    }
}
