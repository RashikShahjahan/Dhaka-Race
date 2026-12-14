using UnityEngine;
using static UnityEngine.Mathf;

public sealed partial class Figure
{
    // Paired looks. The first sixteen pairs are adults, then school-age
    // residents and elders. A null body uses the local tailored outfits.
    const int Adult=16, Youth=5, Senior=5;
    public const int ResidentLooks=2*(Adult+Youth+Senior);
    int look => (style-4)/2;
    bool child => style>=4+2*Adult && !elder;
    bool elder => style>=4+2*(Adult+Youth);
    static readonly string[] women={
        "Suit",null,"Casual",null,null,null,"Worker",null,
        "Casual",null,null,null,null,null,null,null,
        "Casual",null,"Casual",null,null,
        null,"Suit",null,null,null
    };
    static readonly string[] men={
        "Casual2","Suit",null,null,"Casual",null,"Worker","Casual2",
        null,"Casual2",null,null,null,"Casual2",null,null,
        "Casual","Casual2",null,"Casual",null,
        null,null,"Casual2",null,null
    };
    static readonly string[] hairstyles={
        "SimpleParted","Buzzed","BuzzedFemale","Long","Buns","SidePart","Knot",
        "Man_TiedUp","Man_SidePart","Man_LowTie","Man_Long","Woman_Long"
    };
    static readonly int[] womenHair={11,6,4,3,0,11,9,6,3,4,11,0,3,6,4,9,4,3,0,6,11,6,0,9,3,6};
    static readonly int[] menHair={5,8,1,0,7,10,1,5,8,1,9,0,1,8,5,10,2,5,1,0,8,1,0,8,9,1};
    string outfit => style<4?null:(woman?women:men)[look];
    bool sari => woman && style>=4 && (look==4 || look==10 || look==13 || look==21 || look==23 || look==24);
    bool lungi => !woman && style>=4 && (look==3 || look==10 || look==22 || look==25);
    bool scarf => woman && style>=4 && (look==5 || look==9 || look==15 || look==19 || look==25);
    bool glasses => style>=4 && (look==1 || look==9 || look==12 || look==18 || look==21 || look==23);
    bool beard => !woman && !child && (style==1 || style>=4 && (look%3==2 || look==10 || look==21));
    static readonly int[] fabrics={0xb63546,0x285c8c,0x137567,0xd67228,0x743b81,0xe0a238,
        0x317d9a,0x56663f,0x753547,0xf4d6a3,0x345052,0x4c3b68,0x3461a8,0xd04f32,0x488d7f,0xc06385,
        0x7291b2,0x36364a,0x39816b,0x932b53,0xd1bfae,0x785837,0x946aba,0x1f425e};
    static readonly int[] accents={0xefaa47,0xffe1b0,0x3da59c,0xc32f45,0x552949,0x315570,0xff8254,0x87bba6};

    // Stable across reloads and independent of the order actors leave a pool.
    static uint Hash(int id)
    {
        uint x=unchecked((uint)id+0x9e3779b9u);
        x=unchecked((x^(x>>16))*0x7feb352du);
        x=unchecked((x^(x>>15))*0x846ca68bu);
        return x^(x>>16);
    }
    public static int Design(int id,int age)
    {
        uint key=Hash(id);
        int pair=age<16?Adult+(int)(key%Youth):age>=65?Adult+Youth+(int)(key%Senior):(int)(key%Adult);
        return 4+2*pair+(id&1);
    }


    static readonly int shirt=Shader.PropertyToID("_ClothColor"),border=Shader.PropertyToID("_TrimColor");
    static readonly MaterialPropertyBlock dyes=new();
    public static MaterialPropertyBlock Fabric(int id)
    {
        uint h=Hash(id^0x253a9);
        dyes.SetColor(shirt,Pottery.C(fabrics[h%fabrics.Length]));
        dyes.SetColor(border,Pottery.C(accents[(h>>8)%accents.Length]));
        return dyes;
    }
    public static Vector3 Fit(SkinnedMeshRenderer renderer,int id)
    {
        renderer.SetPropertyBlock(Fabric(id));
        uint h=Hash(id^0x253a9);
        float build=.86f+.038f*((h>>12)%10);
        return new Vector3(build,.945f+.011f*((h>>19)%12),.91f+.025f*((h>>24)%10));
    }

    void Outfit()
    {
        var piece=ModelKit.Get("modular_"+(woman?"women":"men")+outfit);
        int first=v.Count;
        int[] palette={skin,cloth,pants,0x49332d,0xffefdc,trim};
        for(int i=0;i<piece.points.Length;i++)
        {
            var p=piece.points[i];
            var tag=piece.paint[i];
            int side=p.x<0?0:1;
            BoneWeight weight;
            if(woman && outfit=="Worker" && tag.b==1 && tag.g<100 && p.y<1100)
                p.y-=56*InverseLerp(1100,992,p.y);
            if(tag.b==1)
            {
                if(tag.g>0 && tag.g<255 && p.y>1200)
                    weight=Blend(Spine,Arm+side,tag.g/255f);
                else if(tag.g>127)
                    weight=p.y>940?Blend(Elbow+side,Arm+side,InverseLerp(1015,1140,p.y)):
                        Blend(Wrist+side,Elbow+side,InverseLerp(793,875,p.y));
                else weight=Torso(p);
            }
            else if(tag.b==2) weight=Blend(Foot+side,Knee+side,InverseLerp(84,157,p.y));
            else if(p.y>785) weight=Torso(p);
            else weight=p.y<200?Blend(Foot+side,Knee+side,InverseLerp(84,157,p.y)):
                Blend(Knee+side,Thigh+side,InverseLerp(440,580,p.y));
            finish=tag.r==0?Skin:(byte)255;
            Point(p,palette[tag.r]);
            weights[weights.Count-1]=weight;
        }
        foreach(int j in piece.indices) triangles.Add(first+j);
        if(outfit=="Worker" && woman)
        {
            Part(Hips,255,Torso);
            Loft(pants,0,0,new(851,179,144),new(963,170,150),new(1023,156,134));
            Loft(0x60413a,0,0,new(935,181,149),new(975,170,144));
            Egg(gold,0,956,-149,27,18,6);
        }
        Part(Spine,Skin);
        Loft(skin,0,0,new(1370,52,52),new(1435,47,46),new(1486,44,46),new(1540,53,54));
    }

    // One continuous wrap. The pleats follow both knees in a seated pose.
    void WrapSkirt()
    {
        BoneWeight Skirt(Vector3 p)
        {
            if(p.y>=740) return Torso(p);
            float right=InverseLerp(-134,134,p.x), thigh=InverseLerp(438,565,p.y);
            return new BoneWeight { boneIndex0=Thigh, weight0=thigh*(1-right),
                boneIndex1=Thigh+1, weight1=thigh*right, boneIndex2=Knee, weight2=(1-thigh)*(1-right),
                boneIndex3=Knee+1, weight3=(1-thigh)*right };
        }
        float hem=sari?68:185;
        Vector3 Fold(float u,float y,float offset)
        {
            float a=u*PI*2, flare=InverseLerp(955,hem,y);
            float pleat=(sari?10:4)*Cos(a*16+flare*.7f)*(1+Max(0,-Cos(a)));
            float w=Lerp(179,sari?243:210,flare)+offset;
            float d=Lerp(110,152,flare)+pleat*Min(1,flare*4)+offset;
            return new(w*Sin(a),y+pleat*.33f*flare,d*Cos(a));
        }
        Part(Hips,sari?Cotton:(byte)99,Skirt);
        Patch(64,23,(u,t)=>Point(Fold(u,Lerp(hem,967,t),0),sari?cloth:0x265584));
        Part(Hips,Silk,Skirt);
        void Band(float low,float high,int color,float radius)
        {
            Patch(64,2,(u,t)=>Point(Fold(u,hem+Lerp(low,high,t),radius),color));
        }
        Band(0,64,trim,4);
        Band(8,16,cream,7);
        Band(51,58,gold,7);
        Band(76,84,sari?gold:cream,4);
    }

    void HeadScarf()
    {
        // Frame the forehead and chin in one continuous folded edge.
        // Further back, widen the cloth into a cowl over the shoulders.
        Part(Head,Silk);
        Vector3 Wrap(float a,float t)
        {
            float up=Cos(a), side=Sin(a), fall=Pow(.5f-.5f*up,2);
            float drape=Sin(PI*t);
            float w=(81+55*drape+14*fall)*Cos(PI*.5f*t);
            float y=1572+99*up+drape*(86*up-30*fall);
            float z=-99+31*side*side-6*fall+275*t;
            return new(w*side,Lerp(y,1582,Max(0,2*t-1)),z);
        }
        Patch(64,26,(u,t)=>Point(Wrap(u*PI*2,t),trim,.91f+.083f*Cos(16*PI*u+4*t)),true,true);
        Part(Head,Metal);
        Patch(64,1,(u,t)=>Point(Wrap(u*PI*2,t*.025f)+Vector3.back*2,cream),true,true);
    }

    void HairPiece()
    {
        if(scarf) HeadScarf();
        else HairMesh();
        if(glasses) Spectacles();
    }

    void HairMesh()
    {
        Part(Head,Hair);
        int cut=(woman?womenHair:menHair)[look];
        var piece=ModelKit.Get("Hair_"+hairstyles[cut]);
        int first=v.Count;
        foreach(var point in piece.points)
        {
            var p=point;
            // Fit the hairline to our rounder forehead, keeping long locks loose.
            float edge=InverseLerp(1540,1640,p.y);
            if(cut==5 || cut==8) p.y-=Max(0,p.y-1652)*.27f;
            if(cut==4) p.x*=.86f;
            p.x*=1+.065f*edge;
            p.z=p.z*(1+.055f*edge)+5;
            Point(p,hair,.84f+.4f*InverseLerp(1530,1760,p.y));
        }
        foreach(int j in piece.indices) triangles.Add(first+j);
        if(outfit=="Worker")
        {
            Part(Head,255);
            Loft(0xffb52c,0,0,new(1651,122,142,5),new(1663,126,145,5),new(1701,118,137,6),
                new(1742,88,98,9),new(1759,49,60,10),new(1763,1,1,10));
            Egg(0xf4a21c,0,1658,-79,111,9,105,0,24);
        }
    }

    void Spectacles()
    {
        Part(Head,Metal);
        const int frame=0x362532;
        for(int s=-1;s<=1;s+=2)
        {
            Patch(8,36,(u,t)=>{
                float a=2*PI*t,b=2*PI*u;
                float x=40+(32+2.6f*Cos(b))*Cos(a);
                float y=1592+(22+2.6f*Cos(b))*Sin(a);
                Point(new(s*x,y,-119+x*x*.0046f+2.6f*Sin(b)),frame);
            },true,s>0);
            Sweep(frame,2.2f,new(72*s,1593,-95),new(88*s,1598,-71),new(99*s,1597,-28),new(98*s,1587,2));
        }
        Sweep(frame,2.3f,new(-9,1596,-118),new(-5,1600,-119),new(5,1600,-119),new(9,1596,-118));
    }
}
