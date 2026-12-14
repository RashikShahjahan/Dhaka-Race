using UnityEngine;

// In the authored buildings one storey is about three units high and
// the entrance faces -Z. Keep additions within the existing parcel.
public static class StreetFront
{
    public const float EntranceHeight=2.21f;
    const int timber=0x78422e, frame=0x31323d, sandstone=0xdfba93, brass=0xffc568,
        pane=0x28445a, terracotta=0xb55536, plaster=0xfbe4bf;
    static readonly int[] dyes={0xe7543c,0x36958f,0xffb628,0xb3355e,0x5382b8,0xffe19e};
    public static void Finish(Mesh mesh)
    {
        var m=new Pottery();
        string name=mesh.name;
        int variant=name[name.Length-1]-'0';
        if(name.StartsWith("old_"))
        {
            float roof=mesh.bounds.max.y-4;
            Terrace(m,roof,variant);
            Front(m,-7.55f,variant);
        }
        if(name.StartsWith("suburb_"))
        {
            if(variant==1) Terrace(m,10.08f,2);
            Front(m,-6.79f,variant+4);
        }
        if(name.StartsWith("luxury_"))
        {
            float roof=mesh.bounds.max.y-2.15f;
            Parapet(m,roof,0xddd3c6);
            Garden(m,roof,-4.7f,5.5f,variant);
            Garden(m,roof,4.7f,5.5f,variant+1);
            Shade(m,roof,0,4.48f,0x855641);
            for(int i=-1;i<=1;i+=2)
                m.Box(i*2.19f,1.22f,-7.07f,.12f,2.44f,.26f,brass);
        }
        m.AppendTo(mesh);
    }

    public static Mesh Wires()
    {
        var m=new Pottery();
        var a=Vector3.back*3;
        var b=Vector3.forward*3;
        var across=Vector3.right;
        const int cable=0x332d39;
        var up=Vector3.up;
        foreach(var p in new[]{a,b})
        {
            m.Pot(p.x,.837f,p.z,.033f,.024f,1.674f,0x887468,6);
            m.Box(p.x,1.556f,p.z,.342f,.026f,.023f,frame);
            for(int s=-1;s<=1;s++)
            {
                var cap=p+across*(.137f*s);
                m.Pot(cap.x,1.593f,cap.z,.017f,.014f,.067f,0x53484a,6);
            }
        }
        for(int j=-1;j<=2;j++)
        {
            Vector3 Span(float t) => Vector3.Lerp(a,b,t)+across*(j==2?0:.137f*j)
                +up*((j==2?1.428f:1.619f)-(.122f+.041f*j)*4*t*(1-t));
            var edge=up*(j==2?.006f:.0032f);
            for(int k=0;k<10;k++)
            {
                var l=Span(k*.1f); var r=Span((k+1)*.1f);
                m.Face(l-edge,l+edge,r+edge,r-edge,cable);
                m.Face(r-edge,r+edge,l+edge,l-edge,cable);
            }
        }
        return m.BuildMesh("Kerbside wires");
    }

    public static void Produce(Mesh mesh)
    {
        var m=new Pottery();
        m.Box(0,1.116f,0,2.19f,.127f,.985f,timber);
        for(int i=-2;i<=2;i++)
            m.Box(.52f*i,1.211f,0,.037f,.124f,.971f,sandstone);
        string[] produce={"pineapple","watermelon","cabbage","tomato"};
        for(int j=0;j<4;j++)
        for(int k=-1;k<=1;k++)
            m.Model(produce[j],(j-1.5f)*.52f,1.178f,k*.313f,.35f,j==0?.538f:.28f,.3f,12*k);
        m.AppendTo(mesh);
    }

    static void Parapet(Pottery m,float y,int color)
    {
        for(int s=-1;s<=1;s+=2)
        {
            m.Box(7.15f*s,y+.28f,0,.28f,.59f,14.36f,color);
            m.Box(0,y+.28f,7.04f*s,14.15f,.59f,.28f,color);
            m.Box(7.15f*s,y+.61f,0,.38f,.09f,14.42f,plaster);
            m.Box(0,y+.61f,7.04f*s,14.11f,.09f,.38f,plaster);
        }
    }

    static void Garden(Pottery m,float y,float x,float z,int variant)
    {
        m.Box(x,y+.29f,z,3.22f,.6f,1.03f,terracotta);
        m.Box(x,y+.6f,z,3.38f,.14f,1.13f,sandstone);
        for(int j=-1;j<=1;j++)
        {
            float height=.99f+(variant+j+3)%3*.28f;
            m.Model("plant-bushdetailed",x+j*.99f,y+.64f,z,1.41f,height*.7f,1.2f,j*100);
        }
    }

    static void Shade(Pottery m,float y,float x,float z,int color)
    {
        for(int s=-1;s<=1;s+=2)
        {
            for(int k=-1;k<=1;k+=2)
                m.Box(x+s*2.28f,y+1.22f,z+k*1.51f,.15f,2.45f,.15f,frame);
            m.Box(x,y+2.38f,z+s*1.51f,5.12f,.16f,.2f,timber);
        }
        for(int j=-4;j<=4;j++)
            m.Box(x+j*.56f,y+2.51f,z,.41f,.14f,3.88f,color);
    }

    static void Terrace(Pottery m,float y,int variant)
    {
        Parapet(m,y,variant%2==0?0xc78661:0xcf905c);
        Garden(m,y,-4.78f,-5.72f,variant);
        if(variant==0 || variant==3)
        {
            Shade(m,y,2.84f,3.45f,variant==0?0x398d87:0xc86043);
            Garden(m,y,2.54f,3.55f,variant);
        }
        else
        {
            // Laundry hung between two steel uprights.
            for(int s=-1;s<=1;s+=2)
                m.Box(2+s*3.43f,y+1.17f,4,.1f,2.34f,.1f,frame);
            m.Box(2,y+2.17f,4,6.86f,.047f,.047f,frame);
            for(int i=0;i<5;i++)
            {
                float length=i%2==0?1.58f:1.16f;
                m.Box(-.59f+i*1.27f,y+2.18f-length*.5f,4,1.12f,length,.059f,dyes[(i+variant)%6]);
                m.Box(-.59f+i*1.27f,y+2.28f-length,4,1.12f,.063f,.068f,plaster);
            }
        }
        Garden(m,y,-3.6f,5.9f,variant+2);
    }

    static void Front(Pottery m,float wall,int variant)
    {
        bool old=variant<4;
        float z=wall-.17f;
        int wood=variant%2==0?timber:0x246865;
        // Stone plinth, glazed entry with transom, paired brass pulls.
        m.Box(0,.12f,wall-.4f,14.48f,.24f,.95f,sandstone);
        m.Box(-1.08f,.116f,wall-1,3.01f,.14f,.54f,plaster);
        m.Box(-1.08f,1.29f,z,2.61f,EntranceHeight,.24f,frame);
        for(int s=-1;s<=1;s+=2)
        {
            m.Box(-1.08f+s*.597f,1.35f,z-.132f,1.1f,1.77f,.055f,pane);
            m.Box(-1.08f+s*.13f,1.22f,z-.2f,.045f,.48f,.065f,brass);
        }
        m.Box(-1.08f,2.29f,z-.16f,2.48f,.084f,.04f,brass);
        for(int side=-1;side<=1;side+=2)
        {
            float x=side<0?-4.74f:4.46f;
            m.Box(x,1.3f,z,4.29f,2.16f,.22f,wood);
            m.Box(x,1.41f,z-.13f,4.01f,1.61f,.067f,variant%3==1?pane:0x442e2c);
            m.Box(x,2.18f,z-.198f,3.52f,.084f,.081f,0x1ffde83);
            for(int j=-1;j<=1;j++)
            {
                float bay=x+1.28f*j;
                if(variant%3!=1 || side==1)
                {
                    // Rows of folded cloth, boxes and jars behind the counter.
                    for(int k=0;k<3;k++)
                    {
                        int shade=dyes[(variant+2*k+j+3)%6];
                        float h=.19f+.068f*((variant+j+3+k)%3);
                        m.Box(bay,1.12f+.352f*k,z-.242f,.86f,h,.18f,shade);
                        m.Box(bay+.2f,1.12f+.352f*k,z-.342f,.092f,h,.03f,plaster);
                    }
                }
                m.Box(bay-.627f,1.4f,z-.36f,.077f,1.58f,.12f,wood);
            }
            m.Box(x,.59f,z-.35f,4.14f,.72f,.64f,wood);
            m.Box(x,.947f,z-.39f,4.28f,.107f,.79f,sandstone);
            if(side>0 && (variant==0 || variant==4))
            {
                m.Model("kitchencoffeemachine",x-.89f,1.002f,z-.48f,.685f,.9f,.6f);
                m.Model("cup-tea",x+.34f,1.002f,z-.49f,.42f,.292f,.352f);
            }
            if(variant==6)
            {
                for(int i=-2;i<=2;i++)
                    m.Model(i%2==0?"pumpkin":"cabbage",x+i*.722f,1.002f,z-.51f,.581f,.527f,.524f,i*37);
            }
            if(!old)
            {
                int tint=variant==4?0x308c88:variant==5?0xd34c3c:0x395584;
                for(int j=-4;j<=4;j++)
                {
                    int stripe=j%2==0?tint:plaster;
                    m.Box(x+.49f*j,2.442f,z-.62f,.49f,.104f,1.39f,stripe);
                    m.Box(x+.49f*j,2.33f,z-1.27f,.49f,.225f,.09f,stripe);
                }
            }
        }
        if(variant==1 || variant==3)
            m.Model("bench",7.69f,0,.74f,4.9f,1.56f,1.23f,-90);
        if(variant==5)
            m.Model("pottedplant",1.35f,.24f,z-.38f,1.06f,1.94f,.93f);
        m.Model("plantsmall2",-2.596f,.24f,z-.52f,.72f,1.24f,.72f);
        m.Model("plantsmall3",.54f,.24f,z-.52f,.82f,1.04f,.82f);
    }
}
