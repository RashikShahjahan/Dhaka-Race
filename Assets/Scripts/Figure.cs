using System.Collections.Generic;
using UnityEngine;
using static UnityEngine.Mathf;

// Rest pose in millimetres, facing -Z. Each design is skinned once and shared
// by everyone wearing it, including the household portrait and outing actors.
public sealed partial class Figure
{
    public const int Hips=0, Spine=1, Head=2, Eyes=3, Arm=4, Elbow=6, Wrist=8, Thigh=10, Knee=12, Foot=14;
    static readonly Vector3[] joints={
        new(0,925,0),new(0,1040,0),new(0,1480,0),new(0,1614,-107),
        new(-187,1394,0),new(187,1394,0),new(-187,1082,13),new(187,1082,13),
        new(-187,824,-14),new(187,824,-14),new(-93,925,0),new(93,925,0),
        new(-93,510,-13),new(93,510,-13),new(-93,89,0),new(93,89,0)
    };
    static readonly int[] parent={-1,0,1,2,1,1,4,5,6,7,0,0,10,11,12,13};
    static readonly Dictionary<int,(Mesh mesh,float lapLift)> designs=new();

    public static void CheckMeshes()
    {
        for(int i=0;i<4+ResidentLooks;i++)
        {
            var design=new Figure(i);
            foreach(var p in design.v)
                if(!(p.sqrMagnitude<4)) throw new System.IO.InvalidDataException($"Invalid vertex on resident {i}");
            foreach(var w in design.weights)
                if(!Approximately(w.weight0+w.weight1+w.weight2+w.weight3,1))
                    throw new System.IO.InvalidDataException($"Invalid skin weight on resident {i}");
        }
    }
    public static Transform[] Dress(Transform pose,Material material,int style,out float lapLift)
    {
        var bones=new Transform[joints.Length];
        for(int i=0;i<bones.Length;i++)
        {
            int p=parent[i];
            var bone=bones[i]=new GameObject("Joint "+i).transform;
            bone.SetParent(p<0?pose:bones[p],false);
            bone.localPosition=(joints[i]-(p<0?Vector3.zero:joints[p]))*.001f;
        }
        if(!designs.TryGetValue(style,out var design) || !design.mesh)
        {
            var figure=new Figure(style);
            designs[style]=design=(figure.Build(),figure.lapLift);
        }
        lapLift=design.lapLift;
        var skin=pose.gameObject.AddComponent<SkinnedMeshRenderer>();
        skin.sharedMesh=design.mesh;
        skin.bones=bones;
        skin.rootBone=bones[Hips];
        skin.localBounds=new Bounds(Vector3.zero,new Vector3(1.6f,2.3f,2.2f));
        skin.sharedMaterial=material;
        return bones;
    }

    readonly List<Vector3> v=new();
    readonly List<Color32> colors=new();
    readonly List<Vector2> dyeSlots=new();
    readonly List<int> triangles=new();
    readonly List<BoneWeight> weights=new();
    readonly bool woman;
    bool casual => style>=4 && (child || outfit!=null || lungi || look==8 || look==14 || look==11 && woman);
    readonly int cloth,skin,hair,trim,pants,style;
    const int gold=0xffc368,cream=0xffe4bc,ink=0x24141e;
    // Vertex alpha selects the finish in the lighting pass.
    const byte Skin=210, Hair=165, Cotton=120, Metal=75, Silk=30;
    int joint;
    byte finish;
    System.Func<Vector3,BoneWeight> bend;
    static BoneWeight Blend(int a,int b,float t) => new BoneWeight {
        boneIndex0=t>.5f?b:a,boneIndex1=t>.5f?a:b,weight0=Max(t,1-t),weight1=Min(t,1-t)
    };
    void Part(int bone,byte surface,System.Func<Vector3,BoneWeight> bind=null)
    {
        joint=bone;
        finish=surface;
        bend=bind;
    }
    void Point(Vector3 p,int color,float shade=1)
    {
        v.Add(p*.001f);
        Color c=Pottery.C(color);
        c*=shade;
        c.a=finish/255f;
        colors.Add(c);
        dyeSlots.Add(style<4?Vector2.zero:color==cloth?Vector2.right:color==trim?Vector2.up:Vector2.zero);
        weights.Add(bend==null?Blend(joint,0,0):bend(p));
    }
    // Parametric patches share vertices across the seam for continuous normals.
    void Patch(int cols,int rows,System.Action<float,float> vertex,bool wrap=true,bool flip=false)
    {
        if(style>=4 && (joint==Head || joint==Eyes))
        {
            if(cols>8) cols=cols*2/3;
            if(rows>6) rows=rows*2/3;
        }
        int start=v.Count, stride=wrap?cols:cols+1;
        for(int j=0;j<=rows;j++)
            for(int i=0;i<stride;i++) vertex((float)i/cols,(float)j/rows);
        for(int j=0;j<rows;j++)
        for(int i=0;i<cols;i++)
        {
            int a=start+j*stride+i,b=start+j*stride+(i+1)%stride;
            if(flip) (a,b)=(b,a);
            triangles.Add(a); triangles.Add(b); triangles.Add(a+stride);
            triangles.Add(b); triangles.Add(b+stride); triangles.Add(a+stride);
        }
    }
    // Each cross section gives height, lateral and sagittal radii, then Z offset.
    readonly struct Ring
    {
        public readonly float y,w,d,z;
        public Ring(float y,float w,float d,float z=0) { this.y=y; this.w=w; this.d=d; this.z=z; }
    }
    void Loft(int color,float x,float folds,params Ring[] rings)
    {
        int n=folds>0?40:20;
        Patch(n,rings.Length-1,(u,t)=>{
            var r=rings[RoundToInt(t*(rings.Length-1))];
            float a=u*PI*2, f=folds*Cos(9*a+.004f*r.y);
            Point(new Vector3(x+(r.w+f)*Sin(a),r.y,r.z+(r.d+f)*Cos(a)),color,.96f+.04f*t);
        });
    }
    void Egg(int color,float x,float y,float z,float w,float h,float d,float tilt=0,int n=12)
    {
        var rotation=Quaternion.Euler(0,0,tilt);
        Patch(n,n/2,(u,t)=>{
            float a=u*PI*2,b=(t-.5f)*PI;
            Point(new Vector3(x,y,z)+rotation*new Vector3(w*Sin(a)*Cos(b),h*Sin(b),d*Cos(a)*Cos(b)),color);
        });
    }
    // Tapered locks, jewellery and piping along a cubic Bezier.
    void Sweep(int color,float thick,Vector3 a,Vector3 b,Vector3 c,Vector3 d,float tip=1)
    {
        Vector3 across=Vector3.zero,up=Vector3.zero,center=Vector3.zero;
        Patch(8,12,(u,t)=>{
            float s=1-t;
            if(u==0)
            {
                center=a*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+d*(t*t*t);
                var axis=((b-a)*(s*s)+(c-b)*(2*s*t)+(d-c)*(t*t)).normalized;
                if(t==0) across=Abs(axis.y)<.9f?Vector3.up:Vector3.right;
                up=Vector3.Cross(axis,across).normalized;
                across=Vector3.Cross(up,axis);
            }
            float r=thick*(tip==1?1:Pow(Max(0,Sin(PI*t)),.55f)*(1-tip)+tip);
            Point(center+r*(across*Cos(u*2*PI)+up*Sin(u*2*PI)),color);
        });
    }
    void Shape()
    {
        // Slope the shoulders and leave space between the jaw and collar.
        for(int i=0;i<v.Count;i++)
        {
            var p=v[i];
            float shoulders=InverseLerp(1.06f,1.41f,p.y)*(1-InverseLerp(1.478f,1.49f,p.y));
            if(weights[i].boneIndex0==Head || weights[i].boneIndex0==Eyes)
            {
                var pivot=joints[Head]*.001f;
                var delta=(p-pivot)*1.19f;
                if(style>=4)
                {
                    delta.x*=.92f+.045f*((style*3)%5);
                    delta.y*=.95f+.026f*((style*5)%4);
                }
                v[i]=pivot+delta;
                continue;
            }
            if(outfit!=null) continue;
            p.y-=shoulders*(.036f+.018f*InverseLerp(.08f,.23f,Abs(p.x)));
            p.x*=1-shoulders*(woman?.075f:.025f);
            v[i]=p;
        }
    }
    Mesh Build()
    {
        var mesh=new Mesh { name="Resident "+style };
        mesh.SetVertices(v);
        mesh.SetColors(colors);
        mesh.SetUVs(0,v);
        mesh.SetUVs(1,dyeSlots);
        mesh.SetTriangles(triangles,0);
        mesh.RecalculateNormals();
        mesh.boneWeights=weights.ToArray();
        var bind=new Matrix4x4[joints.Length];
        for(int i=0;i<bind.Length;i++) bind[i]=Matrix4x4.Translate(joints[i]*-.001f);
        mesh.bindposes=bind;
        mesh.UploadMeshData(true);
        return mesh;
    }

    Figure(int style)
    {
        this.style=style;
        woman=style%2==0;
        cloth=new[]{0xb41643,0x185585,0x116966,0xad462c,0x60376e,0x19716e,0x285298,0x932940,
            0xc15121,0x39466c,0x1b7563,0x926431,0x982b64,0x316048,0x653d93,0x424854}[style%16];
        trim=new[]{0xf4a020,0x84c4ca,0xd84e48,0xffbe57,0x28aaa0,0xe49324,0xe05438,0x70ccd5}[style%8];
        skin=new[]{0xce8159,0xb86c48,0x995438,0xda9266,0xb56648,0x98533c,0xd68c62,0xb37552}[style<4?style:(style*5+look/2)%8];
        hair=elder?(look%2==0?0x8d7e6a:0x514749):style%3==2?0x392028:0x241921;
        pants=woman?0x29213e:style%4==1?0x30344a:0x493635;
        if(outfit!=null) Outfit();
        else
        {
            for(int i=0;i<2;i++) { Leg(i); Sleeve(i); }
            Tunic();
            if(lungi || sari) WrapSkirt();
        }
        Face();
        if(style<4) Hairdo(); else HairPiece();
        Shape();
    }
    void Leg(int i)
    {
        float x=i==0?-93:93;
        Part(Thigh+i,255,p=>p.y<200?Blend(Foot+i,Knee+i,InverseLerp(82,156,p.y)):
            Blend(Knee+i,Thigh+i,InverseLerp(436,592,p.y)));
        if(lungi)
            Loft(skin,x,0,new(69,41,44),new(171,39,48),new(324,59,62,9),new(413,54,57));
        else if(!sari) Loft(pants,x,2,new(90,49,55),new(106,59,63),new(125,54,57,4),new(148,57,60,-3),
            new(179,51,56),new(309,63,74,14),new(376,65,76,12),new(456,59,67,-4),
            new(501,63,72,-11),new(528,66,76,-11),new(574,66,81,-3),new(695,76,87),
            new(805,81,97,5),new(862,74,90,3),new(896,73,86),new(916,1,1));
        Part(Foot+i,255);
        int shoe=woman?0x76342d:0x48282a;
        Loft(0x2c2029,x,0,new(1,1,1,-52),new(2,56,128,-52),new(12,60,133,-52),new(26,59,132,-52),new(27,1,1,-52));
        Loft(shoe,x,0,new(24,59,132,-52),new(39,59,130,-52),new(58,55,121,-47),
            new(69,52,98,-29),new(92,48,76,-6),new(115,45,61),new(121,1,1));
        Part(Foot+i,Metal);
        for(int k=0;k<3;k++) Egg(woman?gold:0x94614b,x,63+k*6,-124+k*13,32-k*3,3,5);
        Loft(woman?0xc07643:0x966549,x,0,new(23,60,133,-52),new(29,60,133,-52));
        Egg(woman?gold:0x966549,x,64,77,12,6,3);
    }
    void Sleeve(int i)
    {
        int s=i==0?-1:1;
        float x=187*s,w=woman?1:1.13f;
        BoneWeight ArmWeights(Vector3 p) => Blend(Elbow+i,Arm+i,InverseLerp(1020,1140,p.y));
        Part(Arm+i,casual?(byte)255:Cotton,ArmWeights);
        float cuff=casual?1175:woman?978:1045;
        Loft(cloth,x,2,new(cuff,1,1),new(cuff,55*w,57,10),new(cuff+45,55*w,61,12),
            new(casual?1235:1104,54*w,60,12),new(casual?1260:1170,59*w,66,8),new(1292,62*w,70),
            new(1370,63*w,76),new(1403,56*w,69),new(1422,44*w,54),new(1434,24*w,32),new(1438,1,1));
        Part(Arm+i,Silk,ArmWeights);
        Loft(trim,x,0,new(cuff,56*w,59,10),new(cuff+5,58*w,62,10),
            new(cuff+29,58*w,63,10),new(cuff+34,56*w,62,10));
        if(!casual)
            Loft(cream,x,0,new(cuff+20,59*w,64,10),new(cuff+25,59*w,64,10));
        Part(Elbow+i,Skin,p=>p.y>950?ArmWeights(p):Blend(Wrist+i,Elbow+i,InverseLerp(799,855,p.y)));
        Loft(skin,x,0,new(795,25,32,-16),new(832,25,33,-14),new(893,31,39,-6),
            new(975,42,46,3),new(1030,45,49,10),new(1094,40,45,12),new(1198,44,47,8));
        Part(Elbow+i,Metal);
        for(int j=0;j<(woman?4:1);j++) if(woman || i==0)
        {
            float y=851+j*9;
            Loft(woman?j==2?cloth:gold:ink,x,0,new(y,33,40,-11),new(y+4,35,42,-11),new(y+(woman?8:23),33,40,-11));
            if(!woman) Egg(gold,x+s*33,y+12,-11,6,19,19);
        }
        Part(Wrist+i,Skin);
        Loft(skin,x,0,new(717,13,31,-24),new(738,20,42,-22),new(772,24,41,-19),new(807,24,32,-16));
        for(int j=0;j<4;j++)
        {
            float z=-53+j*19,length=38-Abs(j-1)*5;
            Egg(skin,x-s*5,733-length*.68f,z,10,length,10,-s*9);
        }
        Egg(skin,x-s*15,760,-63,13,38,14,-s*10);
    }

    BoneWeight Torso(Vector3 p)
    {
        if(p.y>=960) return Blend(Hips,Spine,InverseLerp(960,1170,p.y));
        // The hem travels with each thigh. Blend at the centre to keep the
        // skirt continuous, including when both knees come forward to sit.
        float fall=InverseLerp(960,815+55*InverseLerp(0,-130,p.z),p.y);
        float right=InverseLerp(-90,90,p.x);
        return new BoneWeight { boneIndex0=Hips,weight0=1-fall,boneIndex1=Thigh,
            weight1=fall*(1-right),boneIndex2=Thigh+1,weight2=fall*right };
    }
    float lapLift;
    void Tunic()
    {
        Part(Spine,Skin);
        Loft(skin,0,0,new(1350,81,73),new(1420,56,53),new(1480,46,47),new(1540,56,54));
        float hem=sari?832:woman?casual?720:look==7?513:625:casual?845:look==5?635:774;
        // Extra elbow bend (degrees) for cloth draped over the thighs.
        lapLift=sari || lungi || hem<600?11:hem<700?9:0;
        float width=sari?207:woman?235:211;
        Part(Hips,casual?(byte)255:Cotton,Torso);
        Ring[] profile={new(hem, width,154),new(hem+60,width-6,147),new(915,202,144,6),new(938,199,142,5),
            new(969,196,135,4),new(1040,woman?163:182,115),new(1100,woman?145:175,107,-3),
            new(1160,woman?149:177,113,-4),new(1230,woman?169:192,128,woman?-13:-5),
            new(1272,woman?179:201,woman?137:130,woman?-19:-5),new(1330,woman?181:211,128,-9),
            new(1390,woman?201:222,104),new(1427,woman?193:210,87),
            new(1447,136,75),new(1456,74,64),new(1456,47,46)};
        Loft(cloth,0,3,profile);
        Part(Hips,Silk,Torso);
        if(!sari) Loft(woman?trim:0x233851,0,3,new(hem-3,width+2,156),new(hem+22,width,154));
        if(woman && !sari)
        {
            Part(Hips,Metal,Torso);
            Loft(gold,0,3,new(hem+30,width,153),new(hem+37,width,153));
            Loft(gold,0,3,new(hem+47,width-2,152),new(hem+50,width-2,152));
        }
        Part(Spine,255);
        Loft(woman?trim:cloth,0,0,new(1449,74,69),new(1466,70,65),new(1471,67,63),new(1471,48,46));
        Part(Spine,Metal);
        Loft(woman?gold:trim,0,0,new(1465,71,66),new(1469,70,65));
        if(!woman)
        {
            // Embroidered placket follows the chest as it slopes into the neck.
            for(int s=-1;s<=1;s+=2)
                Sweep(trim,3,new(s*19,1457,-69),new(s*19,1390,-113),new(s*19,1350,-145),new(s*19,1268,-139));
            for(int i=0;i<5;i++)
            {
                float z=new[]{-89,-108,-127,-141,-139}[i];
                Egg(cream,0,1435-i*38,z,5,5,5);
            }
        }
        if(!woman || casual) return;
        // Pleated orna from the right shoulder, with a woven double border.
        Part(Spine,Silk,Torso);
        for(int side=-1;side<=1;side+=2)
        {
            Vector3 Drape(float u,float t)
            {
                float x=Lerp(58+u*111,-181+u*101,t)+26*Sin(PI*t)+(sari?105*u*Sin(PI*t):0);
                float y=1448-473*t-72*Sin(PI*t)+12*Sin(PI*u)-t*t*u*26;
                int k=1;
                while(k<profile.Length-1 && profile[k].y<y) k++;
                var a=profile[k-1]; var b=profile[k];
                float blend=InverseLerp(a.y,b.y,y);
                float w=Lerp(a.w,b.w,blend),d=Lerp(a.d,b.d,blend);
                float z=d*Sqrt(Max(.06f,1-x*x/(w*w)))+side*Lerp(a.z,b.z,blend)
                    +13+4*Sin(17*u+2*t)+17*Pow(t,6);
                return new Vector3(x,y,side*z);
            }
            Patch(24,32,(u,t)=>Point(Drape(u,t),u<.07f||u>.94f?0xa33231:trim,.94f+.06f*Cos(u*17)),false,side>0);
            foreach(float u in new[]{.09f,.91f})
                Patch(1,32,(a,t)=>Point(Drape(u+.022f*a,t)+Vector3.forward*side*2,cream),false,side>0);
        }
        // Fold the orna around the hip. The back edge opens out over the
        // skirt and the two loose ends share its thigh weights while seated.
        for(int side=-1;side<=1;side+=2)
        {
            Vector3 Tail(float u,float t)
            {
                float x=-181+100*u-39*t-11*Sin(t*PI)+5*Sin(9*u+2*t);
                if(side>0) x+=32*t*u;
                float y=981-26*u-t*(306-54*u);
                float z=Lerp(87+81*u,93+72*u,t)+8*Sin(19*u+t*3)+18*Sin(t*PI);
                return new(x,y,side*z);
            }
            Part(Hips,Silk,Torso);
            Patch(32,24,(u,t)=>Point(Tail(u,t),u<.07f||u>.94f?0xa33231:trim,.93f+.07f*Cos(19*u+3*t)),false,side>0);
            Part(Hips,Metal,Torso);
            foreach(float t in new[]{.86f,.93f})
                Patch(32,1,(u,a)=>Point(Tail(u,t+.022f*a)+side*Vector3.forward*2,cream),false,side>0);
            for(int i=0;i<=10;i++)
            {
                var d=Tail(.1f*i,1);
                Egg(gold,d.x,d.y-8,d.z,3,12,3);
            }
            Part(Hips,Silk,Torso);
            Egg(trim,-137,969,side*126,54,26,40,-18);
        }
        Part(Spine,Silk);
        Egg(trim,116,1446,0,62,18,85,-9);
        Part(Spine,Metal);
        for(int s=-1;s<=1;s+=2)
            Sweep(gold,2.3f,new(s*66,1464,-25),new(s*85,1412,-142),new(s*43,1393,-127),new(0,1375,-126));
        Egg(gold,0,1364,-129,13,16,6);
    }
}
