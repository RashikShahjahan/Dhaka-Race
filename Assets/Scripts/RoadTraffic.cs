using System.Collections.Generic;
using UnityEngine;
using static StreetPlan;

public sealed class RoadTraffic
{
    readonly Dhaka city;
    readonly Mesh[] vehicles=new Mesh[10];
    readonly Mesh ferry;
    readonly StreetPlan plan;
    readonly Mesh[,] footTraffic=new Mesh[5,8];
    readonly Material clay;
    readonly Camera camera;
    // A stable stream of traffic follows existing journeys. Sample by length
    // so an arterial crossing several neighbourhoods carries more vehicles.
    readonly Dictionary<Vector2Int,List<CityPopulation.Route>> corridors=new Dictionary<Vector2Int,List<CityPopulation.Route>>();
    readonly HashSet<CityPopulation.Route> drawn=new HashSet<CityPopulation.Route>();

    public RoadTraffic(Dhaka city,CityPopulation sim,Material clay,Camera camera,StreetPlan plan)
    {
        this.city=city;
        this.plan=plan;
        for(int outfit=0;outfit<5;outfit++)
        for(int frame=0;frame<8;frame++)
            footTraffic[outfit,frame]=Crowd(outfit,frame);
        this.clay=clay;
        this.camera=camera;
        ferry=DhakaModel.Load("ferry");
        for(int i=0;i<6;i++) vehicles[i]=Vehicle(i,Transit.Colors[i]);
        for(int i=6;i<10;i++) vehicles[i]=Vehicle(i,new[]{0x168455,0xf9b733,0xf7ebd5,0x28738b}[i-6]);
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
        int coat=new[]{0x118879,0xe34d3d,0xffaf24,0xaccfef,0xffe7b9}[outfit];
        float stride=Mathf.Sin(frame*Mathf.PI*.25f)*.044f;
        m.Oval(0,.396f,0,.1f,.13f,.105f,0x9a5537,0,0,8);
        m.Oval(0,.435f,-.012f,.106f,.079f,.117f,0x26202a,0,0,8);
        m.Pot(0,.247f,0,.074f,.061f,.177f,coat,8);
        for(int i=-1;i<=1;i+=2)
        {
            m.Oval(.033f*i,.089f,i*stride,.061f,.185f,.066f,0x26304b,0,0,6);
            m.Oval(.069f*i,.259f,-i*stride,.04f,.155f,.048f,coat,0,0,6);
        }
        return m.BuildMesh("Pavement crowd");
    }

    static Mesh Vehicle(int type,int color)
    {
        var m=new Pottery();
        bool bus=type<6, cng=type==6;
        float l=bus?1.64f:cng?.55f:.82f,w=bus?.47f:cng?.33f:.39f,h=bus?.53f:cng?.38f:.31f;
        m.Box(0,h*.37f,0,w,h*.51f,l,color,0,.045f);
        float cab=bus?l*.96f:cng?l*.83f:l*.67f;
        m.Box(0,h*.747f,-.025f,w*.94f,h*.41f,cab,0x233f4c);
        m.Box(0,h*.98f,-.025f,w,.063f,cab,cng?0x172d36:bus?0xfff3d3:color,0,.025f);
        if(bus)
        {
            m.Box(0,h*1.056f,0,.36f,.055f,.86f,color);
            for(int i=-3;i<=3;i++) m.Box(0,h*.75f,i*.215f,w,.24f,.028f,color);
            m.Box(0,h*.375f,0,w+.01f,.049f,l+.005f,0xffc64f);
        }
        for(int side=-1;side<=1;side+=2)
        {
            m.Box(w*.31f*side,.155f,l*.5f,.093f,.06f,.021f,0x1fff2be);
            m.Box(w*.31f*side,.155f,-l*.5f,.073f,.06f,.021f,0x1ed5538);
            for(int axle=-1;axle<=1;axle+=2)
                m.Oval(w*.45f*side,.085f,l*.325f*axle,.09f,.18f,.18f,0x24303a,0,0,8);
        }
        return m.BuildMesh(bus?"City bus":cng?"CNG":"Taxi");
    }

    public void Draw(int type,Vector2 metres,Vector2 direction,float scale=1)
    {
        var along=At(direction).normalized;
        if(along.sqrMagnitude<.01f) return;
        var point=At(metres*Units,.048f)+Vector3.Cross(along,Vector3.up)*.18f;
        Graphics.DrawMesh(vehicles[type],Matrix4x4.TRS(point,Quaternion.LookRotation(along),Vector3.one*scale),clay,Neighbourhood.Layer,camera);
    }

    public void Render(Vector2 focus,float radius,float minutes,bool following)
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
                int frame=(int)(minutes*87+seed)%8;
                Graphics.DrawMesh(footTraffic[seed%5,frame],At(feet,.038f),Quaternion.LookRotation(heading),clay,Neighbourhood.Layer,camera);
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
}
