using System;
using System.Collections.Generic;
using UnityEngine;

// Lines store their road nodes and progress in metres so a saved bus never
// depends on a loaded neighbourhood or a particular frame rate.
[Serializable]
public class BusLine
{
    public int[] nodes;
    public float metres;
    public int passengers, journeys, earnings, color;
    public bool inbound;
    [NonSerialized] public float[] distances;
    [NonSerialized] public Dhaka.Place first,last;
    public float Length => distances[distances.Length-1];
    public string Name => first==last?first.name+" local":first.name+" – "+last.name;
    public int Cost => 240+Mathf.CeilToInt(Length*.08f);
    public Vector2 Point(Dhaka city,float d)
    {
        d=Mathf.Clamp(d,0,Length);
        int i=Array.BinarySearch(distances,d);
        if(i>=0) return city.Nodes[nodes[i]];
        i=~i;
        return Vector2.Lerp(city.Nodes[nodes[i-1]],city.Nodes[nodes[i]],Mathf.InverseLerp(distances[i-1],distances[i],d));
    }
    public void Prepare(Dhaka city)
    {
        distances=new float[nodes.Length];
        for(int i=1;i<nodes.Length;i++)
            distances[i]=distances[i-1]+Vector2.Distance(city.Nodes[nodes[i-1]],city.Nodes[nodes[i]]);
        first=city.District(city.Nodes[nodes[0]]);
        last=city.District(city.Nodes[nodes[nodes.Length-1]]);
    }
    public float Speed(Dhaka city,int clock) => 310/city.Congestion(inbound?last:first,clock);
    public float Position(Dhaka city,int clock,float fraction) =>
        Mathf.Clamp(metres+(inbound?-1:1)*Speed(city,clock)*fraction,0,Length);
}

public sealed class Transit
{
    public const int Limit=6;
    public static readonly int[] Colors={0xd94c39,0x127ab5,0x9c4fb0,0x138657,0xe5801a,0x384381};
    readonly Dhaka city;
    readonly Household home;
    readonly CityPopulation population;
    readonly List<int>[] roads;
    readonly int[] previous;
    readonly float[] distance;

    public Transit(Dhaka city,Household home,CityPopulation population)
    {
        this.city=city;
        this.home=home;
        this.population=population;
        roads=new List<int>[city.Nodes.Length];
        previous=new int[roads.Length];
        distance=new float[roads.Length];
        for(int e=0;e<city.Edges.Length;e+=3)
        {
            int a=city.Edges[e],b=city.Edges[e+1];
            (roads[a]??=new List<int>()).Add(b);
            (roads[b]??=new List<int>()).Add(a);
        }
        home.lines??=new List<BusLine>();
        foreach(var line in home.lines) line.Prepare(city);
    }

    public int Closest(Vector2 point)
    {
        int node=-1;
        float best=float.MaxValue;
        for(int i=0;i<roads.Length;i++)
        {
            if(roads[i]==null) continue;
            float d=(city.Nodes[i]-point).sqrMagnitude;
            if(d<best) { node=i;best=d; }
        }
        return node;
    }

    public BusLine Plan(int start,int end)
    {
        if(start==end) return null;
        // A* over the same two-way network as commuter journeys.
        var queue=new SortedSet<(float cost,int node)>();
        Array.Fill(distance,float.PositiveInfinity);
        queue.Add((0,start));
        distance[start]=0;
        var target=city.Nodes[end];
        while(queue.Count>0)
        {
            var item=queue.Min;
            queue.Remove(item);
            int node=item.node;
            if(node==end)
            {
                var path=new List<int>{end};
                while(node!=start) path.Add(node=previous[node]);
                path.Reverse();
                var result=new BusLine {nodes=path.ToArray(),color=home.lines.Count%Limit};
                result.Prepare(city);
                return result;
            }
            foreach(int next in roads[node])
            {
                float cost=distance[node]+Vector2.Distance(city.Nodes[node],city.Nodes[next]);
                if(cost>=distance[next]) continue;
                previous[next]=node;
                distance[next]=cost;
                queue.Add((cost+Vector2.Distance(city.Nodes[next],target),next));
            }
        }
        return null;
    }

    public int Demand(BusLine line)
    {
        var point=city.Nodes[line.nodes[line.inbound?line.nodes.Length-1:0]];
        int count=0;
        foreach(var p in population.people)
            if((p.position-point).sqrMagnitude<500*500 && p.activity!=CityPopulation.Activity.Sleeping)
                count+=p.activity==CityPopulation.Activity.Travel?3:1;
        return Mathf.Clamp(1+count/2+population.density.Density(point)/3500,1,36);
    }

    public bool Launch(BusLine line)
    {
        if(line==null || line.Length<300 || home.Available<line.Cost || home.lines.Count>=Limit) return false;
        for(int i=0;i<Limit;i++)
        {
            if(home.lines.Exists(l=>l.color==i)) continue;
            line.color=i;
            break;
        }
        home.funds-=line.Cost;
        line.passengers=Demand(line);
        home.lines.Add(line);
        return true;
    }

    public void Tick()
    {
        foreach(var line in home.lines)
        {
            line.metres=line.Position(city,home.clock-1,1);
            if(line.inbound?line.metres>0:line.metres<line.Length) continue;
            int income=Mathf.RoundToInt(line.passengers*(1.3f+line.Length*.00055f));
            home.funds+=income;
            line.earnings+=income;
            line.journeys++;
            line.inbound=!line.inbound;
            line.passengers=Demand(line);
        }
    }
}
