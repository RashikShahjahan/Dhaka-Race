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
    const float Wide=1480,Close=.61f,WalkSize=.72f,BusSize=1.58f;
    float pitchOffset,avatarYaw,orbitHold,walkPhase;
    bool alignCamera,followingWalker,walkingNow;
    bool OnFoot => tracking<0 && followingBus==null && streetSize<Neighbourhood.Overview;
    Transit transit;
    BusLine followingBus, proposal;
    bool network,planning;
    int departure=-1,selectedLine;
    float Yaw => streetYaw*(1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(30,130,streetSize)));
    float FollowSize(int id) => population.people[id].activity==Activity.Travel?WalkSize:2.45f;
    float Minute => home.clock%1440+fraction;

    int Nearest(Vector2 point,bool walkersOnly=false)
    {
        float best=float.MaxValue;
        int id=-1;
        foreach(var p in population.people)
        {
            if(walkersOnly && p.activity!=Activity.Travel) continue;
            var pos=streets.plan.Position(p,Minute);
            float d=(pos-point).sqrMagnitude;
            if(d<best) { best=d; id=p.id; }
        }
        return id;
    }

    void EnterStreet(Vector2 metres,int resident=-1)
    {
        if(streets==null) streets=new Neighbourhood(city,population,clay,view);
        streetCentre=metres*Units;
        streetYaw=-27;
        network=retire=false;
        CancelPlan();
        if(resident>=0) Track(resident);
        else StartWalk();
        streetSpeed=speed==0?0:1;
        streetDrag=false;
        if(Event.current!=null) GUI.FocusControl(null);
        Open(Panel.Street);
    }

    void StartWalk()
    {
        tracking=-1;
        followingBus=null;
        streetSize=WalkSize;
        scrollRemaining=pitchOffset=0;
        streetCentre=streets.StartPoint(streetCentre,out streetYaw);
        avatarYaw=streetYaw;
    }

    void ResumeCity()
    {
        if(streets!=null) { Open(Panel.Street); return; }
        bool saved=home.citySize>0 && home.citySize<=Wide;
        EnterStreet(saved?home.cityCentre/Units:city.home.Point);
        if(saved && home.onFoot)
        {
            streetCentre=home.cityCentre;
            avatarYaw=streetYaw=home.cityYaw;
            streetSize=Mathf.Clamp(home.citySize,Close,1.3f);
        }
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

    void Release()
    {
        if((tracking>=0 || followingBus!=null) && streetSize<Neighbourhood.Overview)
        {
            // Leave the bus or resident on their route and step aside.
            var side=Flat(Quaternion.Euler(0,Yaw,0)*Vector3.right)*.58f;
            if(streets.CanWalk(streetCentre+side)) streetCentre+=side;
            else if(streets.CanWalk(streetCentre-side)) streetCentre-=side;
            else { StartWalk(); return; }
            streetSize=WalkSize;
            pitchOffset=scrollRemaining=0;
        }
        tracking=-1;
        followingBus=null;
        avatarYaw=streetYaw;
    }

    void Orbit(Vector2 delta)
    {
        streetYaw+=delta.x;
        if(!view.orthographic) pitchOffset=Mathf.Clamp(pitchOffset+delta.y,-13,24);
        orbitHold=2;
    }

    void FaceTravel(Vector2 direction,float dt)
    {
        if(direction.sqrMagnitude<.000001f || orbitHold>0 || streetSize>=Neighbourhood.Overview) return;
        float heading=Mathf.Atan2(direction.x,-direction.y)*Mathf.Rad2Deg;
        streetYaw=alignCamera?heading:Mathf.LerpAngle(streetYaw,heading,1-Mathf.Exp(-dt*6));
        alignCamera=false;
    }

    void MoveStreet(Vector2 inputAxis,float dt)
    {
        if(tracking>=0 || followingBus!=null) Release();
        if(!OnFoot)
        {
            Pan(GroundDelta(new Vector2(inputAxis.x,-inputAxis.y)*H*dt*.66f));
            return;
        }
        var local=Vector2.ClampMagnitude(inputAxis,1);
        var travel=Flat(Quaternion.Euler(0,Yaw,0)*new Vector3(local.x,0,local.y));
        var start=streetCentre;
        var move=travel*(dt*.68f);
        if(streets.CanWalk(start+move)) streetCentre+=move;
        else if(streets.CanWalk(start+Vector2.right*move.x)) streetCentre.x+=move.x;
        else if(streets.CanWalk(start+Vector2.up*move.y)) streetCentre.y+=move.y;
        if(start==streetCentre) return;
        avatarYaw=Mathf.MoveTowardsAngle(avatarYaw,Mathf.Atan2(travel.x,-travel.y)*Mathf.Rad2Deg,dt*600);
        walkingNow=true;
        walkPhase+=Vector2.Distance(start,streetCentre)*2.2f;
    }

    Vector2 BusDirection(BusLine line,float d)
    {
        var v=line.Point(city,d+3)-line.Point(city,d-3);
        return line.inbound?-v:v;
    }

    void StreetFrame(float dt)
    {
        orbitHold-=dt;
        if(panel==Panel.Street && !preview)
        {
            if(Mathf.Abs(scrollRemaining)>.0001f)
            {
                float amount=scrollRemaining*(1-Mathf.Exp(-dt*17));
                scrollRemaining-=amount;
                StreetZoom(Mathf.Exp(amount),zoomAnchor);
            }
            float x=Input.GetAxisRaw("Horizontal"),y=Input.GetAxisRaw("Vertical");
            float turn=(Input.GetKey(KeyCode.E)?1:0)-(Input.GetKey(KeyCode.Q)?1:0);
            if(turn!=0) Orbit(Vector2.right*(turn*dt*90));
            if(x!=0 || y!=0) MoveStreet(new Vector2(x,y),dt);
        }
        streets.minute=Minute;
        if(tracking>=0)
        {
            var p=population.people[tracking];
            streetCentre=streets.plan.Position(p,Minute);
            bool walking=p.activity==Activity.Travel;
            if(walking!=followingWalker && streetSize<Neighbourhood.Overview)
            {
                ResetChase(FollowSize(tracking));
                if(!walking) streetYaw=-27;
            }
            followingWalker=walking;
            if(walking) FaceTravel(streets.plan.Direction(p,Minute),dt);
            else alignCamera=true;
        }
        if(followingBus!=null)
        {
            var line=followingBus;
            float d=line.Position(city,home.clock,fraction);
            var dir=BusDirection(line,d);
            streetCentre=RoadTraffic.Lane(line.Point(city,d),dir);
            FaceTravel(dir,dt);
        }
        home.cityCentre=streetCentre;
        home.cityYaw=streetYaw;
        home.onFoot=OnFoot;
        home.citySize=streetSize;
        streets.Render(streetCentre,Yaw,pitchOffset,streetSize,panel==Panel.Street?Mathf.Min(streetSpeed,2)*dt:0,
            tracking,followingBus!=null);
        streets.Explorer(OnFoot?home.selected:-1,avatarYaw,walkPhase,walkingNow);
        walkingNow=false;
        if(streetSize<52) foreach(var line in home.lines)
        {
            float d=line.Position(city,home.clock,fraction);
            streets.traffic.Draw(line.color,line.Point(city,d),BusDirection(line,d));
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
        bool aerial=streetSize>=Neighbourhood.Overview;
        float minimum=planning?Neighbourhood.Overview:followingBus!=null?1.42f:Close;
        streetSize=Mathf.Clamp(streetSize*factor,minimum,Wide);
        if(tracking<0 && followingBus==null && aerial)
        {
            if(OnFoot)
            {
                if(!streets.CanWalk(streetCentre)) streetCentre=streets.StartPoint(streetCentre,out streetYaw);
                avatarYaw=streetYaw;
                pitchOffset=0;
            }
            else Pan(old-GroundDelta(offset));
        }
    }

    void Track(int id)
    {
        if(id<0) return;
        followingBus=null;
        tracking=watched=id;
        followingWalker=population.people[id].activity==Activity.Travel;
        if(!followingWalker) streetYaw=-27;
        ResetChase(FollowSize(id));
    }

    void FollowBus(BusLine line)
    {
        tracking=-1;
        followingBus=line;
        ResetChase(BusSize);
    }

    void ResetChase(float size)
    {
        alignCamera=true;
        orbitHold=pitchOffset=scrollRemaining=0;
        streetSize=size;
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
            if(input.button!=1 && !OnFoot) Release();
            if(input.button==1 || OnFoot) Orbit(input.delta*.36f);
            else Pan(-GroundDelta(input.delta));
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
            StartWalk();
            streetDrag=true;
            input.Use();
        }
        int over=-1;
        float best=float.MaxValue;
        foreach(var item in streets.visible)
        {
            if(view.WorldToViewportPoint(item.Value.Head).z<=view.nearClipPlane) continue;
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
