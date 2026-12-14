using System;
using System.Collections.Generic;
using System.IO;
using UnityEngine;

// Synthetic people are a stable sample. The input tables describe areas, never individuals.
public sealed class CityPopulation
{
    [Serializable] public class Thana { public string name; public int population, under10; }
    [Serializable] public class District { public string name, region, thana; }
    [Serializable] public class Census { public int year; public Thana[] thanas; public District[] districts; }
    [Serializable] public class Grid
    {
        public float x, z, dx, dz;
        public int year, width, height;
        public int[] peoplePerKm2;

        public int Density(Vector2 point)
        {
            float u = Mathf.Clamp((point.x-x)/dx, 0, width-1);
            float v = Mathf.Clamp((point.y-z)/dz, 0, height-1);
            int left = Math.Min((int)u, width-2), top = Math.Min((int)v, height-2);
            int k = top*width + left;
            float a = Mathf.Lerp(peoplePerKm2[k], peoplePerKm2[k+1], u-left);
            float b = Mathf.Lerp(peoplePerKm2[k+width], peoplePerKm2[k+width+1], u-left);
            return Mathf.RoundToInt(Mathf.Lerp(a,b,v-top)/100)*100;
        }
    }
    [Serializable] public class Venue
    {
        public string name, category;
        public int x, z;
        public string Label => string.IsNullOrEmpty(name) ? category : name;
    }
    [Serializable] class DirectoryData { public Venue[] venues; }

    public enum Activity { Home, Sleeping, School, Work, Shopping, Visiting, Travel, Eating }
    public enum Role { AtHome, Student, Worker }

    public class Route
    {
        public readonly Venue venue;
        public readonly int[] nodes;
        readonly float[] cumulative;
        public float Length => cumulative[cumulative.Length-1];

        public Route(BinaryReader reader, Venue[] venues, Vector2[] graph)
        {
            venue = venues[reader.ReadUInt16()];
            nodes = new int[reader.ReadUInt16()];
            cumulative = new float[nodes.Length];
            for (int i=0;i<nodes.Length;i++)
            {
                nodes[i]=reader.ReadInt32();
                if(i>0) cumulative[i]=cumulative[i-1]+Vector2.Distance(graph[nodes[i-1]],graph[nodes[i]]);
            }
        }

        public int Segment(float progress)
        {
            int hi=Array.BinarySearch(cumulative,progress*Length);
            return Mathf.Clamp((hi<0?~hi:hi)-1,0,nodes.Length-2);
        }

        public Vector2 Position(Vector2[] graph,float progress)
        {
            float along = progress*Length;
            if(along<=0) return graph[nodes[0]];
            if(along>=Length) return graph[nodes[nodes.Length-1]];
            int hi = Array.BinarySearch(cumulative,along);
            if(hi>=0) return graph[nodes[hi]];
            hi = ~hi;
            float t = Mathf.InverseLerp(cumulative[hi-1],cumulative[hi],along);
            return Vector2.Lerp(graph[nodes[hi-1]],graph[nodes[hi]],t);
        }
    }

    // A visit includes the outward journey, a stay and the return along the same path.
    public struct Visit
    {
        public Route route;
        public Activity purpose;
        public int start, travel, stay;
        public int End => start+travel*2+stay;
        public bool Contains(int minute) => route!=null && minute>=start && minute<End;
        public bool EnRoute(int minute) => minute<start+travel || minute>=End-travel;
        public float Progress(float minute) => Mathf.Clamp01(Mathf.Min(minute-start,End-minute)/travel);
    }

    public class Citizen
    {
        public int id, family, age;
        public Role role;
        public Dhaka.Place district;
        public Thana thana;
        public Route primary, local;
        public Citizen companion;
        public bool leisure;
        public Vector2 home, position;
        public Visit first, second, current, previous;
        public bool nights;
        public int wake, bed, dinner;
        public Activity activity;
        public bool Outside => current.route!=null;
        public string Name => firstNames[id%firstNames.Length]+" "+surnames[family%surnames.Length];
        static readonly string[] firstNames={"Runa","Arman","Farah","Imran","Shila","Tuhin","Nadia","Sohan","Nabila","Kamal",
            "Afsana","Raihan","Lamia","Ishaan","Rina","Tamim","Nusrat","Joy","Tithi","Hasan","Mousumi","Sajid","Keya","Shuvo"};
        static readonly string[] surnames={"Islam","Hasan","Rahman","Das","Sarker","Khan","Ahmed","Roy","Chowdhury","Haque","Karim","Bose","Hossain","Ali","Akter","Biswas"};

        Visit Stop(Dhaka city, int day, Route path, Activity purpose, int start, int stay)
        {
            float pace = path.Length<1000 ? 75 : 310/city.Congestion(district,day*1440+start);
            int travel = Mathf.Clamp(Mathf.CeilToInt(path.Length/pace)+3,5,80);
            return new Visit {route=path,purpose=purpose,start=start,stay=stay,travel=travel};
        }

        Visit Overnight(Dhaka city,int day)
        {
            if((day+id)%7==0) return default;
            return Stop(city,day,primary,Activity.Work,1240+id%87,465+id%36);
        }

        public void PlanDay(Dhaka city,int day)
        {
            // School and office weeks, staggered shifts and optional social stops are game rules.
            // Rebuild from ID and the saved day so loading never reshuffles the city.
            int phase = (int)((id*7919L+day*1723L+family*241L)%10007);
            bool weekend = day%7>=5;
            int shift = (id*47+family*11)%105 + phase%29;
            dinner=1140+(family*13+day*7)%91;
            first = second = previous = default;
            string category=primary.venue.category;
            nights=role==Role.Worker && ((category=="Hospital" || category=="Hotel") && id%3==0 ||
                category=="Pharmacy" && id%9==0);
            if(nights)
            {
                // A shift can straddle midnight. Carry its exact return leg into the next day.
                previous=Overnight(city,(day+6)%7);
                previous.start-=1440;
                first=Overnight(city,day);
                bed=Math.Max(405,previous.End+25);
                wake=bed+440;
                dinner=1130+phase%70;
                return;
            }
            if(companion!=null)
            {
                wake=405+phase%60;
                bed=Math.Max(dinner+32,1230);
                if(companion.second.route!=null && companion.second.End<bed) second=companion.second;
                return;
            }
            if(role==Role.Student && !weekend)
                first=Stop(city,day,primary,Activity.School,390+shift*2/3,295+id%75);
            else if(role==Role.Worker && (!weekend || (id+day)%5==0))
            {
                int start=category switch {
                    "Market" or "Bakery" or "Groceries" => 280+shift,
                    "Restaurant" or "Fast food" when id%2==0 => 700+shift,
                    _ => 410+shift
                };
                first=Stop(city,day,primary,Activity.Work,start,390+id%95);
                first.stay-=Math.Max(0,first.End-1380);
            }
            else if(role==Role.AtHome && phase%4!=0)
                first=Stop(city,day,primary,Activity.Shopping,405+phase%285,27+id%55);

            bool free = first.route==null;
            if(free || phase%5<3)
            {
                int start = free ? 540+phase%550 : Math.Max(first.End+36,975+phase%175);
                var extra=Stop(city,day,local,leisure?Activity.Visiting:Activity.Shopping,start,30+phase%68);
                if(extra.End < (age<16 ? 1230 : 1340)) second=extra;
            }
            wake=first.route!=null ? Math.Min(455,first.start-32-phase%30) : 415+phase%110;
            dinner=Math.Max(dinner,Math.Max(first.End,second.End)+5);
            bed=Math.Max(dinner+32,(age<16?1230:1305)+phase%93);
        }

        public void Update(int minute, Vector2[] graph)
        {
            current = previous.Contains(minute) ? previous : first.Contains(minute) ? first :
                second.Contains(minute) ? second : default;
            if(current.route==null)
            {
                position=home;
                bool asleep=nights ? minute>=bed && minute<wake : minute<wake || minute>=bed;
                bool meal=minute>=dinner && minute<dinner+30 || minute>=wake+10 && minute<wake+30;
                activity=asleep ? Activity.Sleeping : meal ? Activity.Eating : Activity.Home;
                return;
            }
            activity=current.EnRoute(minute)?Activity.Travel:current.purpose;
            int lunch=current.start+current.travel+current.stay/2;
            if((activity==Activity.Work || activity==Activity.School) && minute>=lunch && minute<lunch+25)
                activity=Activity.Eating;
            position=current.route.Position(graph,current.Progress(minute));
        }
    }

    public readonly Citizen[] people;
    public readonly Grid density;
    public readonly int[] totals = new int[8];
    public readonly int population, households, coreSample;
    public readonly Dictionary<string,Thana> byDistrict = new Dictionary<string,Thana>();
    public readonly int[] nearby = new int[8];
    public int NearbyCount { get; private set; }
    public int InArea { get; private set; }
    public int Clock { get; private set; } = -1;
    public Dhaka.Place Area { get; private set; }
    readonly Dhaka city;

    public CityPopulation(Dhaka city)
    {
        this.city=city;
        var census=Dhaka.Read<Census>("census.json");
        density=Dhaka.Read<Grid>("density.json");
        var venues=Dhaka.Read<DirectoryData>("venues.json").venues;
        foreach(var thana in census.thanas) population+=thana.population;
        foreach(var district in census.districts)
            byDistrict.Add(district.name,Array.Find(census.thanas,t=>t.name==district.thana));

        using var file=new BinaryReader(File.OpenRead(Dhaka.FilePath("routines.bin")));
        if(file.ReadUInt32()!=0x31594144) throw new InvalidDataException("Expected DAY1");
        people=new Citizen[file.ReadInt32()];
        Citizen adult=null;
        for(int i=0;i<people.Length;i++)
        {
            var p=new Citizen {
                id=i, family=file.ReadUInt16(), district=city.places[file.ReadByte()], age=file.ReadByte(),
                role=(Role)file.ReadByte(), leisure=file.ReadBoolean(),
                primary=new Route(file,venues,city.Nodes), local=new Route(file,venues,city.Nodes)
            };
            p.home=city.Nodes[p.primary.nodes[0]];
            // Families are stored together, with the accompanying adult first.
            if(adult==null || adult.family!=p.family) adult=p;
            if(p.age<5) p.companion=adult;
            p.thana=byDistrict[p.district.name];
            if(p.thana!=null) coreSample++;
            people[i]=p;
        }
        households=people[people.Length-1].family;
    }

    public void Advance(int clock, Dhaka.Place area)
    {
        if(clock==Clock && area==Area) return;
        int day=clock/1440;
        if(Clock<0 || day!=Clock/1440)
        {
            foreach(var person in people) person.PlanDay(city,day);
        }
        Area=area;
        Clock=clock;
        Array.Clear(totals,0,totals.Length);
        InArea=NearbyCount=0;
        Vector2 center=area.Point;
        foreach(var p in people)
        {
            p.Update(clock%1440,city.Nodes);
            totals[(int)p.activity]++;
            if(!p.Outside || (p.position-center).sqrMagnitude>650*650) continue;
            // A stable subset of nearby travellers and visitors appears in the diorama.
            InArea++;
            if(p.activity!=Activity.Travel && (p.activity==Activity.School || p.activity==Activity.Work || p.id%5!=0)) continue;
            if(NearbyCount<nearby.Length) nearby[NearbyCount++]=p.id;
        }
    }
}
