using System.Collections.Generic;
using UnityEngine;
using static CityPopulation;

public class Housemate
{
    public readonly Transform root;
    readonly Transform body;
    readonly Transform[] hands = new Transform[2], feet = new Transform[2];
    readonly int id;
    readonly Queue<Vector3> path = new Queue<Vector3>();
    Vector3 goal;
    float phase;

    public Housemate(int id, Material clay, bool alternate=false)
    {
        this.id = id;
        bool maya = (id%2 == 0) != alternate;
        int hair = 0x38232c, skin = maya ? 0xc57950 : 0xa75c3b, shirt = maya ? 0xd82756 : 0x1871b2;
        if(id>=2) shirt=maya?0x168279:0xe17a27;
        if(id>=4)
        {
            shirt=new[]{0xb9355a,0x157d83,0xffae27,0x5363ac,0x36985b,0xb13d26,0xa74887,0x427ba3}[id-4];
            if(id%3==0) hair=0x665448;
        }
        root = new GameObject(id>=4 ? "Passerby" : maya ? "Maya" : "Rafi").transform;
        root.position = goal = maya ? new Vector3(-2.44f,0,.07f) : new Vector3(1.67f,0,-1.05f);
        body = new GameObject("Pose").transform;
        body.SetParent(root,false);
        var m = new Pottery();
        m.Pot(0,.81f,0,.33f,.22f,.69f,shirt);
        m.Pot(0,.49f,0,.34f,.33f,.06f,maya?0xffb826:0x4babc6);
        m.Oval(0,1.43f,0,.81f,.83f,.77f,skin,0,0,18);
        m.Oval(0,1.64f,.073f,.88f,.61f,.81f,hair,0,0,18);
        m.Oval(-.16f,1.71f,-.214f,.57f,.28f,.32f,hair,22);
        if(maya)
        {
            m.Oval(0,1.45f,.21f,.89f,1.02f,.6f,hair);
            m.Oval(.16f,1.96f,.13f,.49f,.48f,.52f,hair);
            m.Pot(.16f,1.86f,.13f,.23f,.23f,.071f,0xffb42b);
            m.Pot(0,1.08f,0,.31f,.27f,.16f,0xffb023);
            m.Box(.147f,.87f,-.229f,.146f,.51f,.07f,0xffb023);
            m.Oval(0,1.54f,-.379f,.059f,.059f,.04f,0xb42734);
        }
        else
        {
            m.Oval(.13f,1.81f,-.18f,.63f,.32f,.44f,hair,-12);
            for(int i=0;i<3;i++) m.Oval(0,1-i*.11f,-.26f,.052f,.052f,.052f,0xffe4a4);
        }
        m.Oval(0,1.283f,-.351f,.12f,.047f,.028f,0x6c2a26);
        for(int i=0;i<2;i++)
        {
            float side = i==0?-1:1;
            m.Oval(.146f*side,1.43f,-.365f,.083f,.127f,.057f,hair);
            m.Oval(.15f*side,1.46f,-.39f,.027f,.031f,.017f,0xfff4cb);
            m.Oval(.38f*side,1.39f,0,.15f,.17f,.13f,skin);
            if(maya) m.Oval(.405f*side,1.31f,-.078f,.074f,.107f,.07f,0xffc633);
            var arm = new Pottery();
            arm.Oval(0,-.147f,0,.195f,.42f,.21f,shirt);
            arm.Oval(0,-.38f,0,.15f,.32f,.16f,skin);
            hands[i] = arm.Bake("Arm",body,clay).transform;
            hands[i].localPosition = new Vector3(side*.303f,1.05f,0);
            var leg = new Pottery();
            leg.Pot(0,-.224f,0,.105f,.122f,.45f,0x273651);
            leg.Oval(0,-.436f,-.045f,.238f,.162f,.37f,0x512f30);
            feet[i] = leg.Bake("Leg",body,clay).transform;
            feet[i].localPosition = new Vector3(side*.145f,.516f,0);
        }
        m.Bake("Head and clothes",body,clay);
    }

    // Four-neighbour walking grid around the furniture, in quarter metre cells.
    static bool Clear(Vector2Int p)
    {
        float x = p.x*.25f, z = p.y*.25f;
        if (x < -4.25f || x > 4.25f || z < -3.25f || z > 3.25f) return false;
        if (x < -1 && z > 2.5f || x > .85f && x < 1.72f && z > .9f) return false;
        if (x > 2.41f && z > .39f || x < -1.17f && z < -2 || x > 1.85f && z < -2.86f) return false;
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

    public void Update(Household family,float delta)
    {
        var r = family.people[id];
        root.gameObject.SetActive(!family.Visiting(r));
        var p = r.Current;
        bool joining = family.Joining(r);
        bool idle = !joining && (p == null || family.Waiting(r));
        Vector3 target = idle ? (id==0?new Vector3(-2.44f,0,.07f):new Vector3(1.67f,0,-1.05f)) :
            joining ? new Vector3(.84f,0,.43f) : Flat.Spots[p.Station];
        if(goal != target) Route(target);
        phase += delta;
        float step = 3.2f * delta;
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
        var forward = walking ? root.position-prev : joining ? Vector3.left : idle ? new Vector3(id==0?.87f:-.25f,0,-1) :
            Flat.Objects[p.Station] - root.position;
        forward.y = 0;
        if (forward.sqrMagnitude > 0) root.rotation = Quaternion.Slerp(root.rotation,Quaternion.LookRotation(-forward),delta*11);
        float wave = Mathf.Sin(phase*9);
        bool sleeping = resting && p.Station == 1;
        bool sitting = resting && (p.Station == 3 || p.Station == 4);
        body.localRotation = sleeping ? Quaternion.Euler(90,0,0) : Quaternion.identity;
        if (sleeping || sitting)
        {
            body.rotation = sleeping ? Quaternion.Euler(90,0,0) : Quaternion.Euler(0,p.Station==3?0:-90,0);
            body.position = sleeping ? new Vector3(3.85f,1.37f,1.38f) : p.Station==3 ?
                new Vector3(-2.98f,.37f,-2.8f) : new Vector3(4.37f,.29f,-.86f);
        }
        else body.localPosition = Vector3.up*(walking ? Mathf.Abs(wave)*.075f : .017f*(1+Mathf.Sin(phase*2)));
        for(int i=0;i<2;i++)
        {
            float swing = (i==0?1:-1)*wave;
            hands[i].localRotation = Quaternion.Euler(walking?-swing*36:idle||sleeping?0:55+20*swing,0,i==0?-8:8);
            feet[i].localRotation = Quaternion.Euler(walking?swing*38:sitting?81:0,0,0);
        }
    }
    public void Walk(Vector3 at,float yaw,float t)
    {
        root.position=at;
        root.rotation=Quaternion.Euler(0,yaw,0);
        float wave=Mathf.Sin(t*7.2f);
        body.localPosition=Vector3.up*(.065f*Mathf.Abs(wave));
        for(int i=0;i<2;i++)
        {
            float swing=(i==0?1:-1)*wave;
            feet[i].localRotation=Quaternion.Euler(swing*35,0,0);
            hands[i].localRotation=Quaternion.Euler(-swing*28,0,i==0?-9:9);
        }
    }

    public void Converse(float x,float z,float yaw,float t)
    {
        root.position=new Vector3(x,.06f,z);
        root.rotation=Quaternion.Euler(0,yaw+4*Mathf.Sin(t*2),0);
        body.localPosition=Vector3.up*.034f*Mathf.Sin(t*3);
        hands[0].localRotation=Quaternion.Euler(20+36*Mathf.Sin(t*3),0,-14);
        hands[1].localRotation=Quaternion.Euler(18+28*Mathf.Sin(t*4),0,10);
    }

    public void Perform(Activity act,Vector3 at,float yaw,float t)
    {
        body.localRotation=Quaternion.identity;
        if(act==Activity.Travel) { Walk(at,yaw,t); return; }
        bool asleep=act==Activity.Sleeping;
        bool sitting=!asleep && act!=Activity.Shopping;
        bool chat=act==Activity.Home || act==Activity.Visiting;
        float wave=Mathf.Sin(t*(chat?3:4));
        root.SetPositionAndRotation(at,Quaternion.Euler(0,yaw,0));
        if(asleep)
        {
            body.localRotation=Quaternion.Euler(90,0,0);
            body.localPosition=new Vector3(0,.86f+.015f*Mathf.Sin(t*2),-1);
        }
        else
        {
            body.localPosition=Vector3.up*((sitting?.065f:0)+.02f*wave);
            body.localRotation=Quaternion.Euler(chat?0:-6-3*wave,chat?17*Mathf.Sin(t*1.6f):0,0);
        }
        for(int i=0;i<2;i++)
        {
            float swing=i==0?wave:-wave;
            float arm=asleep?0:chat?25+31*swing:act==Activity.Eating && i==0?103+37*wave:
                act==Activity.Shopping?57+26*swing:70+9*swing;
            hands[i].localRotation=Quaternion.Euler(arm,0,i==0?-9:9);
            feet[i].localRotation=Quaternion.Euler(sitting?82+3*swing:0,0,0);
        }
    }

    public Vector3 Head => body.position + body.up*1.45f + Vector3.up*.78f;
}
