using System.Collections.Generic;
using UnityEngine;
using static CityPopulation;
using static StreetPlan;

// Stream visible blocks only. People and their trajectories belong to the
// city simulation and remain independent of the lifetime of a rendered model.
public sealed class Neighbourhood
{
    public const int Layer=8;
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
    public readonly RoadTraffic traffic;

    readonly Mesh[,] rooms=new Mesh[8,2];
    readonly Dictionary<Vector2Int,Mesh> roads=new Dictionary<Vector2Int,Mesh>();
    readonly Dictionary<Vector2,Mesh> landmarks=new Dictionary<Vector2,Mesh>();
    readonly List<Vector2Int> expired=new List<Vector2Int>();
    readonly List<int> retired=new List<int>();
    readonly Stack<Housemate>[] pools=new Stack<Housemate>[12];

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
        scenery=new CityScenery(city,sim.density);
        longRoads=RoadMesh(plan.longEdges);
        traffic=new RoadTraffic(city,sim,clay,view,plan);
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
        for(int i=0;i<models.Length;i++)
        {
            paints[i]=new Material(clay);
            models[i]=DhakaModel.Load(CityScenery.designs[i],paints[i]);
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
            Strip(w+.16f,.012f,0xc1ae95,true);
            Strip(w,major?.038f:.026f,major?0x3505b63:0x380807a,true);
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

    bool OnScreen(Vector3 world,float pad)
    {
        Vector3 pos=view.transform.InverseTransformPoint(world);
        return Mathf.Abs(pos.x)<view.orthographicSize*view.aspect+pad && Mathf.Abs(pos.y)<view.orthographicSize+pad;
    }

    // Remove tall foreground scenery when it would conceal a resident.
    bool Blocks(Vector3 at,float width,float height)
    {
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
            if(!OnScreen(at,10) || Blocks(at,4,6)) continue;
            var icon=landmark.Value;
            var b=icon.bounds;
            float sc=Mathf.Min(8/b.size.x,7/b.size.z,6/b.size.y);
            Draw(icon,at-new Vector3(b.center.x,b.min.y,b.center.z)*sc,sc);
        }
        for(int i=-n;i<=n;i++) for(int j=-n;j<=n;j++)
        {
            if(!scenery.sites.TryGetValue(center+new Vector2Int(i,j),out var list)) continue;
            foreach(var site in list)
            {
                var at=At(site.point);
                if(!OnScreen(at,site.height+2)) continue;
                if(interior.HasValue && (site.point-(Vector2)interior.Value*Lot).sqrMagnitude<17) continue;
                int id=site.model;
                if(Blocks(at,site.width*.64f,site.height)) continue;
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

    Housemate Actor(int id)
    {
        if(visible.TryGetValue(id,out var actor)) return actor;
        int style=Housemate.Design(id,sim.people[id].age);
        var pool=pools[style-4];
        if(pool.Count==0)
        {
            actor=new Housemate(style,clay);
            actor.root.SetParent(root.transform,false);
            foreach(var child in actor.root.GetComponentsInChildren<Transform>(true)) child.gameObject.layer=Layer;
        }
        else actor=pool.Pop();
        actor.root.gameObject.SetActive(true);
        visible.Add(id,actor);
        return actor;
    }

    bool Show(Citizen p)
    {
        if(view.orthographicSize>34) return false;
        return p.activity==Activity.Travel || (interior.HasValue && plan.Station(p).lot==interior.Value);
    }

    void People(float radius,int tracking)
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
        foreach(var p in sim.people)
        {
            if(!Show(p)) continue;
            if(p.activity!=Activity.Travel && (plan.Station(p).Point-focus).sqrMagnitude>radius*radius) continue;
            Vector2 pos=plan.Position(p,minute);
            bool walking=p.activity==Activity.Travel;
            Vector3 at=At(pos,walking?.06f:.28f);
            if(!OnScreen(at,4)) continue;
            var actor=Actor(p.id);
            float yaw=0;
            float size=actor.SizeFor(p.id,p.age);
            if(walking)
            {
                size*=.32f;
                actor.root.localScale=Vector3.one*size;
                Vector2 v=plan.Position(p,minute+.015f)-plan.Position(p,minute-.015f);
                yaw=Mathf.Atan2(-v.x,v.y)*Mathf.Rad2Deg;
            }
            else
            {
                if(p.activity==Activity.Visiting || p.activity==Activity.Home)
                    yaw=plan.rooms[plan.Station(p).lot].Count==1?0:(plan.Station(p).number%3-1)*27;
                Draw(furniture[(int)p.activity],at,size,yaw);
            }
            actor.Perform(p.activity,at,yaw,time+p.id%29);
            if(p.id==tracking) sightlines.Add(view.transform.InverseTransformPoint(at+Vector3.up*size));
        }
    }

    public static float Pitch(float size) => Mathf.Lerp(19,53,Mathf.InverseLerp(.65f,19,size))+
        Mathf.SmoothStep(0,37,Mathf.InverseLerp(19,95,size));

    public void Render(Vector2 point,float angle,float size,float dt,int tracking,Vector2? bus)
    {
        root.SetActive(true);
        focus=point;
        time+=dt;
        view.orthographicSize=size;
        view.transform.rotation=Quaternion.Euler(Pitch(size),angle,0);
        float radius=size*Mathf.Sqrt(view.aspect*view.aspect+1/Mathf.Pow(view.transform.forward.y,2))+9;
        view.farClipPlane=Mathf.Max(320,radius*2+70);
        float height=0;
        if(tracking>=0 && size<9)
        {
            var person=sim.people[tracking];
            height=.33f;
            if(person.activity==Activity.Sleeping) height=.92f;
            else if(person.activity!=Activity.Travel) height=1.04f;
            if(person.age<16) height-=.12f*(1-person.age/16f);
        }
        view.transform.position=At(point,height)-view.transform.forward*(radius+16);
        QualitySettings.shadowDistance=radius*2+34;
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
        People(radius,tracking);
        if(size>=52) { street=""; return; }
        Roads(radius);
        if(bus.HasValue) sightlines.Add(view.transform.InverseTransformPoint(At(bus.Value,.33f)));
        Buildings(radius,size);
        if(size<32) traffic.Render(focus,radius,minute,tracking>=0 || bus.HasValue);

    }
}
