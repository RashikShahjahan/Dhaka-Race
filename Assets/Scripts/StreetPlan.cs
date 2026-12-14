using System.Collections.Generic;
using UnityEngine;
using static CityPopulation;

// Local coordinates are east/south in model units. Use the same projection for
// roads, room entrances, travellers and the map cursor.
public sealed class StreetPlan
{
    public const float Units=.08f, Lot=5.4f, Block=Lot*4;
    public readonly Dictionary<Vector2Int,List<int>> streets=new Dictionary<Vector2Int,List<int>>();
    public readonly Dictionary<Vector2Int,float> clearance=new Dictionary<Vector2Int,float>();
    public readonly Dictionary<Vector2Int,List<int>> rooms=new Dictionary<Vector2Int,List<int>>();
    readonly Dictionary<int,List<Vector2Int>> byNode=new Dictionary<int,List<Vector2Int>>();
    readonly Dhaka city;
    readonly CityPopulation sim;
    readonly Seat[,] seats;
    public struct Seat
    {
        public Vector2Int lot;
        public int number;
        public Vector2 Point;
    }
    public static Vector3 At(Vector2 p,float height=0) => new Vector3(p.x,height,-p.y);
    public static Vector2 Flat(Vector3 p) => new Vector2(p.x,-p.z);
    public static float Width(int flags) => (flags&7)>=4?1.22f:(flags&7)>=3?.93f:.56f;
    public static Vector2Int Cell(Vector2 p) => Vector2Int.RoundToInt(p/Lot);
    public static Vector2Int Chunk(Vector2 p) => Vector2Int.FloorToInt(p/Block);

    public StreetPlan(Dhaka city,CityPopulation sim)
    {
        this.city=city;
        this.sim=sim;
        for(int e=0;e<city.Edges.Length;e+=3)
        {
            Vector2 a=city.Nodes[city.Edges[e]]*Units, b=city.Nodes[city.Edges[e+1]]*Units;
            var chunk=Chunk((a+b)*.5f);
            if(!streets.TryGetValue(chunk,out var list)) streets[chunk]=list=new List<int>();
            list.Add(e);
            float radius=Width(city.Edges[e+2]);
            int n=Mathf.Max(1,Mathf.CeilToInt((a-b).magnitude));
            for(int i=0;i<=n;i++)
            {
                Vector2 point=Vector2.Lerp(a,b,(float)i/n);
                var cell=Cell(point);
                for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++)
                {
                    var c=cell+new Vector2Int(x,y);
                    float distance=Vector2.Distance(point,(Vector2)c*Lot)-radius;
                    if(!clearance.TryGetValue(c,out float old) || old>distance) clearance[c]=distance;
                }
            }
        }

        seats=new Seat[sim.people.Length,3];
        // Allocate stable places in cutaways before the clock starts, so a family
        // member leaving or arriving never moves anyone else's furniture.
        foreach(var p in sim.people) seats[p.id,0]=Reserve(p.primary.nodes[0],p.id);
        foreach(var p in sim.people)
        {
            seats[p.id,1]=Reserve(p.primary.nodes[p.primary.nodes.Length-1],p.id);
            int end=p.local.nodes[p.local.nodes.Length-1];
            seats[p.id,2]=end==p.primary.nodes[p.primary.nodes.Length-1]?seats[p.id,1]:Reserve(end,p.id);
        }
        foreach(var p in sim.people)
        for(int i=0;i<3;i++)
        {
            ref Seat seat=ref seats[p.id,i];
            int count=rooms[seat.lot].Count;
            float x=count==1?0:count==2?(seat.number-.5f)*1.65f:(seat.number%3-1)*1.61f;
            float y=count<=3?.12f:seat.number<3?-.98f:1.33f;
            seat.Point=(Vector2)seat.lot*Lot+new Vector2(x,y);
        }
    }

    Seat Reserve(int node,int id)
    {
        if(!byNode.TryGetValue(node,out var lots)) byNode[node]=lots=new List<Vector2Int>();
        Vector2 point=city.Nodes[node]*Units;
        Vector2Int origin=Cell(point), bestLot=origin;
        if(lots.Count==0 || rooms[lots[lots.Count-1]].Count>=6)
        {
            float best=float.MaxValue;
            for(int reach=2;best==float.MaxValue;reach++)
            for(int x=-reach;x<=reach;x++) for(int y=-reach;y<=reach;y++)
            {
                var c=origin+new Vector2Int(x,y);
                if(rooms.ContainsKey(c)) continue;
                var center=(Vector2)c*Lot;
                float score=Vector2.Distance(point,center);
                if(clearance.TryGetValue(c,out float gap)) score+=Mathf.Max(0,2.85f-gap)*5f+Mathf.Max(0,1.4f-gap)*15f;
                if(city.Surface(center/Units)==2) score+=40;
                if(score<best) { best=score; bestLot=c; }
            }
            lots.Add(bestLot);
            rooms[bestLot]=new List<int>();
        }
        var key=lots[lots.Count-1];
        var people=rooms[key];
        int slot=people.IndexOf(id);
        if(slot<0) { slot=people.Count; people.Add(id); }
        return new Seat {lot=key,number=slot};
    }

    public int Present(Vector2Int lot)
    {
        if(!rooms.TryGetValue(lot,out var list)) return -1;
        foreach(int id in list)
        {
            var p=sim.people[id];
            if(p.activity!=Activity.Travel && Station(p).lot==lot) return id;
        }
        return -1;
    }

    public Seat Station(Citizen p) => seats[p.id,!p.Outside?0:p.current.route==p.primary?1:2];

    public Vector2 Position(Citizen p,float minute)
    {
        if(p.activity!=Activity.Travel) return Station(p).Point;
        var visit=p.current;
        float progress=visit.Progress(minute);
        // Include short walks between the road network and each doorway.
        float leg=.42f/visit.travel;
        if(progress<leg) return Vector2.Lerp(seats[p.id,0].Point,visit.route.Position(city.Nodes,leg)*Units,progress/leg);
        if(progress>1-leg)
        {
            return Vector2.Lerp(visit.route.Position(city.Nodes,1-leg)*Units,Station(p).Point,(progress-1+leg)/leg);
        }
        return visit.route.Position(city.Nodes,progress)*Units;
    }
}
