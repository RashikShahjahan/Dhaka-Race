using System;
using System.Collections.Generic;
using UnityEngine;

public partial class DhakaLife
{
    Vector2 Window(float width,float height,string title,string subtitle)
    {
        float x=(W-width)/2,y=(H-height)/2;
        var box=R(x,y,width,height);
        Card(box);
        Label(R(x+30,y+18,width-117,39),title,30);
        Label(R(x+31,y+58,width-65,28),subtitle,17,mutedInk,false,true);
        if(Button(R(x+width-72,y+21,49,40),"X") || (!box.Contains(pointer) && Click(R(0,0,W,H)))) Open(Panel.None);
        return new Vector2(x+30,y+103);
    }

    void Actions()
    {
        var r=home.Active;
        var choices=new List<(Plan p,string effect)> {
            (new Plan(TaskKind.Cook,"Make dal and rice",35),"Food  +  Cooking"),
            (new Plan(TaskKind.Nap,"Power nap",75),"Energy"),
            (new Plan(TaskKind.Sleep,"Sleep",420),"Full energy"),
            (new Plan(TaskKind.Shower,"Take a shower",25),"Full hygiene"),
            (new Plan(TaskKind.Read,"Read a novel",50),"Fun  +  Design"),
            (new Plan(TaskKind.Music,"Listen to music",40),"Fun"),
            (new Plan(TaskKind.Work,"Design commission",150),$"Earn up to Tk {r.Pay}"),
            (new Plan(TaskKind.Learn,"Practice design",80),"Design  +  Fun"),
            (new Plan(TaskKind.Chat,"Chat with "+home.Other.name,35),"Social  +  Friendship"),
            (new Plan(TaskKind.Meal,"Share egg fried rice",60,2*city.catalog["egg-rice"].price),"Food  +  Bond   ·   Tk "+(2*city.catalog["egg-rice"].price)),
            (new Plan(TaskKind.Garden,"Tend the garden",35),"Fun  +  Energy"),
            (new Plan(TaskKind.Call,"Call a friend",30),"Social")
        };
        if(station>=0) choices.RemoveAll(c=>c.p.Station!=station);
        int rows=(choices.Count+1)/2;
        var pos=Window(736,203+rows*75,station<0?r.name+"'s activities":Flat.Names[station]+"  ·  "+r.name,
            "Add up to four plans. Shared activities need both housemates free.");
        float x=pos.x,y=pos.y;
        for(int i=0;i<choices.Count;i++)
        {
            var choice=choices[i];
            var box=R(x+i%2*343,y+i/2*75,333,66);
            Fill(box,box.Contains(pointer)?0xffdf94:sand,13);
            Fill(R(box.x+13,box.y+14,5,38),new[]{coral,green,0x5caaca,0x9272cb,teal,coral,green,green,0xe36c7e}[choice.p.Station],3);
            Label(R(box.x+31,box.y+7,218,26),choice.p.title,19);
            Label(R(box.x+31,box.y+33,226,23),choice.effect,15,mutedInk);
            Label(R(box.x+251,box.y+14,72,38),choice.p.duration+" min",16,teal,true);
            if(Click(box)) Add(choice.p);
        }
        y+=rows*75+16;
        if(Button(R(x,y,160,49),"Order food",true)) Open(Panel.Pantry);
        if(Button(R(x+172,y,160,49),"Explore Dhaka")) Open(Panel.City);
        if(Button(R(x+344,y,160,49),"Neighbours")) Open(Panel.People);
        if(Button(R(x+516,y,160,49),station<0?"View plans":"All activities")) Open(station<0?Panel.Queue:Panel.Activities);
    }

    void Pantry()
    {
        var pos=Window(630,620,"Order food","Delivered to the flat   ·   Available Tk "+home.Available);
        var foods=new List<Dhaka.Item>();
        foreach(var item in city.catalog.Values)
            if(item.category=="snack" || item.category=="food" || item.category=="meal" || item.category=="drink") foods.Add(item);
        for(int j=0;j<8 && j+page*8<foods.Count;j++)
        {
            var item=foods[j+page*8];
            var row=R(pos.x,pos.y+55*j,570,47);
            Fill(row,row.Contains(pointer)?0xffdf94:sand,13);
            Label(R(row.x+15,row.y+1,285,26),item.name,18);
            Label(R(row.x+15,row.y+24,285,20),item.vendor??"Local shop",13,mutedInk);
            Label(R(row.x+307,row.y,145,47),item.unit,16,mutedInk);
            Label(R(row.x+456,row.y,99,47),"Tk "+item.price,18,teal,true);
            if(Click(row)) Add(new Plan(TaskKind.Tea,item.name,item.category=="drink"?15:30,item.price){item=item.id});
        }
        Pages(pos.x,pos.y+449,570,foods.Count);
    }
    void Pages(float x,float y,float width,int count)
    {
        int total=Mathf.Max(1,(count+7)/8);
        if(Button(R(x,y,75,39),"Prev",false,16)) page=(page+total-1)%total;
        Label(R(x+80,y,width-160,39),$"{page+1}  /  {total}",16,mutedInk,true);
        if(Button(R(x+width-75,y,75,39),"Next",false,16)) page=(page+1)%total;
    }

    void Queue()
    {
        var pos=Window(624,486,home.Active.name+"'s plans","Cancelling an outing after meeting someone still costs the outing fee.");
        var r=home.Joining(home.Active)?home.Other:home.Active;
        for(int i=0;i<r.queue.Count;i++)
        {
            Plan plan=r.queue[i];
            float y=pos.y+i*74;
            Fill(R(pos.x,y,564,66),sand,14);
            Label(R(pos.x+19,y+6,402,28),plan.title,19);
            Label(R(pos.x+19,y+32,402,26),$"{plan.duration-plan.elapsed} min remaining   ·   Tk {plan.cost} reserved",16,mutedInk);
            if(Button(R(pos.x+448,y+12,102,42),"Cancel",true,16))
            {
                if(plan.met) home.funds-=plan.cost;
                r.queue.RemoveAt(i);
                break;
            }
        }
        if(r.queue.Count==0) Label(R(pos.x,pos.y+60,564,88),"Nothing planned yet",21,mutedInk,true);
        if(Button(R(pos.x,pos.y+308,564,46),"Add an activity",true)) Open(Panel.Activities);
    }
    void Decor()
    {
        var pos=Window(622,570,"Make it home","Choose a textile palette for free. Upgrades add 12 Fun per use.");
        for(int i=0;i<3;i++)
            if(Button(R(pos.x+191*i,pos.y,180,45),new[]{"Jade","Hibiscus","Indigo"}[i],home.palette==i))
            {
                home.palette=i;
                Furnish();
                Open(Panel.None);
            }
        int index=0;
        foreach(var entry in new[]{ (0,"Pressure cooker",620), (1,"Woven bedside rug",890), (3,"Indoor palms",480), (4,"Second monitor",1800) })
        {
            int bit=1<<entry.Item1;
            bool owned=(home.upgrades&bit)!=0;
            float y=pos.y+78+index++*77;
            Label(R(pos.x,y+3,315,30),entry.Item2,21);
            Label(R(pos.x,y+31,315,23),Flat.Names[entry.Item1],16,mutedInk);
            if(Button(R(pos.x+404,y+5,158,44),owned?"Installed":"Tk "+entry.Item3,!owned) && !owned)
            {
                if(home.Available<entry.Item3) { Notify("Not enough unreserved money"); return; }
                home.funds-=entry.Item3;
                home.upgrades|=bit;
                Furnish();
                Open(Panel.None);
                Play("chime");
            }
        }
        Label(R(pos.x,pos.y+393,562,37),"Available   Tk "+home.Available,20,teal,true);
    }

    void CityPanel()
    {
        var pos=Window(1080,719,"Explore Dhaka",home.Active.name+"   ·   Choose a pin or search all 201 locations. Outings include the return home.");
        var area=R(pos.x,pos.y,535,535);
        GUI.DrawTexture(area,map);
        float x=pos.x+554, y=pos.y;
        Vector2 Point(Dhaka.Place place) => area.position+city.UV(place.Point)*area.width;
        int over=-1;
        float best=19;
        for(int i=0;i<city.places.Length;i++)
        {
            var place=city.places[i];
            var v=Point(place);
            float distance=Vector2.Distance(pointer,v);
            if(distance<best && area.Contains(pointer)) { best=distance; over=i; }
            bool district=place.kind=="district";
            Dot(v.x,v.y,district?5:8,district?teal:coral);
        }
        if(area.Contains(pointer) && input.type==EventType.ScrollWheel && input.delta.y<0)
        {
            EnterStreet(city.World((pointer-area.position)/area.width));
            input.Use();
            return;
        }
        if(over!=-1 && Click(area)) destination=over;
        var pin=Point(city.places[destination]);
        Dot(pin.x,pin.y,22,cream);
        Dot(pin.x,pin.y,16,coral);
        Dot(pin.x,pin.y,6,cream);
        if(over>=0) Hint(Point(city.places[over]),city.places[over].name);
        Label(R(pos.x,pos.y+542,261,27),"© OpenStreetMap contributors   ·   ODbL 1.0",15,mutedInk);
        Label(R(pos.x,pos.y+568,261,25),$"Home density   ·   {population.density.Density(city.places[destination].Point):N0}/km²",16,teal);
        if(Button(R(pos.x+402,pos.y+546,133,46),"Explore 3D",true,17))
        {
            EnterStreet(city.places[destination].Point,-1,true);
            return;
        }
        if(Button(R(pos.x+272,pos.y+546,122,46),"City life",false,17))
        {
            WatchNearby(city.places[destination]);
            centre=city.UV(city.places[destination].Point);
            magnification=6;
            Open(Panel.Life);
        }
        var search=R(x,y,466,42);
        Fill(search,sand,12);
        if(searchStyle==null)
            searchStyle=new GUIStyle(GUI.skin.textField){font=normal.font,fontSize=18,alignment=TextAnchor.MiddleLeft,padding=new RectOffset(12,4,0,0),
                normal=new GUIStyleState{textColor=Pottery.C(ink)},focused=new GUIStyleState{textColor=Pottery.C(ink)},hover=new GUIStyleState{textColor=Pottery.C(ink)}};
        string updated=GUI.TextField(search,query,55,searchStyle);
        if(updated!=query) { query=updated;page=0; }
        if(query.Length==0) Label(R(x+15,y,426,42),"Search neighbourhoods and landmarks",16,mutedInk);
        var matches=new List<int>();
        for(int i=0;i<city.places.Length;i++)
        {
            int j=(i+150)%city.places.Length;
            if(city.places[j].name.IndexOf(query.Trim(),StringComparison.OrdinalIgnoreCase)>=0) matches.Add(j);
        }
        for(int i=0;i<8 && page*8+i<matches.Count;i++)
        {
            int id=matches[page*8+i];
            if(Button(R(x,y+53+i*41,466,36),city.places[id].name,id==destination,16)) destination=id;
        }
        if(matches.Count==0) Label(R(x,y+124,466,80),"No matching places",19,mutedInk,true);
        Pages(x,y+387,466,matches.Count);
        var dest=city.places[destination];
        int duration=city.Minutes(dest,home.clock);
        int price=city.catalog[dest.Pastime=="Picnic"?"paratha":"milk-tea"].price;
        Label(R(x,y+439,466,31),dest.name,22);
        Label(R(x,y+472,466,25),dest.Pastime+"   ·   "+duration+" min   ·   Tk "+price,17,teal);
        string perk=dest.Pastime=="Picnic" || dest.Pastime=="Tea with friends"?"Food":"Design";
        Label(R(x,y+500,466,24),"Fun  +  Social  +  "+perk+"   ·   Meet "+Neighbour.All[city.Contact(dest)].name,16,mutedInk);
        if(Button(R(x,y+542,466,48),"Plan outing",true)) Add(new Plan(TaskKind.Trip,dest.name,duration,price){place=destination});
    }
    GUIStyle searchStyle;

    void Settings()
    {
        var pos=Window(580,568,"Dhaka Life","Menus pause time except for the live City life view.");
        float x=pos.x,y=pos.y;
        if(Button(R(x,y,250,44),"Autonomy   "+(home.autonomy?"On":"Off"),home.autonomy)) home.autonomy=!home.autonomy;
        if(Button(R(x+268,y,252,44),"Sound   "+(muted?"Off":"On"),!muted)) muted=!muted;
        Label(R(x,y+72,520,30),"Click furniture to plan activities. Tab switches people.",18);
        Label(R(x,y+108,520,30),"Space pauses time. Use 1, 2 or 3 to change speed.",18);
        Label(R(x,y+144,520,30),"Scroll to zoom. Right-drag to turn the apartment.",18);
        Label(R(x,y+180,520,30),"L shows city life. M opens the map. A shows activities.",18);
        Label(R(x,y+232,520,29),"Design work pays less when hungry or exhausted.",17,mutedInk);
        Label(R(x,y+264,520,29),"Daily expenses use up to Tk 250 of unreserved money.",17,mutedInk);
        Label(R(x,y+313,520,29),"Autosaves every 45 seconds and on quit.",17,teal);
        if(Button(R(x,y+383,250,49),"Save & resume",true)) { Save(); Open(Panel.None); }
        if(Button(R(x+268,y+383,252,49),"Quit")) Application.Quit();
    }
}
