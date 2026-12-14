using System.Collections.Generic;
using UnityEngine;
using static CityPopulation;
using static StreetPlan;

// Stream visible blocks only. People and their trajectories belong to the
// city simulation and remain independent of the lifetime of a rendered model.
public sealed class Neighbourhood
{
    public const int Layer=8;
    public const float Overview=10;
    readonly Housemate[] explorers=new Housemate[2];
    float halfFov;
    public Transform ExplorerRoot(int selected) => explorers[selected].root;
    public readonly StreetPlan plan;
    public readonly Dictionary<int,Housemate> visible=new Dictionary<int,Housemate>();
    public readonly GameObject root=new GameObject("Residents");
    readonly Dhaka city;
    readonly CityPopulation sim;
    readonly Material clay,ground,atlas;
    readonly Camera view;
    readonly Mesh plane;
    readonly Mesh[] furniture=new Mesh[8];
    readonly Mesh[] models=new Mesh[CityScenery.designs.Length];
    readonly Material[] paints=new Material[CityScenery.designs.Length];
    readonly CityScenery scenery;
    readonly Mesh longRoads;
    readonly Mesh wires=StreetFront.Wires();
    public readonly RoadTraffic traffic;
    public readonly StreetContacts contacts;

    readonly Mesh[,] rooms=new Mesh[8,2];
    readonly Dictionary<Vector2Int,Mesh> roads=new Dictionary<Vector2Int,Mesh>();
    readonly Dictionary<Vector2,Mesh> landmarks=new Dictionary<Vector2,Mesh>();
    readonly List<Vector2Int> expired=new List<Vector2Int>();
    readonly List<int> retired=new List<int>();
    readonly Stack<Housemate>[] pools=new Stack<Housemate>[Figure.ResidentLooks];

    readonly List<Vector3> sightlines=new List<Vector3>();
    public string street;
    public float minute;
    float time;
    Vector2 focus;
    public Neighbourhood(Dhaka city,CityPopulation sim,Material material,Camera camera)
    {
        this.city=city;
        this.sim=sim;
        clay=material;
        view=camera;
        plan=new StreetPlan(city,sim);
        for(int i=0;i<models.Length;i++)
        {
            paints[i]=new Material(clay);
            models[i]=DhakaModel.Load(CityScenery.designs[i],paints[i]);
        }
        scenery=new CityScenery(city,sim.density,models);
        longRoads=RoadMesh(plan.longEdges);
        contacts=new StreetContacts(city,scenery.sites);
        traffic=new RoadTraffic(city,sim,clay,view,plan,contacts,CreateActor);
        ground=new Material(Resources.Load<Shader>("StreetGround")) {mainTexture=city.Terrain};
        atlas=new Material(ground){renderQueue=3000};
        atlas.SetInt("_DepthTest",(int)UnityEngine.Rendering.CompareFunction.Always);
        atlas.SetInt("_DepthWrite",0);
        var groundMesh=new Pottery();
        groundMesh.Face(new Vector3(-1,0,-1),new Vector3(-1,0,1),new Vector3(1,0,1),new Vector3(1,0,-1),0xffffff);
        plane=groundMesh.BuildMesh("Land and water");
        for(int i=0;i<pools.Length;i++) pools[i]=new Stack<Housemate>();
        for(int i=0;i<8;i++)
        {
            if(i!=(int)Activity.Travel) furniture[i]=StreetArt.Furniture((Activity)i);
        }
        foreach(var act in new[]{Activity.Home,Activity.School,Activity.Work,Activity.Shopping,Activity.Visiting})
            for(int i=0;i<2;i++) rooms[(int)act,i]=StreetArt.Room(act,i==1);
        foreach(var p in city.places)
            if(p.kind=="landmark") landmarks[p.Point*Units]=DhakaModel.Load(p.style);
    }

    Mesh RoadMesh(List<int> edges)
    {
        var m=new Pottery();
        foreach(int e in edges)
        {
            Vector3 a=At(city.Nodes[city.Edges[e]]*Units),b=At(city.Nodes[city.Edges[e+1]]*Units);
            int flags=city.Edges[e+2];
            float w=Width(flags);
            var dir=(b-a).normalized;
            var across=Vector3.Cross(Vector3.up,dir);
            void Strip(float radius,float height,int color,bool cap)
            {
                var p=a+Vector3.up*height;
                var q=b+Vector3.up*height;
                var side=across*radius;
                m.Face(p+side,p-side,q-side,q+side,color);
                if(!cap) return;
                for(int i=0;i<12;i++)
                {
                    var s=Quaternion.Euler(0,i*30,0)*side;
                    var t=Quaternion.Euler(0,(i+1)*30,0)*side;
                    m.Face(p,p+s,p+t,p,color);
                    m.Face(q,q+s,q+t,q,color);
                }
            }
            bool major=(flags&7)>=3;
            Strip(w+.16f,Pavement,0xc1ae95,true);
            Strip(w,major?MainRoad:SideStreet,major?0x3505b63:0x380807a,true);
            if(major)
            {
                float length=(a-b).magnitude;
                for(float d=.6f;d<length-.6f;d+=2)
                {
                    var p=a+dir*d+Vector3.up*.051f;
                    var stripe=across*.022f;
                    m.Face(p+stripe,p-stripe,p+dir*.73f-stripe,p+dir*.73f+stripe,0xffdfa1);
                }
            }
        }
        return m.BuildMesh("Mapped streets");
    }

    void Roads(float radius)
    {
        Graphics.DrawMesh(longRoads,Vector3.zero,Quaternion.identity,clay,Layer,view);
        var middle=Chunk(focus);
        int reach=Mathf.CeilToInt(radius/Block)+1;
        for(int x=-reach;x<=reach;x++) for(int y=-reach;y<=reach;y++)
        {
            var key=middle+new Vector2Int(x,y);
            if(!plan.streets.TryGetValue(key,out var edges) || edges.Count==0) continue;
            if(!roads.TryGetValue(key,out var mesh)) roads[key]=mesh=RoadMesh(edges);
            Graphics.DrawMesh(mesh,Vector3.zero,Quaternion.identity,clay,Layer,view);
        }
        expired.Clear();
        foreach(var pair in roads)
        {
            var delta=pair.Key-middle;
            if(Mathf.Abs(delta.x)>reach+2 || Mathf.Abs(delta.y)>reach+2) expired.Add(pair.Key);
        }
        foreach(var key in expired) { Object.Destroy(roads[key]); roads.Remove(key); }
        street="";
        float best=100;
        for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++)
        {
            if(!plan.streets.TryGetValue(middle+new Vector2Int(x,y),out var edges)) continue;
            foreach(int e in edges)
            {
                var name=city.StreetNames[city.Edges[e+2]>>8];
                if(name.Length==0 || name[0]>=128) continue;
                var a=city.Nodes[city.Edges[e]]*Units;
                var b=city.Nodes[city.Edges[e+1]]*Units;
                float d=(focus-(a+b)*.5f).sqrMagnitude;
                if(d<best) { best=d; street=name; }
            }
        }
    }

    void Draw(Mesh mesh,Vector3 at,float scale=1,float yaw=0)
    {
        Graphics.DrawMesh(mesh,Matrix4x4.TRS(at,Quaternion.Euler(0,yaw,0),Vector3.one*scale),clay,Layer,view);
    }

    // Start on a nearby road facing along its longer stretch. Prefer a
    // wider street when several segments meet near a destination.
    public Vector2 StartPoint(Vector2 point,out float yaw)
    {
        var district=city.District(point/Units);
        var best=point;
        var facing=Vector2.up;
        float score=float.PositiveInfinity;
        var centre=Chunk(point);
        void Consider(int e)
        {
            var a=city.Nodes[city.Edges[e]]*Units;
            var b=city.Nodes[city.Edges[e+1]]*Units;
            var along=b-a;
            float length=along.magnitude;
            if(length<.1f) return;
            along/=length;
            float d=Mathf.Clamp(Vector2.Dot(point-a,along),0,length);
            var candidate=a+d*along;
            float rank=Vector2.Distance(candidate,point)-Width(city.Edges[e+2])*4-Mathf.Min(length,6)*.24f;
            if(rank>=score || city.District(candidate/Units)!=district || !CanWalk(candidate)) return;
            score=rank;
            best=candidate;
            facing=d<length*.5f?along:-along;
        }
        for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
            if(plan.streets.TryGetValue(centre+new Vector2Int(i,j),out var edges))
                foreach(int e in edges) Consider(e);
        foreach(int e in plan.longEdges) Consider(e);
        yaw=Mathf.Atan2(facing.x,-facing.y)*Mathf.Rad2Deg;
        return best;
    }

    public bool CanWalk(Vector2 point) => contacts.CanStand(point);

    public void Explorer(int selected,float yaw,float distance,bool moving)
    {
        for(int i=0;i<explorers.Length;i++)
        {
            if(selected==i && explorers[i]==null)
            {
                explorers[i]=CreateActor(i);
                explorers[i].root.localScale*=ModelScale;
            }
            var actor=explorers[i];
            if(actor==null) continue;
            actor.root.gameObject.SetActive(i==selected);
            if(i==selected) actor.Explore(At(focus,plan.GroundHeight(focus)),yaw,
                moving?distance*Housemate.CycleTime/actor.Stride:time,moving);
        }
    }

    bool OnScreen(Vector3 world,float pad)
    {
        Vector3 pos=view.transform.InverseTransformPoint(world);
        if(pos.z+pad<view.nearClipPlane || pos.z-pad>view.farClipPlane) return false;
        float halfHeight=view.orthographic?view.orthographicSize:halfFov*(pos.z+pad);
        return Mathf.Abs(pos.x)<halfHeight*view.aspect+pad && Mathf.Abs(pos.y)<halfHeight+pad;
    }

    // Test the finite sightline in the building's local coordinates. A wall
    // just beyond the subject can be within a radius but cannot obscure them.
    public static bool Obscures(Vector3 subject,Vector3 camera,Vector3 at,float yaw,Vector3 size)
    {
        var local=Quaternion.Euler(0,-yaw,0);
        var ray=new Ray(local*(subject-at),local*(camera-subject));
        var bounds=new Bounds(Vector3.up*(size.y*.5f),size);
        return bounds.Contains(ray.origin) ||
            bounds.IntersectRay(ray,out float distance) && distance<Vector3.Distance(subject,camera);
    }

    bool Blocks(Vector3 at,float width,float height,float depth,float yaw)
    {
        if(!view.orthographic)
            return Obscures(At(focus,ModelScale*1.1f),view.transform.position,at,yaw,new Vector3(width,height,depth));
        width*=.64f;
        Vector3 p=view.transform.InverseTransformPoint(at);
        float h=height*view.transform.up.y;
        foreach(var target in sightlines)
            if(target.z>p.z && Mathf.Abs(target.x-p.x)<width && target.y>=p.y-width && target.y<=p.y+h+width) return true;
        return false;
    }

    Vector2Int? interior;
    void Buildings(float radius,float size)
    {
        float flatten=Mathf.SmoothStep(1,.54f,Mathf.InverseLerp(33,52,size));
        int n=Mathf.CeilToInt(radius/Block);
        var center=Chunk(focus);
        foreach(var landmark in landmarks)
        {
            var at=At(landmark.Key);
            var icon=landmark.Value;
            var b=icon.bounds;
            float footprint=Mathf.Min(ModelScale,8/b.size.x,7/b.size.z);
            var scale=new Vector3(footprint,ModelScale,footprint);
            if(!OnScreen(at,10) || Blocks(at,b.size.x*footprint,b.size.y*ModelScale,b.size.z*footprint,0)) continue;
            var origin=at-Vector3.Scale(new Vector3(b.center.x,b.min.y,b.center.z),scale);
            Graphics.DrawMesh(icon,Matrix4x4.TRS(origin,Quaternion.identity,scale),clay,Layer,view);
        }
        for(int i=-n;i<=n;i++) for(int j=-n;j<=n;j++)
        {
            if(!scenery.sites.TryGetValue(center+new Vector2Int(i,j),out var list)) continue;
            foreach(var site in list)
            {
                var at=At(site.point);
                // A cutaway wall must not take its customers with it.
                if(!interior.HasValue && (site.model<7 || site.model==CityScenery.Shop))
                    traffic.Shopfront(focus,at,site.yaw,site.width,site.depth,minute,time);
                if(!OnScreen(at,site.height+2)) continue;
                if(interior.HasValue && (site.point-(Vector2)interior.Value*Lot).sqrMagnitude<17) continue;
                int id=site.model;
                if(id!=CityScenery.Rickshaw && Blocks(at,site.width,site.height,site.depth,site.yaw)) continue;
                if(id==CityScenery.Wires)
                {
                    if(!interior.HasValue && view.orthographicSize<8)
                        Graphics.DrawMesh(wires,Matrix4x4.TRS(at,Quaternion.Euler(0,site.yaw,0),
                            new Vector3(1,1,site.depth/6)),clay,Layer,view);
                    continue;
                }
                if(id==CityScenery.Rickshaw)
                {
                    if(view.orthographicSize<12)
                        traffic.Rickshaw(at+Vector3.up*.018f,Quaternion.Euler(0,site.yaw,0),
                            Mathf.Abs(Mathf.RoundToInt(at.x*10)),0,true);
                    continue;
                }
                var b=models[id].bounds;
                var scale=new Vector3(site.width/b.size.x,site.height*flatten/b.size.y,site.depth/b.size.z);
                var rotation=Quaternion.Euler(0,site.yaw,0);
                var origin=at-rotation*Vector3.Scale(scale,new Vector3(b.center.x,b.min.y,b.center.z));
                Graphics.DrawMesh(models[id],Matrix4x4.TRS(origin,rotation,scale),paints[id],Layer,view);
            }
        }
        if(!interior.HasValue) return;
        var key=interior.Value;
        var p=sim.people[plan.Present(key)];
        int count=plan.rooms[key].Count;
        var dimensions=new Vector3(count==1?.59f:count==2?.77f:1,1,count<=3?.67f:1);
        var style=p.Outside?p.current.purpose:Activity.Home;
        var room=rooms[(int)style,view.transform.forward.z>.05f?1:0];
        Graphics.DrawMesh(room,Matrix4x4.TRS(At((Vector2)key*Lot),Quaternion.identity,dimensions),clay,Layer,view);
    }

    Housemate CreateActor(int style)
    {
        var actor=new Housemate(style,clay);
        actor.root.SetParent(root.transform,false);
        foreach(var child in actor.root.GetComponentsInChildren<Transform>(true)) child.gameObject.layer=Layer;
        return actor;
    }

    Housemate Actor(int id)
    {
        if(visible.TryGetValue(id,out var actor)) return actor;
        int style=Housemate.Design(id,sim.people[id].age);
        var pool=pools[style-4];
        actor=pool.Count==0?CreateActor(style):pool.Pop();
        actor.root.gameObject.SetActive(true);
        visible.Add(id,actor);
        return actor;
    }

    bool Show(Citizen p)
    {
        if(view.orthographicSize>34) return false;
        return p.activity==Activity.Travel || (interior.HasValue && plan.Station(p).lot==interior.Value);
    }

    StreetContacts.Step Walk(Citizen p,Vector2 pos,Housemate actor)
    {
        actor.root.localScale=Vector3.one*(actor.SizeFor(p.id,p.age)*ModelScale);
        return contacts.Walk(p,pos,plan.Direction(p,minute),actor.Stride,(time+p.id%29)/Housemate.CycleTime);
    }

    void People(float radius,int tracking,StreetContacts.Step tracked)
    {
        interior=tracking>=0 && sim.people[tracking].activity!=Activity.Travel && view.orthographicSize<9?
            plan.Station(sim.people[tracking]).lot:(Vector2Int?)null;
        sightlines.Clear();
        retired.Clear();
        foreach(var entry in visible)
        {
            if(!Show(sim.people[entry.Key]) || !OnScreen(At(plan.Position(sim.people[entry.Key],minute)),4)) retired.Add(entry.Key);
        }
        foreach(int id in retired)
        {
            var actor=visible[id];
            actor.root.gameObject.SetActive(false);
            pools[Housemate.Design(id,sim.people[id].age)-4].Push(actor);
            visible.Remove(id);
        }
        if(view.orthographicSize>34) return;
        // A brief exchange, followed by quiet time. Both faces turn toward
        // the partner before the first speaker lifts a hand.
        (int left,int right) pair=(-1,-1);
        float chat=0;
        if(interior.HasValue)
        {
            var lot=interior.Value;
            float clock=time+Mathf.Abs((lot.x*7+lot.y*13)%23);
            chat=Mathf.Repeat(clock,23);
            if(chat<7) pair=plan.Conversation(lot,Mathf.FloorToInt(clock/23));
        }
        foreach(var p in sim.people)
        {
            if(!Show(p)) continue;
            if(p.activity!=Activity.Travel && (plan.Station(p).Point-focus).sqrMagnitude>radius*radius) continue;
            Vector2 pos=plan.Position(p,minute);
            bool walking=p.activity==Activity.Travel;
            Vector3 at=At(pos,walking?.02f:.28f);
            if(!OnScreen(at,4)) continue;
            var actor=Actor(p.id);
            float yaw=0;
            float animation=time+p.id%29;
            if(walking)
            {
                var step=p.id==tracking && !view.orthographic?tracked:Walk(p,pos,actor);
                at=At(step.point,(step.point-focus).sqrMagnitude<9?plan.GroundHeight(step.point):at.y);
                yaw=step.yaw;
                animation=step.cycle*Housemate.CycleTime;
            }
            else
            {
                float size=actor.SizeFor(p.id,p.age);
                if(p.activity==Activity.Visiting || p.activity==Activity.Home)
                    yaw=plan.rooms[plan.Station(p).lot].Count==1?0:(plan.Station(p).number%3-1)*27;
                Draw(furniture[(int)p.activity],at,size,yaw);
            }
            if(p.id==pair.left || p.id==pair.right)
            {
                bool reply=p.id==pair.right;
                float attention=Mathf.SmoothStep(0,1,Mathf.Min(chat,7-chat));
                float look=Mathf.Clamp((reply?90:-90)-yaw,-52,52);
                actor.Perform(p.activity,at,yaw,animation,Housemate.Gesture(chat,reply),look*attention);
            }
            else actor.Perform(p.activity,at,yaw,animation);
            if(p.id==tracking) sightlines.Add(view.transform.InverseTransformPoint(at+Vector3.up*actor.root.localScale.y));
        }
    }

    public static float Pitch(float size) => Mathf.Lerp(19,53,Mathf.InverseLerp(.65f,19,size))+
        Mathf.SmoothStep(0,37,Mathf.InverseLerp(19,95,size));

    public Vector2 Render(Vector2 point,float angle,float tilt,float size,float dt,int tracking,bool bus)
    {
        root.SetActive(true);
        focus=point;
        time+=dt;
        bool inside=tracking>=0 && sim.people[tracking].activity!=Activity.Travel;
        view.orthographic=size>=Overview || inside;
        view.orthographicSize=size;
        float pitch=Pitch(size),height=0;
        if(inside && size<9)
        {
            var person=sim.people[tracking];
            height=person.activity==Activity.Sleeping?.92f:1.04f;
            if(person.age<16) height-=.12f*(1-person.age/16f);
        }
        if(!view.orthographic)
        {
            // Keep the same vertical span at the subject as we narrow the
            // perspective lens towards the orthographic map.
            float blend=Mathf.SmoothStep(0,1,Mathf.InverseLerp(1.6f,Overview,size));
            view.fieldOfView=Mathf.Lerp(bus?54:45,1,blend);
            halfFov=Mathf.Tan(view.fieldOfView*.5f*Mathf.Deg2Rad);
            pitch=Mathf.Lerp((bus?15:10)+tilt,pitch,blend);
            height=(bus?.62f:ModelScale*1.7f)*(1-blend);
        }
        view.transform.rotation=Quaternion.Euler(pitch,angle,0);
        float radius=view.orthographic?size*Mathf.Sqrt(view.aspect*view.aspect+1/Mathf.Pow(view.transform.forward.y,2))+9:36;
        traffic.BeginFrame();
        if(size<32) traffic.Render(point,radius,minute,size);
        StreetContacts.Step tracked=default;
        if(!view.orthographic && !bus)
        {
            if(tracking>=0) tracked=Walk(sim.people[tracking],point,Actor(tracking));
            focus=point=tracking<0?contacts.Explorer(point):tracked.point;
        }
        float distance=view.orthographic?radius+16:size/halfFov;
        view.nearClipPlane=view.orthographic?.3f:Mathf.Max(.035f,distance-radius);
        view.farClipPlane=view.orthographic?Mathf.Max(320,radius*2+70):distance+radius;
        view.transform.position=At(point,height)-view.transform.forward*distance;
        QualitySettings.shadowDistance=view.orthographic?radius*2+34:distance+20;
        var projection=new Vector4(.46f,.565f,1/(32000*Units),time);
        ground.SetVector("_Map",projection);
        var transform=Matrix4x4.TRS(At(point),Quaternion.identity,Vector3.one*radius);
        Graphics.DrawMesh(plane,transform,ground,Layer,view,0,null,false,true);
        if(size>31 && size<52)
        {
            atlas.SetVector("_Map",projection);
            atlas.SetFloat("_Opacity",Mathf.SmoothStep(0,1,Mathf.InverseLerp(31,52,size)));
            Graphics.DrawMesh(plane,transform,atlas,Layer,view,0,null,false,false);
        }
        People(radius,tracking,tracked);
        if(size<52)
        {
            Roads(radius);
            if(bus) sightlines.Add(view.transform.InverseTransformPoint(At(point,.33f)));
            Buildings(radius,size);
        }
        else street="";
        traffic.RenderPedestrians(minute);
        return point;
    }
}
