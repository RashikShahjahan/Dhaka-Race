using System;
using UnityEngine;

public sealed class Neighbour
{
    public readonly string name, area, line, activity;
    public readonly int voice;
    Neighbour(string name, string area, int voice, string line, string activity)
    {
        this.name=name;
        this.area=area;
        this.voice=voice;
        this.line=line;
        this.activity=activity;
    }
    public static readonly Neighbour[] All = {
        new Neighbour("Rumi","Ahsan Manzil",44,"I'm sketching the pink dome of Ahsan Manzil from the river.","Trade sketches"),
        new Neighbour("Fahim","Mirpur",45,"I want our local team to train like the big players in Mirpur.","Join practice"),
        new Neighbour("Joya","Nilkhet Book Market",46,"I went to Nilkhet for a dictionary and came back with five books.","Swap books"),
        new Neighbour("Sami","Dhanmondi Lake",47,"I was sketching by the water. Just as I got the light right, the wind picked up.","Help finish the drawing"),
        new Neighbour("Mita","Kamalapur Railway Station",48,"I'm making a tiny model of Kamalapur station. The roof alone took three Fridays.","Build the model"),
        new Neighbour("Anik","Karwan Bazar",49,"Visit Karwan Bazar at dawn sometime. I came back with a basket of lemons.","Make lemonade"),
        new Neighbour("Tania","Bimanbandar",50,"I'm keeping track of every plane that lands at the airport.","Watch the planes"),
        new Neighbour("Ratul","Shahbagh",51,"I'm choosing flowers in Shahbagh for my parents' anniversary.","Arrange a bouquet"),
        new Neighbour("Shirin","Lalbagh Fort",52,"I'm drawing Lalbagh Fort with just two pencils, brick red and green.","Try two colours"),
        new Neighbour("Arif","Uttara",20,"My rooftop garden grew its first chilli. Everyone in the house knows about it.","Exchange seeds")
    };
}

public partial class DhakaLife
{
    int contact;
    Resident visitor;
    AudioSource music, voice;

    void CheckEncounters()
    {
        foreach(var person in home.people)
        {
            var plan=person.Current;
            if(!home.Visiting(person) || plan.met) continue;
            plan.met=true;
            visitor=person;
            contact=city.Contact(city.places[plan.place]);
            Open(Panel.Encounter);
            Speak();
            return;
        }
    }
    void Speak()
    {
        if(muted || preview) return;
        voice.clip=Resources.Load<AudioClip>("Voices/story"+Neighbour.All[contact].voice);
        voice.Play();
    }
    void Encounter()
    {
        var friend=Neighbour.All[contact];
        var pos=Window(714,390,friend.name+"  ·  "+visitor.Current.title,
            visitor.name+" ran into "+friend.name+" on the way.   ·   Friendship "+visitor.friends[contact]+"/100");
        float x=pos.x,y=pos.y;
        Fill(R(x,y,654,76),sand,16);
        Label(R(x+14,y+3,626,68),friend.line,18,ink,true,true);
        if(Button(R(x,y+94,654,40),"Replay Bangla voice",false,16)) Speak();
        if(Button(R(x,y+162,318,53),friend.activity,true))
        {
            visitor.craft++;
            Connect(12);
        }
        if(Button(R(x+336,y+162,318,53),"Stay and chat",true))
        {
            visitor.social+=20;
            visitor.Clamp();
            Connect(25);
        }
        Label(R(x,y+220,318,30),"+1 Design   ·   +12 Friendship",16,mutedInk,true);
        Label(R(x+336,y+220,318,30),"+20 Social   ·   +25 Friendship",16,mutedInk,true);
    }
    void Connect(int amount)
    {
        visitor.friends[contact]=Math.Min(100,visitor.friends[contact]+amount);
        home.news=visitor.name+" and "+Neighbour.All[contact].name+"   ·   "+visitor.friends[contact]+"/100";
        Open(Panel.None);
    }

    void People()
    {
        var pos=Window(668,687,home.Active.name+"'s neighbours","Meet people on outings. At 25 friendship you can call them from home.");
        for(int i=0;i<Neighbour.All.Length;i++)
        {
            var friend=Neighbour.All[i];
            float x=pos.x,y=pos.y+55*i;
            int score=home.Active.friends[i];
            Label(R(x,y,109,45),friend.name,19);
            Label(R(x+110,y,223,45),friend.area,16,mutedInk);
            Fill(R(x+347,y+17,93,10),sand,5);
            Fill(R(x+347,y+17,score*.93f,10),coral,5);
            Label(R(x+449,y,40,45),score.ToString(),17,teal,true);
            if(Button(R(x+499,y+3,109,39),score<25?"Visit":"Call",score>=25,17))
            {
                if(score>=25) Add(new Plan(TaskKind.Call,"Call "+friend.name,30){friend=i});
                else { destination=Array.FindIndex(city.places,p=>p.name==friend.area); Open(Panel.City); }
            }
        }
    }
}
