using System.Collections.Generic;
using UnityEngine;
using static StreetPlan;

public sealed class RoadTraffic
{
    readonly Dhaka city;
    readonly Mesh[] vehicles=new Mesh[10];
    readonly Mesh ferry;
    readonly StreetPlan plan;
    static readonly int[] styles={10,3,8,1,5};
    readonly Mesh[,] footTraffic=new Mesh[styles.Length,8];
    readonly List<Housemate>[] nearby=new List<Housemate>[styles.Length];
    readonly int[] used=new int[styles.Length];
    readonly System.Func<int,Housemate> createActor;
    readonly Material clay;
    readonly Camera camera;
    // A stable stream of traffic follows existing journeys. Sample by length
    // so an arterial crossing several neighbourhoods carries more vehicles.
    readonly Dictionary<Vector2Int,List<CityPopulation.Route>> corridors=new Dictionary<Vector2Int,List<CityPopulation.Route>>();
    readonly HashSet<CityPopulation.Route> drawn=new HashSet<CityPopulation.Route>();

    public RoadTraffic(Dhaka city,CityPopulation sim,Material clay,Camera camera,StreetPlan plan,System.Func<int,Housemate> createActor)
    {
        this.city=city;
        this.plan=plan;
        this.createActor=createActor;
        for(int i=0;i<nearby.Length;i++) nearby[i]=new List<Housemate>();
        for(int outfit=0;outfit<styles.Length;outfit++)
        for(int frame=0;frame<8;frame++)
            footTraffic[outfit,frame]=Crowd(outfit,frame);
        this.clay=clay;
        this.camera=camera;
        ferry=DhakaModel.Load("ferry");
        for(int i=0;i<6;i++) vehicles[i]=VehicleModels.Bus(Transit.Colors[i]);
        vehicles[6]=VehicleModels.Cng();
        vehicles[7]=VehicleModels.Car(0xf9b733,true,false);
        vehicles[8]=VehicleModels.Car(0xf7ebd5,false,false);
        vehicles[9]=VehicleModels.Car(0x28738b,false,true);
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

    static Mesh Crowd(int outfit,int frame)
    {
        var m=new Pottery();
        int coat=new[]{0x1b7563,0xad462c,0xc15121,0x185585,0x19716e}[outfit];
        float stride=Mathf.Sin(frame*Mathf.PI*.25f)*.056f;
        const int skin=0xaf6641,hair=0x281b26;
        m.Oval(0,.454f,0,.077f,.093f,.08f,skin,0,0,8);
        m.Oval(0,.48f,-.007f,.082f,.059f,.089f,hair,0,0,8);
        if(styles[outfit]%2==0) m.Oval(0,.483f,-.042f,.06f,.057f,.056f,hair,0,0,8);
        m.Pot(0,.33f,0,.067f,.055f,.18f,coat,8);
        for(int i=-1;i<=1;i+=2)
        {
            m.Oval(.031f*i,.149f,i*stride*.5f,.055f,.256f,.066f,0x26304b,0,0,8);
            m.Oval(.031f*i,.024f,i*stride+.011f,.046f,.043f,.083f,0x39272a,0,0,8);
            m.Oval(.06f*i,.355f,-i*stride*.35f,.046f,.139f,.053f,coat,0,0,8);
            m.Oval(.066f*i,.273f,-i*stride,.031f,.117f,.035f,skin,0,0,8);
        }
        return m.BuildMesh("Pavement crowd");
    }

    // Only nearby extras need a full articulated rig. Reuse it across
    // frames and routes, independently of the selectable population.
    void Pedestrian(int seed,Vector2 feet,Vector3 heading,float minutes)
    {
        int outfit=seed%styles.Length;
        var at=At(feet,.031f);
        float scale=.92f+.016f*(seed%8);
        var rot=Quaternion.LookRotation(heading);
        if(camera.orthographicSize<5 && (camera.transform.position-at).sqrMagnitude<49)
        {
            var group=nearby[outfit];
            int index=used[outfit]++;
            if(index==group.Count) group.Add(createActor(styles[outfit]));
            var actor=group[index];
            actor.root.gameObject.SetActive(true);
            actor.root.localScale=Vector3.one*(scale*.286f);
            actor.Walk(at,rot.eulerAngles.y+180,minutes*8+seed%41);
        }
        else
        {
            int frame=((int)(minutes*69)+seed)%8;
            Graphics.DrawMesh(footTraffic[outfit,frame],Matrix4x4.TRS(at,rot,Vector3.one*scale),clay,Neighbourhood.Layer,camera);
        }
    }

    public void HidePedestrians()
    {
        for(int i=0;i<nearby.Length;i++)
            while(used[i]>0) nearby[i][--used[i]].root.gameObject.SetActive(false);
    }

    public static Vector2 Lane(Vector2 metres,Vector2 direction) =>
        metres*Units+Flat(Vector3.Cross(At(direction).normalized,Vector3.up))*.18f;

    public void Draw(int type,Vector2 metres,Vector2 direction,float scale=1)
    {
        var along=At(direction).normalized;
        if(along.sqrMagnitude<.01f) return;
        var point=At(Lane(metres,direction),.048f);
        Graphics.DrawMesh(vehicles[type],Matrix4x4.TRS(point,Quaternion.LookRotation(along),Vector3.one*scale),clay,Neighbourhood.Layer,camera);
    }

    public void Render(Vector2 focus,float radius,float minutes,bool following)
    {
        int n=Mathf.CeilToInt(radius/Block);
        drawn.Clear();
        System.Array.Clear(used,0,used.Length);
        for(int x=-n;x<=n;x++) for(int y=-n;y<=n;y++)
        {
            if(!corridors.TryGetValue(Chunk(focus)+new Vector2Int(x,y),out var list)) continue;
            foreach(var route in list)
            {
                if(!drawn.Add(route)) continue;
                int seed=(route.nodes[0]*53+route.nodes[route.nodes.Length-1]*17)%100003;
                float phase=(minutes*(180+seed%95)+seed%712)/route.Length;
                float t=Mathf.PingPong(phase,1);
                var pos=route.Position(city.Nodes,t);
                float distance=(pos*Units-focus).sqrMagnitude;
                if(distance<radius*radius && (!following || distance>1.15f))
                {
                    float sign=Mathf.Repeat(phase,2)>1?-1:1;
                    var v=route.Position(city.Nodes,t+.002f)-route.Position(city.Nodes,t-.002f);
                    Draw(6+seed%4,pos,v*sign,.87f);
                }
                // Background pedestrians provide street scale between sampled
                // residents. Only scheduled residents are selectable.
                if(minutes<330 || minutes>1350 || camera.orthographicSize>24) continue;
                float walk=(minutes*59+seed%941)/route.Length;
                float progress=Mathf.PingPong(walk,1);
                if((route.Position(city.Nodes,progress)*Units-focus).sqrMagnitude>radius*radius) continue;
                var feet=plan.Sidewalk(route,progress);
                if((feet-focus).sqrMagnitude>radius*radius || following && (feet-focus).sqrMagnitude<.55f) continue;
                var heading=At(route.Position(city.Nodes,progress+.003f)-route.Position(city.Nodes,progress-.003f));
                if(heading.sqrMagnitude<.001f) continue;
                if(Mathf.Repeat(walk,2)>1) heading=-heading;
                Pedestrian(seed,feet,heading,minutes);
            }
        }
        for(int i=0;i<nearby.Length;i++)
            for(int j=used[i];j<nearby[i].Count;j++) nearby[i][j].root.gameObject.SetActive(false);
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
}
