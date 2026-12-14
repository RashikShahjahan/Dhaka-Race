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
        const float clearance=gap+StreetContacts.Radius*.7f;
        sites[StreetPlan.Chunk(origin)]=new List<CityScenery.Site>{
            new CityScenery.Site{point=origin+side*(clearance+.2f),yaw=36.87f,width=.4f,depth=1.8f,model=CityScenery.Shop}
        };
        contacts.Begin(origin,true);
        var slide=contacts.Move(origin,side*.6f+forward*.4f)-origin;
        Expect(Mathf.Abs(Vector2.Dot(slide,side)-(clearance-StreetContacts.Radius))<.003f &&
            Vector2.Dot(slide,forward)>.39f,"Slide along rotated shop");
        var subject=StreetPlan.At(origin+side*(clearance-StreetContacts.Radius),StreetPlan.ModelScale*1.1f);
        var shop=StreetPlan.At(origin+side*(clearance+.2f));
        var size=new Vector3(.4f,2,1.8f);
        bool Hidden(float offset) => Neighbourhood.Obscures(subject,subject+StreetPlan.At(side*offset,.4f),shop,36.87f,size);
        Expect(!Hidden(-1) && !Hidden(.05f) && Hidden(1),"Only hide a shop between the camera and the player");
        for(int frame=-12;frame<=12;frame++)
        {
            contacts.Begin(origin,true);
            contacts.Explorer(origin);
            var passing=contacts.Walker(origin+forward*(frame*.02f),forward);
            Expect(Vector2.Distance(origin,passing)>=gap && contacts.CanStand(passing) &&
                Vector2.Dot(passing-origin,side)<.001f,"Stay on the open side while passing a shop");
        }
        foreach(bool wall in new[]{true,false})
        {
            if(!wall) sites.Clear();
            var identity=new object();
            StreetContacts.Step last=default;
            for(int frame=-40;frame<=40;frame++)
            {
                contacts.Begin(origin,true);
                contacts.Explorer(origin);
                var target=origin+forward*(frame*.02f);
                var step=contacts.Walk(identity,target,forward,.4f,0);
                Expect(contacts.CanStand(step.point) && Vector2.Distance(step.point,origin)>=gap,"Clear walking path");
                if(frame==-20)
                    Expect(Vector2.Distance(step.point,target)>gap*.25f && Mathf.Abs(Mathf.DeltaAngle(step.yaw,216.87f))>10,
                        "Turn into the pass before contact");
                if(frame>-40)
                {
                    float distance=Vector2.Distance(step.point,last.point);
                    Expect(distance<.028f && Mathf.Abs(Mathf.Repeat(step.cycle-last.cycle,1)*.4f-distance)<.001f,
                        "Smooth pass with distance-based steps");
                }
                last=step;
            }
            Expect(Vector2.Distance(last.point,last.target)<.001f,"Return to route");
            contacts.Begin(origin,true);
            var still=contacts.Walk(identity,last.target,forward,.4f,0);
            Expect(still.point==last.point && still.cycle==last.cycle,"No steps when stationary");

            var first=new object();
            var second=new object();
            for(int frame=-40;frame<=40;frame++)
            {
                contacts.Begin(origin,true);
                var delta=forward*(frame*.01f);
                var a=contacts.Walk(first,origin+delta,forward,.4f,0);
                var b=contacts.Walk(second,origin-delta,-forward,.4f,0);
                Expect(Vector2.Distance(a.point,b.point)>=gap && contacts.CanStand(b.point),"Oncoming walkers clear each other");
                if(frame>-40) Expect(Vector2.Distance(last.point,b.point)<.017f,"No snap during an oncoming pass");
                last=b;
            }
        }
        contacts.Begin(origin,true);
        contacts.Vehicle(origin,forward,new Bounds(Vector3.zero,new Vector3(.4f,.5f,1.6f)),1);
        var clear=contacts.Explorer(origin);
        Expect(Mathf.Abs(Vector2.Dot(clear-origin,side))>=.2f+StreetContacts.Radius,"Vehicle separates idle explorer");
        Debug.Log("Street collision checks passed.");
    }

    static void CheckStride()
    {
        var material=new Material(Resources.Load<Shader>("Terracotta"));
        var walker=new Housemate(8,material);
        try
        {
            walker.root.localScale=Vector3.one*(walker.SizeFor(8,30)*StreetPlan.ModelScale);
            float drift=0;
            for(int foot=0;foot<2;foot++)
            {
                Vector3 planted=default;
                for(int i=0;i<=30;i++)
                {
                    float cycle=.75f-.5f*foot+i/60f;
                    walker.Walk(Vector3.back*(cycle*walker.Stride),0,cycle*Housemate.CycleTime);
                    if(i==0) planted=walker.Sole(foot);
                    drift=Mathf.Max(drift,Vector3.Distance(planted,walker.Sole(foot)));
                }
            }
            Debug.Log($"Maximum planted foot drift on a straight walk: {drift:F4} model units.");
            Expect(drift<.02f,"Planted foot slides on a straight walk");
        }
        finally
        {
            UnityEngine.Object.DestroyImmediate(walker.root.gameObject);
            UnityEngine.Object.DestroyImmediate(material);
        }
    }

    static void CheckConversation(StreetPlan plan,CityPopulation sim)
    {
        int pairs=0;
        foreach(var lot in plan.rooms.Keys)
        {
            var (left,right)=plan.Conversation(lot,0);
            if(left<0) continue;
            var a=sim.people[left];
            var b=sim.people[right];
            Expect(left!=right && plan.Station(a).lot==lot && plan.Station(b).lot==lot &&
                a.activity==b.activity && (a.activity==Activity.Home || a.activity==Activity.Visiting),
                "Conversation needs two present, available residents");
            pairs++;
        }
        Expect(pairs>0,"No morning conversations");

        var actor=new Housemate(8,null);
        try
        {
            var bones=actor.root.GetComponentInChildren<SkinnedMeshRenderer>().bones;
            Vector3 Palm(int side) => actor.root.InverseTransformPoint(
                bones[Figure.Wrist+side].TransformPoint(0,-.074f,0));
            actor.Perform(Activity.Home,Vector3.zero,0,0);
            var rest=new[]{Palm(0),Palm(1)};
            int lifts=0,replies=0;
            for(int frame=0;frame<360;frame++)
            {
                float t=frame/30f;
                float first=Housemate.Gesture(t,false),reply=Housemate.Gesture(t,true);
                Expect(first*reply==0,"Simultaneous gestures");
                if(first>0) lifts++;
                if(reply>0) replies++;
                actor.Perform(Activity.Visiting,Vector3.zero,0,t,first);
                for(int side=0;side<2;side++)
                {
                    if(side==0 && first>0) continue;
                    Expect(Vector3.Distance(Palm(side),rest[side])<.005f &&
                        Vector3.Distance(Palm(side),new Vector3(side==0?-.11f:.11f,.645f,-.31f))<.04f,
                        "Idle hand left the lap");
                }
                if(first>.95f) Expect(Palm(0).y>.8f,"Speaker did not lift a hand");
            }
            Expect(lifts>0 && replies>0 && lifts+replies<120,"Conversation needs quiet intervals");
        }
        finally { UnityEngine.Object.DestroyImmediate(actor.root.gameObject); }
    }

    public static void Run(Dhaka city)
    {
        CheckContacts(city);
        CheckStride();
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
        CheckConversation(plan,sim);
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
        sim.Advance(1057,city.home);
        var child=sim.people[12557];
        Expect(child.current.route?.venue.Label=="Medicine Corner" && child.activity!=Activity.Travel &&
            plan.Station(child).lot==plan.Station(child.companion).lot,"Tuhin and Shila arrive together");
        for(int day=0;day<7;day++)
        {
            sim.Advance(day*1440+1190,city.home);
            Expect(sim.totals.Sum()==sim.people.Length,"Population conservation");
            int accompanied=0;
            float farthest=0;
            foreach(var person in sim.people)
            {
                if(person.nights)
                {
                    Expect(person.previous.End<person.bed && person.bed<person.wake,"Overnight rest");
                    continue;
                }
                Expect(person.first.End<=person.bed && person.second.End<=person.bed && person.bed<1440,"Return home");
                Expect(person.second.route==null || person.first.End<=person.second.start,"Overlapping plans");
                if(person.age>=5 || person.second.route==null) continue;
                var adult=person.companion;
                int arrival=person.second.start+person.second.travel;
                person.Update(arrival,city.Nodes);
                adult.Update(arrival,city.Nodes);
                var seat=plan.Station(person);
                var escort=plan.Station(adult);
                Expect(person.current.route==adult.current.route && seat.lot==escort.lot && seat.number!=escort.number,
                    "Accompanying child has a separate seat in the same room");
                farthest=Mathf.Max(farthest,Vector2.Distance(seat.Point/StreetPlan.Units,person.position));
                accompanied++;
                person.Update(1190,city.Nodes);
                adult.Update(1190,city.Nodes);
            }
            Debug.Log($"Day {day+1}: {accompanied} accompanied trips, farthest seat {farthest:F1} m from destination.");
            Expect(accompanied>0 && farthest<500,"Accompanied trips near destination");
        }
        sim.Advance(480,city.home);
        Expect(travellers.Select(p=>p.position).SequenceEqual(positions),"Reconstruct city from saved time");
        Debug.Log($"City checks passed for {sim.people.Length} residents, {sim.households} homes, {travellers.Length} morning trips.");
    }
}
