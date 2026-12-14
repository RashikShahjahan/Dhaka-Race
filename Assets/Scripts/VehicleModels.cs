using UnityEngine;
using static UnityEngine.Mathf;

// Local +Z is the direction of travel. Each body, its trim and running
// gear are baked into a single mesh shared by the entire traffic stream.
public static class VehicleModels
{
    const int tyre=0x20202b, rubber=0x303440, chrome=0xbac6c3, glass=0x5203748,
        sky=0x466c7c, ivory=0xffefd0, amber=0xffae29, lamp=0x1fff1bd, red=0x1ff4825;

    // Eight-sided panels with independently raked front and rear faces.
    readonly struct Section
    {
        readonly float y,w,rear,nose,corner;
        public Section(float y,float halfWidth,float rear,float nose,float corner=.033f)
        {
            this.y=y; w=halfWidth; this.rear=rear; this.nose=nose; this.corner=corner;
        }
        public Vector3 At(int i)
        {
            int k=i%8;
            float x=(k==0||k==3||k==4||k==7)?w-corner:w;
            float z=k==0||k==7?nose:k==1||k==6?nose-corner:k==2||k==5?rear+corner:rear;
            return new(k<4?x:-x,y,z);
        }
    }

    static void Panel(Pottery m,Section a,Section b,int paint,int top=0)
    {
        for(int i=0;i<8;i++)
        {
            m.Face(a.At(i),a.At(i+1),b.At(i+1),b.At(i),paint);
            if(top!=0 && i>0 && i<7) m.Face(b.At(0),b.At(i),b.At(i+1),b.At(0),top);
        }
    }

    static void Wheel(Pottery m,float x,float z,float r)
    {
        int side=x<0?-1:1;
        var centre=new Vector3(x,r,z);
        Vector3 Ring(float t,float depth,float radius) =>
            centre+r*new Vector3(depth*side,Sin(t)*radius,Cos(t)*radius*side);
        for(int i=0;i<16;i++)
        {
            float a=i*PI/8,b=(i+1)*PI/8;
            void Band(float d,float rad,float end,float rim,int color) =>
                m.Face(Ring(a,d,rad),Ring(a,end,rim),Ring(b,end,rim),Ring(b,d,rad),color);
            Band(-.4f,0,-.4f,1,tyre);
            Band(-.4f,1,.25f,1,tyre);
            Band(.25f,1,.35f,.88f,rubber);
            Band(.35f,.88f,.35f,.62f,tyre);
            Band(.35f,.62f,.38f,.51f,chrome);
            Band(.38f,.51f,.36f,.25f,i%2==0?rubber:chrome);
            Band(.36f,.25f,.42f,0,chrome);
        }
    }

    public static Mesh Bus(int paint)
    {
        var m=new Pottery();
        Panel(m,new(.079f,.217f,-.798f,.793f),new(.124f,.236f,-.82f,.82f),rubber);
        Panel(m,new(.124f,.236f,-.82f,.82f),new(.333f,.236f,-.82f,.82f),paint);
        Panel(m,new(.333f,.236f,-.82f,.82f),new(.514f,.228f,-.813f,.781f),glass);
        Panel(m,new(.514f,.228f,-.813f,.781f),new(.549f,.235f,-.82f,.785f),paint);
        Panel(m,new(.549f,.235f,-.82f,.785f),new(.578f,.212f,-.796f,.752f),ivory,ivory);
        m.Box(0,.598f,-.19f,.335f,.05f,.676f,paint);
        for(int i=0;i<6;i++) m.Box(0,.624f,-.454f+.048f*i,.24f,.009f,.026f,rubber);
        m.Box(0,.629f,.018f,.226f,.016f,.163f,ivory);
        for(int s=-1;s<=1;s+=2)
        {
            Wheel(m,s*.22f,-.491f,.105f);
            Wheel(m,s*.22f,.506f,.105f);
            m.Box(.235f*s,.328f,0,.014f,.019f,1.58f,ivory);
            for(int j=0;j<=7;j++)
                m.Box(.231f*s,.423f,-.772f+.217f*j,.018f,.187f,.022f,j==0||j==7?paint:ivory);
            m.Box(s*.232f,.449f,-.01f,.009f,.012f,1.52f,sky);
            // Paired rising coach stripes, mirrored on the two sides.
            void Stripe(float z,float y,float end,float h,float width,int tint)
            {
                Vector3 a=new(s*.238f,y,z),b=new(s*.238f,h,end),up=Vector3.up*width;
                if(s>0) (a,b)=(b,a);
                m.Face(a,b,b+up,a+up,tint);
            }
            for(int j=0;j<2;j++)
            {
                float y=.155f+j*.052f,w=j==0?.041f:.019f;
                int tint=j==0?ivory:amber;
                Stripe(-.785f,y+.074f,-.32f,y+.074f,w,tint);
                Stripe(-.32f,y+.074f,.027f,y,w,tint);
                Stripe(.027f,y,.78f,y,w,tint);
            }
            m.Box(.16f*s,.205f,.822f,.078f,.05f,.016f,lamp);
            m.Box(.16f*s,.226f,-.822f,.057f,.116f,.019f,rubber);
            for(int k=0;k<3;k++) m.Box(.16f*s,.19f+k*.036f,-.833f,.045f,.024f,.01f,k==2?amber:red);
            m.Box(s*.244f,.504f,.717f,.097f,.014f,.019f,rubber);
            m.Box(s*.285f,.461f,.717f,.036f,.092f,.043f,rubber);
            m.Box(s*.285f,.461f,.694f,.027f,.069f,.008f,chrome);
        }
        for(int j=0;j<2;j++)
        {
            float z=.599f+.093f*j;
            m.Box(-.243f,.306f,z,.02f,.405f,.092f,rubber);
            m.Box(-.254f,.335f,z,.009f,.306f,.065f,sky);
        }
        m.Box(0,.409f,.809f,.016f,.173f,.018f,rubber);
        m.Box(0,.49f,.798f,.283f,.058f,.024f,tyre);
        m.Box(0,.49f,.812f,.181f,.018f,.01f,amber);
        m.Box(0,.489f,-.82f,.215f,.047f,.022f,tyre);
        m.Box(0,.49f,-.834f,.14f,.015f,.01f,amber);
        // Window seal, painted chevrons and a floral medallion above
        // the rear engine vents are visible from the chase camera.
        m.Box(0,.342f,-.821f,.406f,.014f,.018f,rubber);
        m.Box(0,.325f,-.822f,.41f,.012f,.014f,ivory);
        for(int s=-1;s<=1;s+=2)
        {
            m.Box(s*.192f,.422f,-.816f,.012f,.166f,.018f,rubber);
            for(int i=0;i<2;i++)
            {
                float y=.287f+i*.022f;
                Vector3 a=new(.021f*s,y,-.826f),b=new(.178f*s,y+.015f,-.826f);
                if(s>0) (a,b)=(b,a);
                m.Face(a,b,b+Vector3.up*.005f,a+Vector3.up*.014f,i==0?amber:ivory);
            }
            m.Box(s*.141f,.539f,-.818f,.078f,.014f,.009f,red);
        }
        for(int i=0;i<6;i++)
        {
            float a=i*PI/3;
            m.Oval(.022f*Cos(a),.301f+.022f*Sin(a),-.828f,.021f,.021f,.009f,ivory,0,0,8);
        }
        m.Oval(0,.301f,-.833f,.032f,.032f,.012f,amber,0,0,8);
        for(int j=0;j<4;j++)
        {
            m.Box(0,.183f+j*.02f,.822f,.206f,.011f,.012f,rubber);
            m.Box(0,.215f+j*.021f,-.822f,.195f,.012f,.012f,rubber);
        }
        for(int s=-1;s<=1;s+=2)
        {
            m.Box(0,.116f,s*.816f,.435f,.037f,.037f,chrome);
            m.Box(0,.14f,s*.837f,.103f,.044f,.014f,0x197151);
        }
        return m.BuildMesh("City bus");
    }

    public static Mesh Car(int paint,bool taxi,bool van)
    {
        var m=new Pottery();
        float rear=van?-.46f:-.41f,roof=van?.366f:.307f;
        Panel(m,new(.059f,.173f,rear+.015f,.381f),new(.097f,.193f,rear,.416f),rubber);
        Panel(m,new(.097f,.193f,rear,.416f),new(.162f,.191f,rear,.402f),paint);
        Panel(m,new(.162f,.191f,rear,.402f),new(.192f,.183f,rear+.015f,.264f),paint,paint);
        Panel(m,new(.19f,.18f,van?-.437f:-.315f,.251f),new(roof,.149f,van?-.41f:-.18f,.105f),glass);
        Panel(m,new(roof,.149f,van?-.41f:-.18f,.105f),new(roof+.015f,.133f,van?-.393f:-.155f,.09f),paint,paint);
        for(int s=-1;s<=1;s+=2)
        {
            Wheel(m,s*.177f,-.265f,.079f);
            Wheel(m,s*.177f,.256f,.079f);
            m.Box(.186f*s,.18f,-.045f,.011f,.012f,.59f,chrome);
            m.Box(.139f*s,.136f,.404f,.083f,.042f,.022f,lamp);
            m.Box(.13f*s,.143f,rear,.092f,.04f,.022f,red);
            m.Box(.196f*s,.205f,.171f,.05f,.029f,.044f,paint);
            for(int j=0;j<(van?2:1);j++)
            {
                float z=-.027f-j*.222f;
                Vector3 lo=new(.182f*s,.19f,z),hi=new(.152f*s,roof,z),gap=Vector3.forward*.024f*s;
                m.Face(lo,hi,hi+gap,lo+gap,rubber);
            }
        }
        m.Box(0,.114f,.413f,.18f,.048f,.014f,tyre);
        m.Box(0,.124f,rear-.006f,.083f,.033f,.01f,ivory);
        if(taxi)
        {
            m.Box(0,.339f,-.038f,.132f,.042f,.052f,amber);
            m.Box(0,.337f,-.038f,.111f,.016f,.055f,tyre);
        }
        return m.BuildMesh(van?"Microbus":taxi?"Taxi":"Saloon");
    }

    public static Mesh Cng()
    {
        const int green=0x128257;
        var m=new Pottery();
        Wheel(m,0,.216f,.071f);
        for(int s=-1;s<=1;s+=2) Wheel(m,.143f*s,-.17f,.071f);
        Panel(m,new(.067f,.138f,-.273f,.135f),new(.118f,.164f,-.28f,.203f),green);
        Panel(m,new(.118f,.164f,-.28f,.203f),new(.223f,.16f,-.27f,.237f),green,green);
        Panel(m,new(.223f,.16f,-.27f,.237f),new(.386f,.153f,-.263f,.179f),glass);
        Panel(m,new(.386f,.153f,-.263f,.179f),new(.403f,.17f,-.285f,.208f),amber);
        Panel(m,new(.403f,.17f,-.285f,.208f),new(.447f,.14f,-.255f,.176f),tyre,tyre);
        m.Oval(0,.144f,.212f,.159f,.09f,.205f,green);
        m.Oval(0,.203f,.234f,.079f,.079f,.033f,lamp);
        m.Box(0,.151f,-.281f,.123f,.046f,.013f,ivory);
        for(int s=-1;s<=1;s+=2)
        {
            m.Box(s*.16f,.298f,-.026f,.019f,.192f,.026f,tyre);
            m.Box(s*.16f,.229f,-.025f,.019f,.025f,.414f,amber);
            m.Box(s*.119f,.171f,-.274f,.033f,.062f,.025f,red);
            m.Box(s*.172f,.318f,.156f,.038f,.056f,.034f,rubber);
        }
        return m.BuildMesh("CNG");
    }
}
