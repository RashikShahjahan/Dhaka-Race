using System.Collections.Generic;
using UnityEngine;
using static CityPopulation;
using static Figure;

public class Housemate
{
    public readonly Transform root;
    readonly Transform body;
    readonly Transform[] bones;
    readonly float lapLift;
    readonly int id;
    readonly SkinnedMeshRenderer skin;
    int fitted=-1;
    Vector3 proportions=Vector3.one;
    readonly Transform book, phone;
    readonly GameObject backpack;
    static Mesh dayPack;
    readonly Queue<Vector3> path = new Queue<Vector3>();
    Vector3 goal;
    float phase;
    Vector3 HomeSpot => id==0?new Vector3(-.78f,0,-1.79f):new Vector3(1.01f,0,-1.34f);

    public Housemate(int id, Material material)
    {
        this.id=id;
        root=new GameObject(id>=4?"Passerby":id%2==0?"Maya":"Rafi").transform;
        root.position=goal=HomeSpot;
        root.localScale=Vector3.one*(id%2==0?.97f:1.035f);
        body=new GameObject("Pose").transform;
        body.SetParent(root,false);
        bones=Figure.Dress(body,material,id,out lapLift);
        skin=body.GetComponent<SkinnedMeshRenderer>();
        if(id>=4 && (id==8 || id==12 || id==21 || id==31 || id==25 || id>=36 && id<=43))
        {
            if(!dayPack) dayPack=ModelKit.Standalone("survival_pack",.343f,.379f,.195f,180);
            backpack=new GameObject("Day pack");
            backpack.transform.SetParent(bones[Spine],false);
            backpack.transform.localPosition=new Vector3(0,.002f,.169f);
            backpack.AddComponent<MeshFilter>().sharedMesh=dayPack;
            backpack.AddComponent<MeshRenderer>().sharedMaterial=material;
            backpack.SetActive(false);
        }
        if(id<2)
        {
            var pages=new Pottery();
            for(int s=-1;s<=1;s+=2)
            {
                pages.Box(.091f*s,0,0,.189f,.245f,.013f,0x245065,6*s);
                pages.Box(.09f*s,0,.016f,.174f,.231f,.028f,0xffedcb,6*s);
                pages.Box(.09f*s,.065f,-.012f,.102f,.016f,.006f,0xe7b252,6*s);
                pages.Box(.09f*s,.031f,-.012f,.069f,.008f,.006f,0xffedcb,6*s);
            }
            book=pages.Bake("Paperback",body,material).transform;
            var device=new Pottery();
            device.Box(0,0,0,.086f,.161f,.012f,0x242739);
            device.Box(0,0,.008f,.079f,.15f,.005f,0x19ed8ca);
            phone=device.Bake("Phone",body,material).transform;
            book.gameObject.SetActive(false);
            phone.gameObject.SetActive(false);
        }
        phase=id*1.47f;
        Pose(phase);
        root.rotation=Quaternion.Euler(0,id==0?-38:15,0);
    }

    // Four-neighbour walking grid around the furniture, in quarter metre cells.
    static bool Clear(Vector2Int p)
    {
        float x = p.x*.25f, z = p.y*.25f;
        if (x < -4.25f || x > 4.25f || z < -3.25f || z > 3.25f) return false;
        if (x < -1 && z > 2.5f || x > .85f && x < 1.72f && z > .9f) return false;
        if (x > 2.41f && z > .39f || x < -1.17f && z < -1.68f || x > 1.85f && z < -2.86f) return false;
        if (x > -1.7f && x < .59f && z > -.69f && z < 1.52f) return false;
        if (x > -1.13f && x < .05f && z > -1.27f && z < 2.1f) return false;
        return true;
    }
    static Vector2Int Cell(Vector3 v) => Vector2Int.RoundToInt(new Vector2(v.x,v.z)*4);
    void Route(Vector3 target)
    {
        path.Clear();
        goal = target;
        var start = Cell(root.position);
        var end = Cell(target);
        var open = new Queue<Vector2Int>();
        var prev = new Dictionary<Vector2Int,Vector2Int> { [start] = start };
        var sides = new[]{ Vector2Int.left,Vector2Int.up,Vector2Int.right,Vector2Int.down };
        open.Enqueue(start);
        while (open.Count > 0 && !prev.ContainsKey(end))
        {
            var a = open.Dequeue();
            foreach (var side in sides)
            {
                var b = a + side;
                if (prev.ContainsKey(b) || !Clear(b)) continue;
                prev.Add(b,a);
                open.Enqueue(b);
            }
        }
        if (prev.ContainsKey(end))
        {
            var rev = new Stack<Vector3>();
            for(var p=end;p!=start;p=prev[p]) rev.Push(new Vector3(.25f*p.x,0,.25f*p.y));
            foreach (var point in rev) path.Enqueue(point);
        }
        path.Enqueue(target);
    }

    public bool AtTable { get; private set; }

    public void Update(Household family,float delta,float chatTime=0)
    {
        var r = family.people[id];
        root.gameObject.SetActive(!family.Visiting(r));
        var p = r.Current;
        bool joining = family.Joining(r);
        bool idle = !joining && (p == null || family.Waiting(r));
        Vector3 target = idle ? HomeSpot :
            joining ? new Vector3(.62f,0,.43f) : Flat.Spots[p.Station];
        if(goal != target) Route(target);
        phase += delta;
        float step = 1.65f * delta;
        Vector3 prev = root.position;
        while(path.Count > 0 && step > 0)
        {
            var next = path.Peek();
            float dist = Vector3.Distance(root.position,next);
            root.position = Vector3.MoveTowards(root.position,next,step);
            step -= dist;
            if (step >= 0) path.Dequeue();
        }
        bool walking = path.Count > 0;
        bool resting = !walking && !idle && !joining;
        var forward = walking ? root.position-prev : joining ? Vector3.left : idle ? new Vector3(id==0?.79f:-.26f,0,-1) :
            Flat.Objects[p.Station] - root.position;
        forward.y=0;
        if(forward.sqrMagnitude>0) root.rotation=Quaternion.Slerp(root.rotation,Quaternion.LookRotation(-forward),delta*11);
        int station=resting?p.Station:-1;
        bool sleep=station==1, dining=station==5 || joining && !walking;
        AtTable=dining;
        bool seat=station==3 || station==4 || dining;
        body.localPosition=Vector3.zero;
        body.localRotation=Quaternion.identity;
        if(sleep)
        {
            body.rotation=Quaternion.Euler(90,0,0);
            body.position=new Vector3(3.42f,1.145f,3.08f-1.58f*root.localScale.y);
        }
        if(dining)
        {
            body.rotation=Quaternion.Euler(0,joining?90:-90,0);
            body.position=new Vector3(joining?.49f:-1.61f,0,.42f);
        }
        else if(seat)
        {
            body.rotation=Quaternion.Euler(0,station==3?0:-90,0);
            body.position=station==3?new Vector3(-3,.02f,-2.66f):new Vector3(4.57f,.02f,-.86f);
        }
        bool reading=station==3 && p.kind==TaskKind.Read;
        Pose(phase,walking,sleep,seat,reach:station==4 || station==0 || station==7 || station==2,
             hold:reading || station==8,gesture:dining?Gesture(chatTime,joining):0,table:dining);
        book.gameObject.SetActive(reading);
        phone.gameObject.SetActive(station==8);
        if(book.gameObject.activeSelf || phone.gameObject.activeSelf)
        {
            var prop=station==3?book:phone;
            prop.position=(bones[Wrist].position+bones[Wrist+1].position)*.5f+body.rotation*new Vector3(0,.065f,-.057f);
            prop.localRotation=Quaternion.Euler(-28,0,0);
        }
        if(!walking && !sleep && !seat && !idle)
        {
            if(station==0) body.position=new Vector3(-3.32f,.03f,2.58f);
            if(station==2) body.position=new Vector3(-5.05f,.18f,.4f);
        }
    }

    // With a 24 degree hip swing each foot covers 0.68 model units in stance.
    public float Stride => 1.36f*root.localScale.y*proportions.z;
    public const float CycleTime=2*Mathf.PI/6.8f;

    // Both participants use one clock. A short lift and a slower return,
    // separated by a listening pause before the other person responds.
    public static float Gesture(float seconds,bool reply)
    {
        float t=Mathf.Repeat(seconds,12)-(reply?4.2f:1.1f);
        return Mathf.SmoothStep(0,1,t/.52f)*Mathf.SmoothStep(1,0,(t-.6f)/.83f);
    }

    // Bend in local joint space. The lower leg counter-rotates so the sole
    // stays level in stance and the shin hangs vertically when seated.
    void Pose(float t,bool walk=false,bool sleep=false,bool seat=false,bool reach=false,bool hold=false,
              float gesture=0,float look=0,bool table=false)
    {
        float stride=t*6.8f,wave=Mathf.Sin(stride),breath=Mathf.Sin(t*2),beat=Mathf.Sin(t*3);
        if(backpack && backpack.activeSelf!=walk) backpack.SetActive(walk);
        bool relaxed=!(seat || walk || sleep || reach || hold);
        bool lap=seat && !reach && !hold;
        // During ground contact the foot moves back linearly with distance.
        float stance=walk?Mathf.Asin(wave)*(2/Mathf.PI):0;
        float drop=seat?-.337f:walk?-.004f-.071f*stance*stance:0;
        // Shift weight towards the planted leg as it passes under the hips.
        bones[Hips].localPosition=new Vector3(walk?-.015f*Mathf.Cos(stride):relaxed?.021f*Mathf.Sin(t):0,.925f+drop,0);
        void Turn(int index,float x,float y=0,float z=0)=>bones[index].localRotation=Quaternion.Euler(x,y,z);
        Turn(Hips,0,walk?-2.5f*wave:0);
        Turn(Spine,sleep?0:reach?-11:walk?-4:lap?.35f*breath:1+breath,walk?11*wave:0,
             sleep || lap?0:relaxed?2.4f*Mathf.Sin(t):1.2f*breath);
        Turn(Figure.Head,sleep?0:reach||hold?-12:4+breath-5*gesture,
            sleep?15:walk?-6*wave:look+6*Mathf.Sin(t*1.15f),sleep?0:2*beat);
        float blink=Mathf.Abs(Mathf.Repeat(t,4.13f)-2.6f);
        bones[Eyes].localScale=new Vector3(1,sleep?.035f:Mathf.Clamp(blink*11,.035f,1),1);
        for(int i=0;i<2;i++)
        {
            int s=i==0?-1:1;
            float swing=wave*s;
            float lift=walk?Mathf.Max(0,s*Mathf.Cos(stride)):0;
            float knee=seat?82:walk?6+lift*46:relaxed && i==id%2?9:0;
            float hip=seat?81:walk?(lift>0?swing*24:Mathf.Asin(.407f*s*stance)*Mathf.Rad2Deg)+knee*.5f:relaxed && i==id%2?11:0;
            Turn(Thigh+i,hip,0,s*(seat?3:1));
            Turn(Knee+i,-knee);
            Turn(Foot+i,knee-hip-lift*21,-s*(sleep?21:7));
            float g=i==(fitted<0?id:fitted)%2?gesture:0;
            if(lap)
            {
                // Palms down along the thighs. Draw the hand back before
                // lifting it past the edge of the apartment dining table.
                float back=table?10+14*Mathf.Sin(Mathf.PI*g*(2-g)):0;
                Turn(Arm+i,3-14*g-back,s*(16-7*g),s*9);
                float cloth=lapLift*(1-g);
                Turn(Elbow+i,62+53*g+back+cloth,0,-s*10);
                Turn(Wrist+i,0,s*(76-70*g),s*(12-14*g-cloth));
                continue;
            }
            float shoulder=walk?-swing*21-9:sleep?0:reach?(seat?38:49)+4*beat:hold?23:-10+4*s+breath;
            float elbow=walk?19:sleep?8:reach?(seat?68:52)+5*s*beat:hold?85:19-s*9;
            Turn(Arm+i,Mathf.Lerp(shoulder,14,g),s*(hold?12:reach?7:14*g),s*(walk?9:relaxed?12+s:7));
            Turn(Elbow+i,Mathf.Lerp(elbow,82,g),0,-s*(sleep?0:10));
            Turn(Wrist+i,reach?-9:8*g,0,-s*4);
        }
    }

    public static int Design(int id,int age) => Figure.Design(id,age);

    public void Fit(int resident)
    {
        if(fitted==resident) return;
        fitted=resident;
        proportions=Figure.Fit(skin,resident);
        body.localScale=new Vector3(proportions.x,1,proportions.z);
    }

    public float SizeFor(int id,int age)
    {
        Fit(id);
        float adult=(id%2==0?.955f:1.012f)*proportions.y;
        float size=adult*(age<16?Mathf.Lerp(.56f,1,age/16f):age>=65?.96f:1);
        root.localScale=Vector3.one*size;
        bones[Figure.Head].localScale=Vector3.one*(1+.22f*Mathf.Clamp01(1-age/16f));
        return size;
    }

    public void Walk(Vector3 at,float yaw,float t) => Perform(Activity.Travel,at,yaw,t);

    public void Explore(Vector3 at,float yaw,float t,bool walking)
    {
        root.SetPositionAndRotation(at,Quaternion.Euler(0,yaw+180,0));
        Pose(t,walking);
    }

    public void Converse(float x,float z,float yaw,float t,bool reply,float floor=.06f)
    {
        root.SetPositionAndRotation(new Vector3(x,floor,z),Quaternion.Euler(0,yaw,0));
        Pose(t+(reply?2.1f:0),gesture:Gesture(t,reply));
    }

    public void Perform(Activity act,Vector3 at,float yaw,float t,float gesture=0,float look=0)
    {
        bool sleep=act==Activity.Sleeping,walk=act==Activity.Travel;
        bool lounge=act==Activity.Home || act==Activity.Visiting;
        root.SetPositionAndRotation(at,Quaternion.Euler(0,yaw,0));
        body.localRotation=sleep?Quaternion.Euler(90,0,0):Quaternion.identity;
        body.localPosition=sleep?new Vector3(0,.64f,-.9f):Vector3.zero;
        Pose(t,walk,sleep,!sleep && !walk && act!=Activity.Shopping,reach:!sleep && !walk && !lounge,
             gesture:gesture,look:look);
    }

    public Vector3 Sole(int side) => bones[Foot+side].TransformPoint(0,-.087f,-.047f);
    // Leave room for the crown and bun when looking down at a seated actor.
    public Vector3 Head => bones[Figure.Head].TransformPoint(0,.24f,.083f)+Vector3.up*.137f*root.localScale.y;
    public Vector3 FaceCentre => bones[Figure.Head].TransformPoint(0,.105f,-.025f);
    public Vector3 Focus => bones[Hips].position;
}
