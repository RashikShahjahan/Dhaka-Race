using System.Collections.Generic;
using UnityEngine;
using static CityPopulation;

// Local coordinates are east/south in model units. Use the same projection for
// roads, room entrances, travellers and the map cursor.
public sealed class StreetPlan
{
    public const float Units=.08f, Lot=5.4f, Block=Lot*4;
    // Geographic distances are compressed. People and architecture use the
    // same local metre so a 1.75 m adult fits beneath a 2.21 m entrance.
    public const float ModelScale=.195f;
    public const float RickshawScale=ModelScale/.27f;
    public const float Pavement=.012f, SideStreet=.026f, MainRoad=.038f;
    public readonly Dictionary<Vector2Int,List<int>> streets=new Dictionary<Vector2Int,List<int>>();
    public readonly List<int> longEdges=new List<int>();
    public readonly Dictionary<Vector2Int,float> clearance=new Dictionary<Vector2Int,float>();
    public readonly Dictionary<Vector2Int,List<int>> rooms=new Dictionary<Vector2Int,List<int>>();
    readonly Dictionary<int,List<Vector2Int>> byNode=new Dictionary<int,List<Vector2Int>>();
    readonly Dictionary<(int,int),float> widths=new Dictionary<(int,int),float>();
    readonly Dictionary<(int,int),Vector2> outerCurbs=new Dictionary<(int,int),Vector2>();
    static (int,int) Link(int a,int b) => (Mathf.Min(a,b),Mathf.Max(a,b));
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
    public static float Width(int flags) => (flags&7)>=4?.95f:(flags&7)>=3?.73f:(flags&7)==2?.49f:.36f;
    public static Vector2Int Cell(Vector2 p) => Vector2Int.RoundToInt(p/Lot);
    public static Vector2Int Chunk(Vector2 p) => Vector2Int.FloorToInt(p/Block);

    // At walking scale even the step from the road to a shop is visible.
    // Match the strips and rounded ends drawn by Neighbourhood.RoadMesh.
    public float GroundHeight(Vector2 p)
    {
        float height=0;
        void Check(int e)
        {
            var a=city.Nodes[city.Edges[e]]*Units;
            var b=city.Nodes[city.Edges[e+1]]*Units;
            if(p.x<Mathf.Min(a.x,b.x)-1.12f || p.x>Mathf.Max(a.x,b.x)+1.12f ||
               p.y<Mathf.Min(a.y,b.y)-1.12f || p.y>Mathf.Max(a.y,b.y)+1.12f) return;
            var v=b-a;
            if(v.sqrMagnitude<.00001f) return;
            var nearest=a+v*Mathf.Clamp01(Vector2.Dot(p-a,v)/v.sqrMagnitude);
            int flags=city.Edges[e+2];
            float gap=Vector2.Distance(p,nearest)-Width(flags);
            if(gap<=0) height=Mathf.Max(height,(flags&7)>=3?MainRoad:SideStreet);
            else if(gap<=.16f) height=Mathf.Max(height,Pavement);
        }
        var chunk=Chunk(p);
        for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
            if(streets.TryGetValue(chunk+new Vector2Int(i,j),out var edges))
                foreach(int e in edges) Check(e);
        if(height<MainRoad) foreach(int e in longEdges) Check(e);
        return height;
    }

    public StreetPlan(Dhaka city,CityPopulation sim)
    {
        this.city=city;
        this.sim=sim;
        for(int e=0;e<city.Edges.Length;e+=3)
        {
            Vector2 a=city.Nodes[city.Edges[e]]*Units, b=city.Nodes[city.Edges[e+1]]*Units;
            var chunk=Chunk((a+b)*.5f);
            if(!streets.TryGetValue(chunk,out var list)) streets[chunk]=list=new List<int>();
            if((a-b).sqrMagnitude>Block*Block) longEdges.Add(e);
            else list.Add(e);
            float radius=Width(city.Edges[e+2]);
            widths[Link(city.Edges[e],city.Edges[e+1])]=radius;
            // Divided roads can have two nearby parallel paths. Prefer the
            // outside pavement if one side falls on the other carriageway.
            if(radius>.6f)
            {
                var dir=(b-a).normalized;
                var offset=new Vector2(dir.y,-dir.x)*(radius+.08f);
                var mid=(a+b)*.5f;
                bool Road(Vector2 p) => city.Land(city.Index(p/Units)).g>0;
                bool left=Road(mid+offset),right=Road(mid-offset);
                if(left!=right) outerCurbs[Link(city.Edges[e],city.Edges[e+1])]=left?-offset:offset;
            }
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
        var children=new Dictionary<Citizen,List<Citizen>>();
        foreach(var p in sim.people)
        {
            if(p.companion==null) continue;
            if(!children.TryGetValue(p.companion,out var group)) children[p.companion]=group=new List<Citizen>();
            group.Add(p);
        }
        foreach(var p in sim.people)
        {
            if(p.companion!=null) continue;
            int primary=p.primary.nodes[^1],local=p.local.nodes[^1];
            children.TryGetValue(p,out var group);
            int party=1+(group?.Count??0);
            seats[p.id,1]=Reserve(primary,p.id,primary==local?party:1);
            seats[p.id,2]=primary==local?seats[p.id,1]:Reserve(local,p.id,party);
            // Small children only travel on their companion's second visit.
            if(group!=null) foreach(var child in group)
                seats[child.id,1]=seats[child.id,2]=Reserve(local,child.id);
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

    Seat Reserve(int node,int id,int party=1)
    {
        if(!byNode.TryGetValue(node,out var lots)) byNode[node]=lots=new List<Vector2Int>();
        Vector2 point=city.Nodes[node]*Units;
        Vector2Int origin=Cell(point), bestLot=origin;
        if(lots.Count==0 || rooms[lots[^1]].Count+party>6)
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

    // A room lists reserved seats, including people who are currently away.
    // Pick one pair seated side by side, rotating the first choice each exchange.
    public (int left,int right) Conversation(Vector2Int lot,int round)
    {
        var seatsHere=rooms[lot];
        for(int i=0;i<seatsHere.Count;i++)
        {
            int n=(round+i)%seatsHere.Count;
            if(n%3==2 || n+1==seatsHere.Count) continue;
            var a=sim.people[seatsHere[n]];
            var b=sim.people[seatsHere[n+1]];
            if(a.activity!=b.activity || Station(a).lot!=lot || Station(b).lot!=lot) continue;
            if(a.activity==Activity.Home && a.family==b.family ||
               a.activity==Activity.Visiting && a.current.route.venue==b.current.route.venue)
                return (a.id,b.id);
        }
        return (-1,-1);
    }

    public Vector2 Position(Citizen p,float minute)
    {
        if(p.activity!=Activity.Travel) return Station(p).Point;
        var visit=p.current;
        float progress=visit.Progress(minute);
        // Include short walks between the road network and each doorway.
        float leg=.42f/visit.travel;
        Vector2 footpath=Sidewalk(visit.route,Mathf.Clamp(progress,leg,1-leg));
        if(progress<leg) return Vector2.Lerp(seats[p.id,0].Point,footpath,progress/leg);
        if(progress>1-leg) return Vector2.Lerp(footpath,Station(p).Point,(progress-1+leg)/leg);
        return footpath;
    }

    public Vector2 Direction(Citizen p,float minute) => Position(p,minute+.015f)-Position(p,minute-.015f);

    // Average both adjoining normals at bends to keep footsteps continuous.
    public Vector2 Sidewalk(Route route,float progress)
    {
        var nodes=route.nodes;
        if(nodes.Length<2 || route.Length==0) return city.Nodes[nodes[0]]*Units;
        int i=route.Segment(progress);
        Vector2 A(int k) => city.Nodes[nodes[k]]*Units;
        Vector2 Offset(int k)
        {
            var link=Link(nodes[k],nodes[k+1]);
            if(outerCurbs.TryGetValue(link,out var curb)) return curb;
            var v=(A(k+1)-A(k)).normalized;
            float width=widths[link]+.08f;
            return new Vector2(v.y,-v.x)*width;
        }
        var side=Offset(i);
        var left=i>0?(Offset(i-1)+side)*.5f:side;
        var right=i+2<nodes.Length?(Offset(i+1)+side)*.5f:side;
        var point=route.Position(city.Nodes,progress)*Units;
        float start=Vector2.Distance(A(i),point),end=Vector2.Distance(point,A(i+1));
        if(start+end<2) return point+Vector2.Lerp(left,right,start/Mathf.Max(start+end,.001f));
        return point+(start<1?Vector2.Lerp(left,side,start):Vector2.Lerp(right,side,end));
    }
}
