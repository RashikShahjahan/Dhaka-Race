using System.Collections.Generic;
using UnityEngine;
using static UnityEngine.Mathf;
using static StreetPlan;

// Contact geometry lives in the same east/south plane as StreetPlan. Most of
// the city is drawn with DrawMesh, so it has no GameObjects or physics bodies.
public sealed class StreetContacts
{
    public const float Radius=.36f*ModelScale;
    const float Range=12;
    const float Skin=.0003f; // larger than one float step at the map edges

    readonly struct Box
    {
        readonly Vector2 center,forward,right,half;
        public Box(Vector2 center,Vector2 forward,Vector2 half)
        {
            this.center=center;
            this.forward=forward;
            right=new Vector2(-forward.y,forward.x);
            this.half=half;
        }

        // Closest point on an oriented rectangle, including rounded corners.
        // If a moving box has enveloped us, take the shortest exit.
        public Vector2 Push(Vector2 p,bool traffic)
        {
            var d=p-center;
            float x=Vector2.Dot(d,right),z=Vector2.Dot(d,forward);
            float dx=Abs(x)-half.x,dz=Abs(z)-half.y;
            if(dx>=Radius || dz>=Radius) return Vector2.zero;
            var side=right*Sign(x);
            var end=forward*Sign(z);
            if(dx>0 && dz>0)
            {
                var corner=side*dx+end*dz;
                float length=corner.magnitude;
                return length<Radius?corner*((Radius+Skin)/length-1):Vector2.zero;
            }
            if(dx>=dz) return side*(Radius+Skin-dx);
            // A moving bumper guides a walker sideways instead of carrying
            // them down the road for the rest of the vehicle's journey.
            if(traffic && z>0)
                return end*(Radius+Skin-dz)+side*Min(Radius-dx,(Radius+Skin-dz)*2);
            return end*(Radius+Skin-dz);
        }
    }

    readonly List<Box> solids=new();
    readonly List<Box> vehicles=new();
    readonly List<Vector2> people=new();
    // Rigs are pooled, so keep motion with the citizen or background route.
    // Swapping buffers drops anyone who left the neighbourhood last frame.
    public struct Step
    {
        public Vector2 target,point;
        public float yaw,cycle;
    }
    Dictionary<object,Step> previous=new(),current=new();
    readonly Dhaka city;
    readonly Dictionary<Vector2Int,List<CityScenery.Site>> sitesByChunk;
    Vector2 focus;
    bool active,hasExplorer;

    public StreetContacts(Dhaka city,Dictionary<Vector2Int,List<CityScenery.Site>> sitesByChunk)
    {
        this.city=city;
        this.sitesByChunk=sitesByChunk;
    }

    static bool Solid(CityScenery.Site site) => site.model<CityScenery.Tree ||
        site.model==CityScenery.Shop || site.model==CityScenery.Rickshaw;

    static Box Footprint(CityScenery.Site site) => new Box(site.point,
        Flat(Quaternion.Euler(0,site.yaw,0)*Vector3.forward),new Vector2(site.width,site.depth)*.5f);

    bool Land(Vector2 p)
    {
        int index=city.Index(p/Units);
        if(index<0) return false;
        var surface=city.Land(index);
        return surface.r<=127 || surface.g!=0;
    }

    // Spawn and camera jumps may be well outside the current contact set.
    public bool CanStand(Vector2 p)
    {
        if(!Land(p)) return false;
        var chunk=Chunk(p);
        for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        {
            if(!sitesByChunk.TryGetValue(chunk+new Vector2Int(i,j),out var sites)) continue;
            foreach(var site in sites)
                if(Solid(site) && (p-site.point).sqrMagnitude<6 && Footprint(site).Push(p,false)!=Vector2.zero) return false;
        }
        return true;
    }

    public void Begin(Vector2 center,bool street)
    {
        focus=center;
        (previous,current)=(current,previous);
        current.Clear();
        people.Clear();
        vehicles.Clear();
        solids.Clear();
        hasExplorer=false;
        active=street;
        if(!active) return;
        var chunk=Chunk(center);
        for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        {
            if(!sitesByChunk.TryGetValue(chunk+new Vector2Int(i,j),out var sites)) continue;
            foreach(var site in sites)
                if(Solid(site) && (center-site.point).sqrMagnitude<(Range+3)*(Range+3))
                    solids.Add(Footprint(site));
        }
    }

    public void Vehicle(Vector2 point,Vector2 forward,Bounds bounds,float scale)
    {
        if(!active || (point-focus).sqrMagnitude>(Range+2)*(Range+2)) return;
        var center=point+(forward*bounds.center.z+new Vector2(-forward.y,forward.x)*bounds.center.x)*scale;
        vehicles.Add(new Box(center,forward,new Vector2(bounds.extents.x,bounds.extents.z)*scale));
    }

    bool Blocked(Vector2 p)
    {
        foreach(var box in solids)
            if(box.Push(p,false)!=Vector2.zero) return true;
        return false;
    }

    Vector2 PassingOffset(Vector2 person,Vector2 side,float across)
    {
        var offset=side*((across<-.001f?-1:1)*(2*Radius+Skin));
        if(Blocked(person+offset) && !Blocked(person-offset)) offset=-offset;
        return offset;
    }

    bool Resolve(ref Vector2 p,Vector2 heading,bool input)
    {
        const float gap=2*Radius;
        for(int pass=0;pass<6;pass++)
        {
            var start=p;
            bool clear=true;
            foreach(var box in vehicles)
            {
                var push=box.Push(p,!input);
                if(push==Vector2.zero) continue;
                p+=push;
                clear=false;
            }
            for(int i=input && hasExplorer?1:0;i<people.Count;i++)
            {
                var delta=p-people[i];
                if(delta.sqrMagnitude>=gap*gap) continue;
                clear=false;
                if(heading!=Vector2.zero)
                {
                    // Pass on the nearer side of a person, including a
                    // deterministic sidestep for a head-on encounter.
                    var side=new Vector2(-heading.y,heading.x);
                    float across=Vector2.Dot(delta,side),along=Vector2.Dot(delta,heading);
                    // Check the widest part of the pass up front so the
                    // walker won't switch sides halfway along a wall.
                    var offset=PassingOffset(people[i],side,across);
                    float distance=Sqrt(Max(0,(gap+Skin)*(gap+Skin)-along*along));
                    p+=offset*(distance/(gap+Skin))-side*across;
                }
                else
                {
                    var normal=delta.sqrMagnitude<1e-9f?Vector2.right:delta.normalized;
                    p+=normal*(gap+Skin-delta.magnitude);
                }
            }
            foreach(var box in solids)
            {
                var push=box.Push(p,false);
                if(push==Vector2.zero) continue;
                p+=push;
                clear=false;
            }
            if(clear) return true;
            if(start==p) break;
        }
        return false;
    }

    // A wall can block the preferred sidestep. Try the other side, then
    // adjacent gaps, without dropping a pedestrian from the crowd.
    Vector2 Place(Vector2 target,Vector2 heading)
    {
        var p=target;
        if(Resolve(ref p,heading,false)) return p;
        var side=heading==Vector2.zero?Vector2.right:new Vector2(-heading.y,heading.x);
        var along=new Vector2(-side.y,side.x);
        for(int ring=1;ring<=3;ring++)
        for(int i=0;i<4;i++)
        {
            var candidate=target+(i<2?side:along)*((i%2==0?-1:1)*ring*Radius*2);
            if(Resolve(ref candidate,heading,false) && Land(candidate)) return candidate;
        }
        return p;
    }

    // Input uses the last displayed frame, including stationary pedestrians
    // when paused. Small steps keep long frames from skipping a whole body.
    public Vector2 Move(Vector2 start,Vector2 delta)
    {
        int steps=Max(1,CeilToInt(delta.magnitude/(Radius*.4f)));
        var step=delta/steps;
        var p=start;
        for(int i=0;i<steps;i++)
        {
            var next=p+step;
            if(!Resolve(ref next,Vector2.zero,true)) break;
            if(!Land(next))
            {
                next=p+Vector2.right*step.x;
                if(!Resolve(ref next,Vector2.zero,true) || !Land(next))
                {
                    next=p+Vector2.up*step.y;
                    if(!Resolve(ref next,Vector2.zero,true) || !Land(next)) break;
                }
            }
            if((next-p).sqrMagnitude>Radius*Radius) break;
            p=next;
        }
        return p;
    }

    public Vector2 Explorer(Vector2 p)
    {
        var next=Place(p,Vector2.zero);
        if(Land(next)) p=next;
        people.Add(p);
        hasExplorer=true;
        return p;
    }

    public Vector2 Walker(Vector2 p,Vector2 direction)
    {
        if(!active || (p-focus).sqrMagnitude>Range*Range) return p;
        p=Place(p,direction.normalized);
        people.Add(p);
        return p;
    }

    // Begin the pass before reaching the other person's collision circle.
    // Keep the chosen side through the pass, then ease back onto the route.
    Vector2 Steer(Vector2 target,Vector2 heading,Vector2 offset,float distance)
    {
        var side=new Vector2(-heading.y,heading.x);
        const float look=.65f, gap=2*Radius+Skin;
        float desired=0;
        foreach(var person in people)
        {
            var delta=target-person;
            float along=Abs(Vector2.Dot(delta,heading)),across=Vector2.Dot(delta,side);
            if(along>=look || Abs(across)>=gap) continue;
            var pass=PassingOffset(person,side,across+Vector2.Dot(offset,side));
            float shift=(Vector2.Dot(pass,side)-across)*SmoothStep(1,0,InverseLerp(gap,look,along));
            if(Abs(shift)>Abs(desired)) desired=shift;
        }
        var probe=target+heading*.24f;
        foreach(var box in solids)
        {
            float shift=Vector2.Dot(box.Push(probe,false),side);
            if(Abs(shift)>Abs(desired)) desired=shift;
        }
        return target+Vector2.MoveTowards(offset,side*desired,distance*.85f);
    }

    public Step Walk(object identity,Vector2 target,Vector2 direction,float stride,float cycle)
    {
        var heading=direction.normalized;
        var step=new Step {target=target,point=target,yaw=Atan2(-heading.x,heading.y)*Rad2Deg,cycle=Repeat(cycle,1)};
        if(!active || (target-focus).sqrMagnitude>Range*Range) return step;
        if(previous.TryGetValue(identity,out var last) && (target-last.target).sqrMagnitude<1)
        {
            float travel=Vector2.Distance(target,last.target);
            var next=Steer(target,heading,last.point-last.target,travel);
            step.point=Place(next,heading);
            var movement=step.point-last.point;
            float distance=movement.magnitude;
            step.cycle=Repeat(last.cycle+distance/stride,1);
            step.yaw=last.yaw;
            if(distance>0)
                step.yaw=LerpAngle(last.yaw,Atan2(-movement.x,movement.y)*Rad2Deg,1-Exp(-distance*32));
        }
        else step.point=Place(target,heading);
        current[identity]=step;
        people.Add(step.point);
        return step;
    }
}
