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
    Vector2 press,zoomAnchor;
    float scrollRemaining;
    void ZoomWheel(float delta)
    {
        zoomAnchor=pointer;
        scrollRemaining=Mathf.Clamp(scrollRemaining+delta*.08f,-2,2);
    }
    const float Wide=1480,Close=.49f;
    Transit transit;
    BusLine followingBus, proposal;
    bool network,planning;
    int departure=-1,selectedLine;
    float Yaw => streetYaw*(1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(30,130,streetSize)));
    float FollowSize(int id) => population.people[id].activity==Activity.Travel?1.21f:2.45f;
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
        streetSize=resident>=0?FollowSize(resident):frameLocal?14:22;
        followingBus=null;
        network=retire=false;
        scrollRemaining=0;
        CancelPlan();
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
                streetSize=Mathf.Clamp(distance*.72f,13,25);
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

    void ResumeCity()
    {
        if(streets!=null) { Open(Panel.Street); return; }
        if(home.citySize>=Close && home.citySize<=Wide)
        {
            EnterStreet(home.cityCentre/Units);
            streetSize=home.citySize;
            streetYaw=home.cityYaw;
        }
        else EnterStreet(city.home.Point,-1,true);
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

    void EscapeStreet()
    {
        if(planning) CancelPlan();
        else if(retire) retire=false;
        else if(network) network=false;
        else if(tracking>=0 || followingBus!=null) Release();
        else streetSpeed=streetSpeed==0?1:0;
    }

    void Release() { tracking=-1; followingBus=null; }

    void StreetFrame(float dt)
    {
        if(panel==Panel.Street && !preview)
        {
            if(Mathf.Abs(scrollRemaining)>.0001f)
            {
                float amount=scrollRemaining*(1-Mathf.Exp(-dt*17));
                scrollRemaining-=amount;
                StreetZoom(Mathf.Exp(amount),zoomAnchor);
            }
            float x=Input.GetAxisRaw("Horizontal"),y=Input.GetAxisRaw("Vertical");
            if(x!=0 || y!=0)
            {
                Release();
                Pan(GroundDelta(new Vector2(x,-y)*H*dt*.66f));
            }
            if(Input.GetKey(KeyCode.Q)) streetYaw-=dt*65;
            if(Input.GetKey(KeyCode.E)) streetYaw+=dt*65;
        }
        streets.minute=Minute;
        if(tracking>=0) streetCentre=streets.plan.Position(population.people[tracking],Minute);
        if(followingBus!=null) streetCentre=BusPoint(followingBus)*Units;
        home.cityCentre=streetCentre;
        home.cityYaw=streetYaw;
        home.citySize=tracking>=0 || followingBus!=null?Mathf.Max(streetSize,10):streetSize;
        streets.Render(streetCentre,Yaw,streetSize,panel==Panel.Street?Mathf.Min(streetSpeed,2)*dt:0,
            tracking,followingBus==null?(Vector2?)null:streetCentre);
        if(streetSize<52) foreach(var line in home.lines)
        {
            float d=line.Position(city,home.clock,fraction);
            Vector2 dir=line.Point(city,d+3)-line.Point(city,d-3);
            streets.traffic.Draw(line.color,line.Point(city,d),line.inbound?-dir:dir);
        }
    }

    Vector2 BusPoint(BusLine line) => line.Point(city,line.Position(city,home.clock,fraction));
    Vector2 GroundDelta(Vector2 delta) => Flat(Quaternion.Euler(0,Yaw,0)*
        new Vector3(delta.x,0,-delta.y/Mathf.Sin(Neighbourhood.Pitch(streetSize)*Mathf.Deg2Rad)))*(2*streetSize/H);

    void Pan(Vector2 movement)
    {
        var uv=city.UV((streetCentre+movement)/Units);
        streetCentre=city.World(new Vector2(Mathf.Clamp01(uv.x),Mathf.Clamp01(uv.y)))*Units;
    }

    void StreetZoom(float factor,Vector2 anchor)
    {
        var offset=anchor-new Vector2(W,H)*.5f;
        var old=GroundDelta(offset);
        streetSize=Mathf.Clamp(streetSize*factor,Close,Wide);
        if(tracking<0 && followingBus==null) Pan(old-GroundDelta(offset));
    }

    void Track(int id)
    {
        if(id<0) return;
        followingBus=null;
        tracking=watched=id;
        streetSize=FollowSize(id);
    }

    void StreetPanel()
    {
        float y=H-110;
        DrawCityHud();
        if(panel!=Panel.Street) return;
        if(input.type==EventType.KeyDown)
        {
            if(input.keyCode==KeyCode.Space) streetSpeed=streetSpeed==0?1:0;
            if(input.keyCode==KeyCode.M) SearchCity();
            if(input.keyCode==KeyCode.L) ToMap();
            if(input.keyCode==KeyCode.N) Open(Panel.None);
            if(input.keyCode==KeyCode.B) ToggleNetwork();
            if(input.keyCode==KeyCode.Alpha1) streetSpeed=1;
            if(input.keyCode==KeyCode.Alpha2) streetSpeed=8;
            if(input.keyCode==KeyCode.Alpha3) streetSpeed=40;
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
                Release();
                Pan(-GroundDelta(input.delta));
            }
            input.Use();
        }
        if(input.type==EventType.ScrollWheel)
        {
            ZoomWheel(input.delta.y);
            input.Use();
        }
        if(planning)
        {
            if(input.type==EventType.MouseUp && !streetDrag && input.button==0 &&
               (pointer-press).sqrMagnitude<36 && pointer.y>94 && pointer.y<y)
            {
                PickStop((streetCentre+GroundDelta(pointer-new Vector2(W,H)*.5f))/Units);
                input.Use();
            }
            return;
        }
        if(streetSize>34 && input.type==EventType.MouseDown && input.button==0 &&
           input.clickCount==2 && pointer.y>94 && pointer.y<y)
        {
            Release();
            Pan(GroundDelta(pointer-new Vector2(W,H)*.5f));
            scrollRemaining=Mathf.Log(15/streetSize);
            zoomAnchor=new Vector2(W,H)*.5f;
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
