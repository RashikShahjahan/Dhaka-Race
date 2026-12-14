using System.Collections.Generic;
using UnityEngine;
using static StreetPlan;

// Lay out both sides of each road once, in map order. The chunk index is
// only for culling. Moving the camera never changes the choice of parcels.
public sealed class CityScenery
{
    public struct Site
    {
        public Vector2 point;
        public float yaw, width, height, depth;
        public int model;
    }
    public readonly Dictionary<Vector2Int,List<Site>> sites=new Dictionary<Vector2Int,List<Site>>();
    readonly Dictionary<Vector2Int,int> styles=new Dictionary<Vector2Int,int>();
    readonly Dhaka city;
    readonly CityPopulation.Grid density;
    readonly Vector3[] dimensions=new Vector3[designs.Length];
    readonly System.Random rng=new System.Random(1712);
    public const int Tree=16,Palm=17,Shop=18,Lamp=19,Rickshaw=20,Wires=21;
    public static readonly string[] designs={
        "old_0","old_1","old_2","old_3","suburb_0","suburb_1","suburb_2",
        "office_0","office_1","office_2","luxury_0","luxury_1","luxury_2",
        "mill_0","mill_1","mill_2","tree","palm","stall","lamp"
    };
    float Rand(float a,float b) => a+(b-a)*(float)rng.NextDouble();
    void Add(Vector2 point,float yaw,float width,float height,float depth,int model)
    {
        var key=Chunk(point);
        if(!sites.TryGetValue(key,out var list)) sites[key]=list=new List<Site>();
        list.Add(new Site{point=point,yaw=yaw,width=width,height=height,depth=depth,model=model});
    }

    int Design(Vector2 point)
    {
        var key=Chunk(point);
        if(!styles.TryGetValue(key,out int start))
        {
            start=city.District(point/Units).style switch {
                "old"=>0,"office"=>7,"luxury"=>10,"mill"=>13,_=>4
            };
            styles.Add(key,start);
        }
        if(rng.Next(5)==0) start=rng.Next(2)==0?4:0;
        return start+rng.Next(start==0?4:3);
    }

    // The same mask drives the skyline, terrain and distant roof colours.
    bool Free(int index,int radius)
    {
        for(int row=-radius;row<=radius;row++)
        for(int x=-radius;x<=radius;x++)
        {
            var sample=city.Land(index+row*city.Pitch+x);
            if(sample.r!=0 || sample.g!=0 || sample.b!=0) return false;
        }
        return true;
    }

    public CityScenery(Dhaka city,CityPopulation.Grid density,Mesh[] models)
    {
        this.city=city;
        this.density=density;
        for(int i=0;i<models.Length;i++) dimensions[i]=models[i].bounds.size*ModelScale;
        foreach(var p in city.places)
        {
            if(p.kind!="landmark") continue;
            int k=city.Index(p.Point);
            for(int y=-6;y<=6;y++) for(int x=-7;x<=7;x++) city.MarkBuilding(k+x+y*city.Pitch,155);
        }
        for(int row=0;row<3;row++)
        for(int e=0;e<city.Edges.Length;e+=3)
        {
            int flags=city.Edges[e+2];
            if((flags&8)!=0) continue;
            var a=city.Nodes[city.Edges[e]]*Units;
            var b=city.Nodes[city.Edges[e+1]]*Units;
            float length=(a-b).magnitude;
            if(length<.04f) continue;
            var along=(b-a)/length;
            float angle=Mathf.Atan2(along.y,along.x)*Mathf.Rad2Deg;
            float radius=Width(flags);
            // Park along the kerb, clear of junctions. Keep the original
            // seeded parcel and building sequence independent of street props.
            if(row==0 && length>2.35f && length<12 && e%5<2)
            {
                var sideward=new Vector2(-along.y,along.x)*(e%2==0?1:-1);
                var stop=a+along*(.89f+.08f*(e%7))+sideward*(radius+.2f);
                var ground=city.Land(city.Index(stop/Units));
                if(ground.r==0 && ground.g==0)
                    Add(stop,angle+(e%2==0?86:-87),.41f*RickshawScale,.606f*RickshawScale,.85f*RickshawScale,Rickshaw);
            }
            for(int side=-1;side<=1;side+=2)
            {
                var normal=new Vector2(-along.y,along.x)*side;
                float yaw=angle+(side>0?180:0);
                if(row==0 && length>4 && length<17)
                {
                    // Check both poles and the middle of the span. On divided
                    // roads the inside kerb may be another traffic lane.
                    var mid=(a+b)*.5f+normal*(radius+.19f);
                    var span=along*(length*.5f-1.1f);
                    bool Verge(Vector2 p)
                    {
                        var land=city.Land(city.Index(p/Units));
                        return land.r==0 && land.g==0 && land.b==0;
                    }
                    if(Verge(mid-span) && Verge(mid) && Verge(mid+span))
                        Add(mid,angle+90,.34f,1.67f,length-2.2f,Wires);
                }
                for(float d=Rand(.12f,2.23f);d<length;d+=Rand(1.96f,3.13f))
                {
                    var curb=a+along*d+normal*radius;
                    Vector2 point=curb+normal*(Rand(1.29f,1.89f)+row*2.86f);
                    if(row==0 && radius>.6f && rng.Next(4)==0 && city.Land(city.Index((curb+normal*.15f)/Units)).g==0)
                        Add(curb+normal*.13f,yaw-90,.77f,1.73f,.09f,Lamp);
                    Populate(point,yaw,row);
                }
            }
        }
        // Clumps in parks, gardens and open land away from road frontages.
        for(int i=0;i<425000;i++)
        {
            Vector2 metres=city.World(new Vector2(Rand(.14f,.85f),Rand(.03f,.98f)));
            int index=city.Index(metres);
            var sample=city.Land(index);
            if(sample.r>127 || sample.b!=0 || sample.g!=0) continue;
            if(sample.r==0 && (rng.Next(5)!=0 || density.Density(metres)<300)) continue;
            Shrub(metres*Units);
        }
        city.UploadTerrain();
    }

    void Shrub(Vector2 point)
    {
        bool palm=rng.Next(6)==0;
        float h=Rand(1.45f,3.13f),w=h*(palm?.53f:Rand(.69f,1.09f));
        Add(point,Rand(0,360),w,h,w,palm?Palm:Tree);
    }

    void Populate(Vector2 point,float yaw,int row)
    {
        int k=city.Index(point/Units);
        var surface=city.Land(k);
        if(k<0 || surface.r>127 || surface.b!=0 || surface.g!=0) return;
        float crowd=Mathf.Clamp01(density.Density(point/Units)/16200f);
        if(surface.r==0 && Rand(0,1)<.64f+crowd*.35f-.12f*row)
        {
            int r=rng.Next(3)==0 && Free(k,2)?2:Free(k,1)?1:0;
            if(r>0)
            {
                int model=Design(point);
                float w=Rand(1.48f,1.96f)+(r-1)*.95f;
                // Keep the original seeded parcels and road clearances. Only
                // the footprint adapts to its lot, never the floor heights.
                rng.NextDouble();
                if(model>=7 && model<=12) rng.NextDouble();
                Add(point,yaw,w,dimensions[model].y,w*Rand(.83f,1.07f),model);
                byte tint=(byte)rng.Next(100,240);
                for(int y=-r;y<=r;y++) for(int x=-r;x<=r;x++)
                    city.MarkBuilding(k+x+y*city.Pitch,tint);
                return;
            }
        }
        if(rng.Next(4)!=0) return;
        if(surface.r==0 && row==0 && rng.Next(4)==0)
        {
            var stall=dimensions[Shop];
            Add(point,yaw,stall.x,stall.y,stall.z,Shop);
        }
        else Shrub(point);
        city.MarkBuilding(k,16);
    }
}
