using System.Collections.Generic;
using UnityEngine;
using static StreetPlan;

public sealed class RoadTraffic
{
    readonly Dhaka city;
    readonly Mesh[] vehicles=new Mesh[13];
    readonly Mesh ferry;
    readonly StreetPlan plan;
    readonly StreetContacts contacts;
    readonly List<(CityPopulation.Route route,int seed,Vector2 feet,Vector3 heading)> pedestrians=new();
    static readonly int[] styles={4,5,8,9,10,11,12,15,18,21,24,25,32,29,46,49};
    readonly Mesh[][] footTraffic=new Mesh[styles.Length][];
    readonly Mesh[] cycles={VehicleModels.Rickshaw(0xc52241,0x009b91),VehicleModels.Rickshaw(0x126dac,0xefa527)};
    readonly Mesh[] rider=Figure.StreetCycle(21,true);
    readonly List<Housemate>[] nearby=new List<Housemate>[styles.Length];
    readonly int[] used=new int[styles.Length];
    readonly System.Func<int,Housemate> createActor;
    readonly Material clay;
    readonly Camera camera;
    // A stable stream of traffic follows existing journeys. Sample by length
    // so an arterial crossing several neighbourhoods carries more vehicles.
    readonly Dictionary<Vector2Int,List<CityPopulation.Route>> corridors=new Dictionary<Vector2Int,List<CityPopulation.Route>>();
    readonly HashSet<CityPopulation.Route> drawn=new HashSet<CityPopulation.Route>();

    public RoadTraffic(Dhaka city,CityPopulation sim,Material clay,Camera camera,StreetPlan plan,StreetContacts contacts,System.Func<int,Housemate> createActor)
    {
        this.city=city;
        this.plan=plan;
        this.contacts=contacts;
        this.createActor=createActor;
        for(int i=0;i<nearby.Length;i++) nearby[i]=new List<Housemate>();
        for(int outfit=0;outfit<styles.Length;outfit++)
            footTraffic[outfit]=Figure.StreetCycle(styles[outfit]);
        this.clay=clay;
        this.camera=camera;
        ferry=DhakaModel.Load("ferry");
        for(int i=0;i<6;i++) vehicles[i]=VehicleModels.Bus(Transit.Colors[i]);
        vehicles[6]=VehicleModels.Cng();
        vehicles[7]=ModelKit.Standalone("taxi",.39f,.365f,.85f,180);
        vehicles[8]=ModelKit.Standalone("sedan",.393f,.33f,.88f,180);
        vehicles[9]=ModelKit.Standalone("van",.407f,.436f,.94f,180);
        vehicles[10]=ModelKit.Standalone("suv",.41f,.391f,.893f,180);
        vehicles[11]=ModelKit.Standalone("delivery",.43f,.496f,1.02f,180);
        vehicles[12]=ModelKit.Standalone("hatchback-sports",.384f,.323f,.797f,180);
        foreach(var person in sim.people)
        foreach(var route in new[]{person.primary,person.local})
        {
            if(route.Length<80) continue;
            Vector2Int last=new Vector2Int(999,999);
            foreach(int node in route.nodes)
            {
                var key=Chunk(city.Nodes[node]*Units);
                if(last==key) continue;
                if(!corridors.TryGetValue(key,out var list)) corridors.Add(key,list=new List<CityPopulation.Route>());
                list.Add(route);
                last=key;
            }
        }
    }

    public void Rickshaw(Vector3 at,Quaternion rotation,int seed,float minute,bool parked)
    {
        var mesh=cycles[seed%2];
        Graphics.DrawMesh(mesh,Matrix4x4.TRS(at,rotation,Vector3.one*RickshawScale),clay,Neighbourhood.Layer,camera);
        if(parked) return;
        contacts.Vehicle(Flat(at),Flat(rotation*Vector3.forward),mesh.bounds,RickshawScale);
        int frame=((int)(minute*53)+seed)%8;
        var seat=at+rotation*new Vector3(0,.048f,.042f)*RickshawScale;
        var transform=Matrix4x4.TRS(seat,rotation*Quaternion.Euler(0,180,0),Vector3.one*ModelScale);
        Graphics.DrawMesh(rider[frame],transform,clay,Neighbourhood.Layer,camera,0,Figure.Fabric(seed));
    }

    // Only nearby extras need a full articulated rig. Reuse it across
    // frames and routes, independently of the selectable population.
    public void BeginFrame()
    {
        System.Array.Clear(used,0,used.Length);
        pedestrians.Clear();
    }

    static float ExtraScale(int seed) => ModelScale*(.944f+.016f*(seed%8));

    Housemate Extra(int seed)
    {
        int outfit=seed%styles.Length;
        var group=nearby[outfit];
        int index=used[outfit]++;
        if(index==group.Count) group.Add(createActor(styles[outfit]));
        var actor=group[index];
        actor.root.gameObject.SetActive(true);
        actor.root.localScale=Vector3.one*ExtraScale(seed);
        actor.Fit(seed);
        return actor;
    }

    public void Shopfront(Vector2 focus,Vector3 center,float yaw,float width,float depth,float minute,float time)
    {
        if(minute<375 || minute>1310 || camera.orthographicSize>3 ||
            (focus-Flat(center)).sqrMagnitude>84) return;
        int seed=Mathf.Abs(Mathf.RoundToInt(center.x*113+center.z*153));
        if(seed%4==0) return;
        var rot=Quaternion.Euler(0,yaw,0);
        var at=center+rot*new Vector3(width*(seed%2==0?.25f:-.28f),.008f,-depth*.5f-ModelScale);
        var first=At(contacts.Walker(Flat(at),Vector2.zero),at.y);
        if(seed%3==1)
        {
            var next=At(contacts.Walker(Flat(at+rot*new Vector3(1,0,-.22f)*ModelScale),Vector2.zero),at.y);
            float chat=time+seed%43;
            Extra(seed).Converse(first.x,first.z,yaw-81,chat,false,at.y);
            Extra(seed+7).Converse(next.x,next.z,yaw+84,chat,true,next.y);
        }
        else Extra(seed).Explore(first,yaw+(seed%5-2)*19,minute*8+seed%41,false);
    }

    void Pedestrian(CityPopulation.Route route,int seed,Vector2 feet,Vector3 heading,float minutes)
    {
        int outfit=seed%styles.Length;
        float scale=ExtraScale(seed);
        var actor=camera.orthographicSize<5 && (camera.transform.position-At(feet)).sqrMagnitude<144?Extra(seed):null;
        float stride=actor!=null?actor.Stride:1.36f*scale;
        var step=contacts.Walk(route,feet,Flat(heading),stride,(minutes*59+seed%941)*Units/stride);
        var at=At(step.point,(camera.transform.position-At(step.point)).sqrMagnitude<9?
            plan.GroundHeight(step.point):.02f);
        if(actor!=null)
        {
            actor.Walk(at,step.yaw,step.cycle*Housemate.CycleTime);
        }
        else
        {
            int frame=Mathf.FloorToInt(step.cycle*8)%8;
            Graphics.DrawMesh(footTraffic[outfit][frame],Matrix4x4.TRS(at,Quaternion.Euler(0,step.yaw,0),
                Vector3.one*scale),clay,Neighbourhood.Layer,camera,0,Figure.Fabric(seed));
        }
    }

    public static Vector2 Lane(Vector2 metres,Vector2 direction) =>
        metres*Units+Flat(Vector3.Cross(At(direction).normalized,Vector3.up))*.18f;

    public void Draw(int type,Vector2 metres,Vector2 direction,float scale=1)
    {
        var along=At(direction).normalized;
        if(along.sqrMagnitude<.01f) return;
        var point=At(Lane(metres,direction),.048f);
        contacts.Vehicle(Flat(point),Flat(along),vehicles[type].bounds,scale);
        Graphics.DrawMesh(vehicles[type],Matrix4x4.TRS(point,Quaternion.LookRotation(along),Vector3.one*scale),clay,Neighbourhood.Layer,camera);
    }

    // Submit vehicles first so walkers can use every footprint, regardless
    // of which route or chunk happened to be enumerated first.
    public void Render(Vector2 focus,float radius,float minutes,float size)
    {
        int n=Mathf.CeilToInt(radius/Block);
        drawn.Clear();

        for(int x=-n;x<=n;x++) for(int y=-n;y<=n;y++)
        {
            if(!corridors.TryGetValue(Chunk(focus)+new Vector2Int(x,y),out var list)) continue;
            foreach(var route in list)
            {
                if(!drawn.Add(route)) continue;
                int seed=(route.nodes[0]*53+route.nodes[route.nodes.Length-1]*17)%100003;
                bool cycle=seed%5==1 || seed%5==2;
                float phase=(minutes*(cycle?93+seed%32:180+seed%95)+seed%712)/route.Length;
                float t=Mathf.PingPong(phase,1);
                var pos=route.Position(city.Nodes,t);
                float distance=(pos*Units-focus).sqrMagnitude;
                if(distance<radius*radius)
                {
                    float sign=Mathf.Repeat(phase,2)>1?-1:1;
                    var v=route.Position(city.Nodes,t+.002f)-route.Position(city.Nodes,t-.002f);
                    if(cycle && v.sqrMagnitude>.0001f)
                        Rickshaw(At(Lane(pos,v*sign),.04f),Quaternion.LookRotation(At(v*sign)),seed,minutes,false);
                    else Draw(seed%4==0?6:7+(seed/4)%6,pos,v*sign,.87f);
                }
                // Background pedestrians provide street scale between sampled
                // residents. Only scheduled residents are selectable.
                if(minutes<330 || minutes>1350 || size>24) continue;
                float walk=(minutes*59+seed%941)/route.Length;
                float progress=Mathf.PingPong(walk,1);
                if((route.Position(city.Nodes,progress)*Units-focus).sqrMagnitude>radius*radius) continue;
                var feet=plan.Sidewalk(route,progress);
                if((feet-focus).sqrMagnitude>radius*radius) continue;
                var heading=At(route.Position(city.Nodes,progress+.003f)-route.Position(city.Nodes,progress-.003f));
                if(heading.sqrMagnitude<.001f)
                {
                    int segment=route.Segment(progress);
                    heading=At(city.Nodes[route.nodes[segment+1]]-city.Nodes[route.nodes[segment]]);
                    if(heading.sqrMagnitude<.001f) heading=Vector3.forward;
                }
                if(Mathf.Repeat(walk,2)>1) heading=-heading;
                pedestrians.Add((route,seed,feet,heading));
            }
        }
        // The launches run along the Buriganga below Sadarghat.
        for(int i=0;i<18;i++)
        {
            float t=Mathf.Repeat(minutes*.039f*(i%2==0?1:-1)+i/18f,1);
            var p=Vector2.Lerp(new Vector2(260,10095),new Vector2(1360,10815),t);
            p.y+=33+i%3*48;
            if((p*Units-focus).sqrMagnitude>radius*radius || city.Surface(p)!=2) continue;
            float yaw=i%2==0?33:213;
            Graphics.DrawMesh(ferry,Matrix4x4.TRS(At(p*Units,.03f),Quaternion.Euler(0,yaw,0),Vector3.one*(.067f+.014f*(i%4))),clay,Neighbourhood.Layer,camera);
        }
    }

    public void RenderPedestrians(float minutes)
    {
        foreach(var p in pedestrians) Pedestrian(p.route,p.seed,p.feet,p.heading,minutes);
        for(int i=0;i<nearby.Length;i++)
            for(int j=used[i];j<nearby[i].Count;j++) nearby[i][j].root.gameObject.SetActive(false);
    }
}
