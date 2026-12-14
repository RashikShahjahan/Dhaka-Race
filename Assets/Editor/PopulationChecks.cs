using System;
using System.IO;
using System.Collections.Generic;
using System.Linq;
using UnityEngine;
using static CityPopulation;

public static class PopulationChecks
{
    static void Expect(bool ok,string problem)
    {
        if(!ok) throw new InvalidDataException("Population: "+problem);
    }

    static void CheckContacts(Dhaka city)
    {
        var sites=new Dictionary<Vector2Int,List<CityScenery.Site>>();
        var contacts=new StreetContacts(city,sites);
        var origin=city.home.Point*StreetPlan.Units;
        const float gap=2*StreetContacts.Radius;
        contacts.Begin(origin,true);
        contacts.Explorer(origin);
        var walker=contacts.Walker(origin,Vector2.up);
        var customer=contacts.Walker(origin,Vector2.zero);
        Expect(Vector2.Distance(walker,origin)>=gap && Vector2.Distance(customer,origin)>=gap &&
            Vector2.Distance(customer,walker)>=gap,"Coincident people separate");
        contacts.Begin(origin,true);
        contacts.Explorer(origin);
        contacts.Walker(origin+Vector2.right*.5f,Vector2.zero);
        var stop=contacts.Move(origin,Vector2.right);
        Expect(Mathf.Abs(stop.x-origin.x-(.5f-gap))<.002f,"Long step stops at customer");
        contacts.Begin(origin,true);
        Expect(Vector2.Distance(contacts.Move(stop,Vector2.right*.5f),stop)>.49f,"Retired people release space");

        var forward=new Vector2(.6f,-.8f);
        var side=new Vector2(.8f,.6f);
        sites[StreetPlan.Chunk(origin)]=new List<CityScenery.Site>{
            new CityScenery.Site{point=origin+side*.5f,yaw=36.87f,width=.4f,depth=1.8f,model=CityScenery.Shop}
        };
        contacts.Begin(origin,true);
        var slide=contacts.Move(origin,side*.6f+forward*.4f)-origin;
        Expect(Mathf.Abs(Vector2.Dot(slide,side)-(.3f-StreetContacts.Radius))<.003f &&
            Vector2.Dot(slide,forward)>.39f,"Slide along rotated shop");
        for(int frame=-12;frame<=12;frame++)
        {
            contacts.Begin(origin,true);
            contacts.Explorer(origin);
            var passing=contacts.Walker(origin+forward*(frame*.02f),forward);
            Expect(Vector2.Distance(origin,passing)>=gap && contacts.CanStand(passing) &&
                Vector2.Dot(passing-origin,side)<.001f,"Stay on the open side while passing a shop");
        }
        sites.Clear();
        contacts.Begin(origin,true);
        contacts.Vehicle(origin,forward,new Bounds(Vector3.zero,new Vector3(.4f,.5f,1.6f)),1);
        var clear=contacts.Explorer(origin);
        Expect(Mathf.Abs(Vector2.Dot(clear-origin,side))>=.2f+StreetContacts.Radius,"Vehicle separates idle explorer");
        Debug.Log("Street collision checks passed.");
    }

    public static void Run(Dhaka city)
    {
        CheckContacts(city);
        var sim=new CityPopulation(city);
        Expect(sim.population==10295786 && sim.coreSample==10296,"Census totals");
        Expect(sim.people.Length==12614 && sim.households==3637,"Sample");
        Expect(sim.people.Select(p=>p.district).Distinct().Count()==150,"Neighbourhood coverage");
        Expect(sim.density.Density(new Vector2(sim.density.x,sim.density.z))==29200,"Grid origin");
        foreach(var family in sim.people.GroupBy(p=>p.family))
        {
            Expect(family.First().age>=18 && family.All(p=>p.home==family.First().home),"Family home");
        }
        foreach(var group in sim.people.Where(p=>p.thana!=null).GroupBy(p=>p.thana))
            Expect(Math.Abs(group.Count()-group.Key.population/1000f)<2,"Sample distribution");
        sim.Advance(120,city.home);
        Expect(sim.totals[(int)Activity.Sleeping]>sim.people.Length*.9f && sim.totals[(int)Activity.Work]>0,"Night shifts");
        sim.Advance(1439,city.home);
        var night=sim.people.First(p=>p.nights && p.activity==Activity.Work);
        var location=night.position;
        sim.Advance(1440,city.home);
        Expect(night.position==location && night.activity==Activity.Work,"Shift across midnight");
        sim.Advance(480,city.home);
        var travellers=sim.people.Where(p=>p.activity==Activity.Travel).ToArray();
        Expect(travellers.Length>100,"Morning commute");
        var positions=travellers.Select(p=>p.position).ToArray();
        var plan=new StreetPlan(city,sim);
        Expect(plan.streets.Values.Sum(edges=>edges.Count)+plan.longEdges.Count==city.RoadCount,"3D street coverage");
        foreach(var place in city.places)
        {
            Expect(Vector2.Distance(city.World(city.UV(place.Point)),place.Point)<.01f,"Map projection");
            if(place.kind!="district") continue;
            var resident=sim.people.First(p=>p.district==place);
            var at=plan.Position(resident,480);
            Expect(Vector2.Distance(StreetPlan.Flat(StreetPlan.At(at)),at)<.001f,"Street projection");
        }
        Expect(travellers.Count(p=>Vector2.Distance(plan.Position(p,480.1f),plan.Position(p,480.8f))>.01f)>100,
            "Sub-minute movement");
        foreach(var p in travellers)
        {
            var visit=p.current;
            var start=plan.Position(p,visit.start);
            var arrival=plan.Position(p,visit.start+visit.travel);
            Expect(Vector2.Distance(start,plan.Position(p,visit.End))<.001f,"Return home");
            Expect(Vector2.Distance(arrival,plan.Station(p).Point)<.001f,"Venue arrival");
            Expect(Vector2.Distance(plan.Position(p,visit.start+visit.travel*.5f),
                visit.route.Position(city.Nodes,.5f)*StreetPlan.Units)<1.04f,"Footpath alignment");
        }
        var h=new Household();
        var buses=new Transit(city,h,sim);
        int from=buses.Closest(city.home.Point);
        int to=buses.Closest(city.places.First(p=>p.name=="Gulshan").Point);
        var line=buses.Plan(from,to);
        Expect(line!=null && line.nodes[0]==from && line.nodes.Last()==to && line.Length>5000,"Cross-city routing");
        Expect(buses.Plan(from,from)==null,"Identical stops");
        Expect(buses.Launch(line) && h.Available==2500-line.Cost,"Route budget");
        for(int i=0;i<5;i++) { h.Tick(city); buses.Tick(); }
        var reload=JsonUtility.FromJson<Household>(JsonUtility.ToJson(h));
        var resumed=new Transit(city,reload,sim);
        Expect(reload.lines[0].metres==line.metres && reload.lines[0].Length==line.Length,"Bus save");
        for(int i=0;i<500 && line.journeys<2;i++) { h.Tick(city); buses.Tick(); }
        Expect(line.journeys==2 && line.earnings>0 && !line.inbound,"Return service");
        var seated=sim.people.Where(p=>p.activity!=Activity.Travel).ToArray();
        Expect(seated.Select(p=>plan.Station(p).Point).Distinct().Count()==seated.Length,"Unique seats");
        Debug.Log("Street checks passed for "+city.places.Length+" destinations and "+travellers.Length+" journeys.");
        sim.Advance(481,city.home);
        Expect(travellers.Where((p,i)=>p.position!=positions[i]).Count()>100,"Trips advance");
        sim.Advance(660,city.home);
        Expect(sim.totals[(int)Activity.School]>500 && sim.totals[(int)Activity.Work]>1500,"Weekday activities");
        int weekday=sim.totals[(int)Activity.Work];
        sim.Advance(760,city.home);
        Expect(sim.totals[(int)Activity.Eating]>300,"Lunch breaks");
        sim.Advance(1080,city.home);
        Expect(sim.totals[(int)Activity.Visiting]>100 && sim.totals[(int)Activity.Shopping]>100,"Evening errands and visits");
        sim.Advance(5*1440+660,city.home);
        Expect(sim.totals[(int)Activity.School]==0 && sim.totals[(int)Activity.Work]<weekday,"Friday");
        for(int day=0;day<7;day++)
        {
            sim.Advance(day*1440+1190,city.home);
            Expect(sim.totals.Sum()==sim.people.Length,"Population conservation");
            foreach(var person in sim.people)
            {
                if(person.nights)
                {
                    Expect(person.previous.End<person.bed && person.bed<person.wake,"Overnight rest");
                    continue;
                }
                Expect(person.first.End<=person.bed && person.second.End<=person.bed && person.bed<1440,"Return home");
                Expect(person.second.route==null || person.first.End<=person.second.start,"Overlapping plans");
            }
        }
        sim.Advance(480,city.home);
        Expect(travellers.Select(p=>p.position).SequenceEqual(positions),"Reconstruct city from saved time");
        Debug.Log($"City checks passed for {sim.people.Length} residents, {sim.households} homes, {travellers.Length} morning trips.");
    }
}
