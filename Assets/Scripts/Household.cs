using System;
using System.Collections.Generic;
using UnityEngine;

public enum TaskKind { Cook, Nap, Sleep, Shower, Read, Music, Work, Learn, Chat, Meal, Call, Trip, Garden, Tea }

[Serializable]
public class Plan
{
    public TaskKind kind;
    public string title, item;
    public int duration, cost, place = -1, elapsed;
    public bool automatic, met;
    // Meeting commits the fee. Only answering clears the pending choice.
    public bool pendingEncounter;
    public int friend = -1;
    public Plan(TaskKind kind, string title, int minutes, int cost = 0)
    {
        this.kind = kind;
        this.title = title;
        duration = minutes;
        this.cost = cost;
    }
    public bool Together => kind == TaskKind.Chat || kind == TaskKind.Meal;
    public int Station => kind switch {
        TaskKind.Sleep or TaskKind.Nap => 1,
        TaskKind.Shower => 2,
        TaskKind.Read or TaskKind.Music => 3,
        TaskKind.Work or TaskKind.Learn => 4,
        TaskKind.Chat or TaskKind.Meal => 5,
        TaskKind.Trip => 6,
        TaskKind.Garden => 7,
        TaskKind.Call => 8,
        _ => 0
    };
}

[Serializable]
public class Resident
{
    public string name;
    public float food = 62, energy = 81, clean = 68, social = 53, joy = 74;
    public int craft, cooking;
    public int[] friends = new int[Neighbour.All.Length];
    public List<Plan> queue = new List<Plan>();
    public Plan Current => queue.Count > 0 ? queue[0] : null;
    public int Level => 1 + craft / 3;
    public int Pay => 360 + Level * 90;
    public string Mood => energy < 20 ? "Exhausted" : food < 25 ? "Hungry" : clean < 25 ? "Grimy" :
        social < 25 ? "Lonely" : joy < 25 ? "Bored" : food + energy + joy + social + clean > 370 ? "Thriving" : "Content";
    public void Clamp()
    {
        food = Mathf.Clamp(food, 0, 100);
        energy = Mathf.Clamp(energy, 0, 100);
        clean = Mathf.Clamp(clean, 0, 100);
        social = Mathf.Clamp(social, 0, 100);
        joy = Mathf.Clamp(joy, 0, 100);
    }
}

[Serializable]
public class Household
{
    public int clock = 8 * 60, funds = 2500, bond = 32, selected, palette, upgrades, visits;
    public bool autonomy = true;
    public bool onFoot;
    public Vector2 cityCentre;
    public float citySize,cityYaw;
    public List<BusLine> lines=new List<BusLine>();
    public Resident[] people = { new Resident { name = "Maya" }, new Resident { name = "Rafi", food = 74, social = 66, joy = 55 } };
    public string news = "A new morning by the Buriganga";
    public Resident Active => people[selected];
    public Resident Other => people[1-selected];
    public string Friendship => bond >= 80 ? "Best friends" : bond >= 55 ? "Close friends" : "Housemates";
    public int Available {
        get {
            int free = funds;
            foreach (var person in people) foreach (var p in person.queue) free -= p.cost;
            return free;
        }
    }
    public bool Visiting(Resident r) => r.Current?.kind == TaskKind.Trip && r.Current.elapsed > 5;
    public Resident PendingVisitor => Array.Find(people,r=>r.Current?.pendingEncounter==true);

    public void RestoreEncounters(Dhaka city)
    {
        foreach(var person in people)
        {
            if(!Visiting(person)) continue;
            var plan=person.Current;
            // Old saves set met on opening. Both answers increase friendship
            // permanently, so a zero score proves no answer was given.
            if(!plan.met || person.friends[city.Contact(city.places[plan.place])]==0)
            {
                plan.met=true;
                plan.pendingEncounter=true;
            }
        }
    }

    public void Answer(Resident visitor,Dhaka city,bool chat)
    {
        var plan=visitor.Current;
        if(plan?.pendingEncounter!=true) return;
        plan.pendingEncounter=false;
        int contact=city.Contact(city.places[plan.place]);
        if(chat) { visitor.social+=20; visitor.Clamp(); }
        else visitor.craft++;
        visitor.friends[contact]=Math.Min(100,visitor.friends[contact]+(chat?25:12));
        news=visitor.name+" and "+Neighbour.All[contact].name+"   ·   "+visitor.friends[contact]+"/100";
    }

    public void Cancel(Resident person,int index)
    {
        var plan=person.queue[index];
        if(plan.met) funds-=plan.cost;
        person.queue.RemoveAt(index);
    }
    public bool Joining(Resident r) => (r == Active ? Other : Active).Current?.Together == true;
    public string Add(Resident r, Plan p)
    {
        Resident partner = r == Active ? Other : Active;
        if (Joining(r)) return "Already spending time together";
        if (p.Together && (r.queue.Count > 0 && !r.Current.automatic || partner.queue.Count > 0 && !partner.Current.automatic))
            return "Finish or cancel both routines first";
        if (r.queue.Count >= 4) return "The routine is full";
        if (Available < p.cost) return "Not enough unreserved money";
        if (r.Current?.automatic == true) r.queue.Clear();
        if (p.Together) partner.queue.Clear();
        r.queue.Add(p);
        return null;
    }

    public bool Waiting(Resident r)
    {
        var p = r.Current;
        var other = (r == Active ? Other : Active).Current;
        if (p == null || other == null || p.Station != other.Station || p.Station == 6) return false;
        return other.elapsed > 0 || (p.elapsed == 0 && r == people[1]);
    }

    public void Tick(Dhaka city, Action<string> sound = null)
    {
        if(PendingVisitor!=null) return;
        clock++;
        if (clock % 1440 == 0)
        {
            int expense = Math.Min(Available, 250);
            funds -= expense;
            news = $"Household expenses   -Tk {expense}";
            bond = Math.Max(0, bond - 2);
        }
        foreach (var r in people)
        {
            var p = r.Current;
            bool asleep = (p?.kind == TaskKind.Sleep || p?.kind == TaskKind.Nap) && !Waiting(r);
            r.food -= asleep ? .032f : .10f;
            r.energy -= asleep ? 0 : .069f;
            r.clean -= .068f;
            r.social -= .048f;
            r.joy -= .052f;
            if (p == null && autonomy && !Joining(r) && clock % 15 == 0)
            {
                Plan action = r.energy < 24 ? new Plan(TaskKind.Sleep, "Sleep", 420) :
                    r.food < 34 ? new Plan(TaskKind.Cook, "Make dal and rice", 35) :
                    r.clean < 35 ? new Plan(TaskKind.Shower, "Freshen up", 25) :
                    r.social < 36 ? new Plan(TaskKind.Call, "Call a friend", 30) :
                    r.joy < 40 ? new Plan(TaskKind.Music, "Listen to music", 40) :
                    clock%1440 == 540 && Available < 600 ? new Plan(TaskKind.Work, "Design commission", 150) :
                    clock%240 == (r==people[0] ? 135 : 15) ? Leisure(r) : null;
                if (action != null) { action.automatic = true; r.queue.Add(action); }
            }
            if (p != null && !Waiting(r))
            {
                p.elapsed++;
                if(Visiting(r) && !p.met)
                {
                    p.met=true;
                    p.pendingEncounter=true;
                }
                else if (p.elapsed >= p.duration)
                {
                    Finish(city, r, p);
                    r.queue.RemoveAt(0);
                    sound?.Invoke(p.kind == TaskKind.Tea ? "sip" : p.kind == TaskKind.Cook ? "bite" : "chime");
                }
            }
            r.Clamp();
        }
    }

    Plan Leisure(Resident person)
    {
        int choice = (clock/240 + (person==people[0]?1:0))%3;
        if (choice==0) return new Plan(TaskKind.Read,"Read a novel",50);
        if (choice==1) return new Plan(TaskKind.Call,"Call a friend",30);
        return new Plan(TaskKind.Garden,"Tend the garden",35);
    }

    void Finish(Dhaka city, Resident r, Plan p)
    {
        funds -= p.cost;
        news = $"{r.name}  ·  {p.title}";
        switch (p.kind)
        {
            case TaskKind.Cook:
                r.food += 50 + Math.Min(r.cooking * 4, 25);
                r.cooking++;
                break;
            case TaskKind.Tea:
                var item = city.catalog[p.item];
                bool drink = item.category == "drink";
                r.food += drink ? 9 : item.category == "meal" ? 75 : 32;
                r.joy += 10;
                if (drink) r.energy += 18;
                break;
            case TaskKind.Sleep: r.energy = 100; break;
            case TaskKind.Nap: r.energy += 33; break;
            case TaskKind.Shower: r.clean = 100; r.joy += 5; break;
            case TaskKind.Read: r.joy += 33; r.craft++; break;
            case TaskKind.Music: r.joy += 50; break;
            case TaskKind.Learn: r.craft += 2; r.joy += 12; break;
            case TaskKind.Work:
                int pay = r.Pay;
                if (r.energy < 12 || r.food < 12) pay /= 2;
                funds += pay;
                r.craft++;
                r.joy -= 12;
                news = $"{r.name} finished a commission   +Tk {pay}";
                break;
            case TaskKind.Meal:
            case TaskKind.Chat:
                foreach (var person in people)
                {
                    person.social += 42; person.joy += 15;
                    if (p.kind == TaskKind.Meal) person.food += 70;
                    person.Clamp();
                }
                bond = Math.Min(100, bond + (p.kind == TaskKind.Meal ? 15 : 9));
                news = $"{Friendship}  ·  Bond {bond}/100";
                break;
            case TaskKind.Call:
                r.social += 38;
                if (p.friend >= 0)
                {
                    r.friends[p.friend] = Math.Min(100, r.friends[p.friend] + 10);
                    r.joy += 12;
                }
                break;
            case TaskKind.Garden: r.joy += 35; r.energy += 12; break;
            case TaskKind.Trip:
                visits++;
                var place = city.places[p.place];
                r.joy += 45; r.social += 32;
                if (place.Pastime == "Picnic" || place.Pastime == "Tea with friends") r.food += 30;
                else r.craft += 2;
                news = $"{r.name} returned from {place.name}";
                break;
        }
        if ((upgrades & (1 << p.Station)) != 0) r.joy += 12;
    }
}
