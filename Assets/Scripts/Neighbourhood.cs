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
    readonly Material clay,ground;
    readonly Camera view;
    readonly Mesh plane;
    readonly Mesh[] houses=new Mesh[24], trees=new Mesh[2], furniture=new Mesh[8];
    readonly Mesh palm,market;
    readonly Mesh[,] rooms=new Mesh[8,2];
    readonly Dictionary<Vector2Int,Mesh> roads=new Dictionary<Vector2Int,Mesh>();
    readonly Dictionary<Vector2Int,Mesh> landmarks=new Dictionary<Vector2Int,Mesh>();
    readonly List<Vector2Int> expired=new List<Vector2Int>();
    readonly List<int> retired=new List<int>();
    readonly Stack<Housemate>[] pools=new Stack<Housemate>[12];
    readonly List<Vector3> pedestrians=new List<Vector3>();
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
        ground=new Material(Resources.Load<Shader>("StreetGround")) {mainTexture=city.Terrain};
        var groundMesh=new Pottery();
        groundMesh.Face(new Vector3(-1,0,-1),new Vector3(-1,0,1),new Vector3(1,0,1),new Vector3(1,0,-1),0xffffff);
        plane=groundMesh.BuildMesh("Land and water");
        for(int i=0;i<pools.Length;i++) pools[i]=new Stack<Housemate>();
        for(int i=0;i<8;i++)
        {
            if(i!=(int)Activity.Travel) furniture[i]=StreetArt.Furniture((Activity)i);
        }
        for(int i=0;i<houses.Length;i++) houses[i]=StreetArt.Block(i);
        for(int i=0;i<2;i++) trees[i]=StreetArt.Tree(i);
        foreach(var act in new[]{Activity.Home,Activity.School,Activity.Work,Activity.Shopping,Activity.Visiting})
            for(int i=0;i<2;i++) rooms[(int)act,i]=StreetArt.Room(act,i==1);
        palm=DhakaModel.Load("palm");
        market=DhakaModel.Load("stall");
        foreach(var p in city.places)
            if(p.kind=="landmark") landmarks[Cell(p.Point*Units)]=DhakaModel.Load(p.style);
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
                for(int i=0;i<8;i++)
                {
                    var s=Quaternion.Euler(0,i*45,0)*side;
                    var t=Quaternion.Euler(0,(i+1)*45,0)*side;
                    m.Face(p,p+s,p+t,p,color);
                    m.Face(q,q+s,q+t,q,color);
                }
            }
            bool major=(flags&7)>=3;
            Strip(w+.24f,.012f,0xffe4b9,true);
            Strip(w,major?.038f:.026f,major?0x36a7077:0x3aa9180,true);
            if(major)
            {
                float length=(a-b).magnitude;
                for(float d=.6f;d<length-.6f;d+=2)
                {
                    var p=a+dir*d+Vector3.up*.051f;
                    var stripe=across*.042f;
                    m.Face(p+stripe,p-stripe,p+dir*.73f-stripe,p+dir*.73f+stripe,0xffdfa1);
                }
            }
        }
        return m.BuildMesh("Mapped streets");
    }

    void Roads(float radius)
    {
        var middle=Chunk(focus);
        int reach=Mathf.CeilToInt(radius/Block)+1;
        for(int x=-reach;x<=reach;x++) for(int y=-reach;y<=reach;y++)
        {
            var key=middle+new Vector2Int(x,y);
            if(!plan.streets.TryGetValue(key,out var edges)) continue;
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

    void Lots(float radius)
    {
        int n=Mathf.CeilToInt(radius/Lot);
        var center=Cell(focus);
        for(int i=-n;i<=n;i++) for(int j=-n;j<=n;j++)
        {
            var key=center+new Vector2Int(i,j);
            Vector2 point=(Vector2)key*Lot;
            var at=At(point);
            if(!OnScreen(at,9)) continue;
            int occupant=plan.Present(key);
            if(occupant>=0)
            {
                var p=sim.people[occupant];
                int nSeats=plan.rooms[key].Count;
                var scale=new Vector3(nSeats==1?.59f:nSeats==2?.77f:1,1,nSeats<=3?.67f:1);
                var style=p.Outside?p.current.purpose:Activity.Home;
                int walls=view.transform.forward.z>.05f?1:0;
                // Let a passing pedestrian remain visible behind the back wall.
                var wall=view.transform.InverseTransformPoint(at+Vector3.forward*2.5f*scale.z);
                foreach(var walker in pedestrians)
                    if(walker.z>wall.z && Mathf.Abs(walker.x-wall.x)<3*scale.x &&
                        walker.y>wall.y-1 && walker.y<wall.y+3) walls=0;
                var mesh=rooms[(int)style,walls];
                Graphics.DrawMesh(mesh,Matrix4x4.TRS(at,Quaternion.identity,scale),clay,Layer,view);
                continue;
            }
            int seed=(key.x*73856093^key.y*19349663)&0x7fffffff;
            if(landmarks.TryGetValue(key,out var icon))
            {
                var size=icon.bounds.size;
                float sc=Mathf.Min(8/size.x,7/size.z,6/size.y);
                if(!Blocks(at,4,size.y*sc))
                    Draw(icon,at-new Vector3(icon.bounds.center.x,icon.bounds.min.y,icon.bounds.center.z)*sc,sc);
                continue;
            }
            byte surface=city.Surface(point/Units);
            if(surface==2) continue;
            if(!plan.clearance.TryGetValue(key,out float gap)) gap=12;
            if(gap<.54f) continue;
            int density=sim.density.Density(point/Units);
            if(surface==0 && gap>1.58f && seed%100<Mathf.Clamp(52+density/390,53,94) && (density>0 || gap<6))
            {
                int floors=seed%3;
                if(city.District(point/Units).style=="office") floors=2;
                float sc=Mathf.Min(1,gap/2.8f);
                if(!Blocks(at,2.9f*sc,(3.7f+floors*2.35f)*sc))
                {
                    Draw(houses[floors*8+seed/11%8],at,sc,90*(seed/13%4));
                    continue;
                }
            }
            if(seed%5==0 || Blocks(at,1.55f,3.9f)) continue;
            if(gap>1.6f && gap<3.2f && seed%3==1 && surface==0)
                Draw(market,at,3.05f/Mathf.Max(market.bounds.size.x,market.bounds.size.z),seed%180);
            else if(seed%4==0) Draw(palm,at,4.15f/palm.bounds.size.y,seed%360);
            else Draw(trees[seed%2],at,.55f+.065f*(seed%8));
        }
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

    void People(float radius)
    {
        pedestrians.Clear();
        sightlines.Clear();
        retired.Clear();
        foreach(var entry in visible)
        {
            if(!OnScreen(At(plan.Position(sim.people[entry.Key],minute)),4)) retired.Add(entry.Key);
        }
        foreach(int id in retired)
        {
            var actor=visible[id];
            actor.root.gameObject.SetActive(false);
            pools[Housemate.Design(id,sim.people[id].age)-4].Push(actor);
            visible.Remove(id);
        }
        foreach(var p in sim.people)
        {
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
                pedestrians.Add(view.transform.InverseTransformPoint(at+Vector3.up*size));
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
            sightlines.Add(view.transform.InverseTransformPoint(at+Vector3.up*size));
        }
    }

    public void Render(Vector2 point,float angle,float size,float dt,int tracking)
    {
        root.SetActive(true);
        focus=point;
        time+=dt;
        view.orthographicSize=size;
        view.transform.rotation=Quaternion.Euler(Mathf.Lerp(17,52,Mathf.InverseLerp(1.5f,19,size)),angle,0);
        float radius=size*(view.aspect+1.6f)+10;
        float height=.86f;
        if(tracking>=0)
        {
            var person=sim.people[tracking];
            if(person.activity==Activity.Sleeping) height=.92f;
            else if(person.activity!=Activity.Travel) height=1.04f;
            if(person.age<16) height-=.33f*(1-person.age/16f);
        }
        view.transform.position=At(point,height)-view.transform.forward*(radius+16);
        QualitySettings.shadowDistance=radius*2+34;
        ground.SetVector("_Map",new Vector4(.46f,.565f,1/(32000*Units),time));
        Graphics.DrawMesh(plane,Matrix4x4.TRS(At(point),Quaternion.identity,Vector3.one*radius),ground,Layer,view);
        Roads(radius);
        People(radius);
        Lots(radius);
    }
}
