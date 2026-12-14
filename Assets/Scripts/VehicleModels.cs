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
        m.Sign(0,.49f,.813f,.229f,.064f,6,amber,true);
        m.Box(0,.489f,-.82f,.215f,.047f,.022f,tyre);
        m.Sign(0,.489f,-.834f,.21f,.06f,7,amber);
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

    // A cycle rickshaw faces +Z. The hood ribs fan out from the seat hinge.
    public static Mesh Rickshaw(int paint,int lining)
    {
        var m=new Pottery();
        const int blue=0x156467, rose=0xf12e57, gold=0xffbd32;
        void Tube(Vector3 a,Vector3 b,float r,int c)
        {
            var axis=(b-a).normalized;
            var x=Vector3.Cross(axis,Abs(axis.x)>.9f?Vector3.up:Vector3.right).normalized*r;
            var y=Vector3.Cross(axis,x);
            Vector3 p=x;
            for(int i=1;i<=6;i++)
            {
                var q=x*Cos(i*PI/3)+y*Sin(i*PI/3);
                m.Face(a+p,a+q,b+q,b+p,c);
                p=q;
            }
        }
        void Spokes(float x,float z)
        {
            var hub=new Vector3(x,.103f,z);
            Vector3 Ring(int i,float r) => hub+new Vector3(0,Cos(i*PI/14),Sin(i*PI/14))*r;
            for(int i=0;i<28;i++)
            {
                var a=Ring(i,.096f);
                var b=Ring(i+1,.096f);
                Tube(a,b,.009f,tyre);
                Tube(Ring(i,.087f),Ring(i+1,.087f),.003f,chrome);
                if(i%2==0) Tube(hub,a,.00125f,chrome);
            }
            Tube(hub-Vector3.right*.019f,hub+Vector3.right*.019f,.011f,blue);
        }
        Spokes(0,.322f);
        var saddle=new Vector3(0,.278f,.042f);
        var crank=new Vector3(0,.116f,.102f);
        var stem=new Vector3(0,.308f,.251f);
        Tube(crank,saddle,.01f,paint);
        Tube(saddle-Vector3.up*.027f,new Vector3(0,.248f,.27f),.008f,paint);
        Tube(crank,new Vector3(0,.198f,.286f),.01f,paint);
        Tube(crank,new Vector3(0,.103f,-.201f),.01f,blue);
        Tube(stem,new Vector3(0,.163f,.298f),.007f,chrome);
        m.Box(0,.277f,.042f,.078f,.019f,.081f,tyre);
        m.Box(0,.15f,-.074f,.288f,.029f,.128f,blue);
        m.Box(0,.205f,-.214f,.302f,.137f,.174f,paint);
        m.Box(0,.277f,-.212f,.313f,.036f,.185f,rose);
        m.Box(0,.339f,-.289f,.299f,.118f,.041f,lining);
        Tube(new(-.17f,.103f,-.201f),new(.17f,.103f,-.201f),.012f,tyre);
        for(int s=-1;s<=1;s+=2)
        {
            Spokes(.178f*s,-.201f);
            Tube(new(.017f*s,.103f,.322f),new(0,.185f,.285f),.005f,chrome);
            Tube(stem,new(.062f*s,.316f,.247f),.006f,chrome);
            Tube(new(.062f*s,.316f,.247f),new(.05f*s,.316f,.19f),.008f,tyre);
            Tube(new(.14f*s,.271f,-.14f),new(.14f*s,.349f,-.152f),.007f,gold);
            Tube(new(.14f*s,.349f,-.152f),new(.14f*s,.36f,-.291f),.01f,blue);
            for(int j=0;j<14;j++)
            {
                Vector3 Arch(int t) => new(.178f*s,.103f+.115f*Sin(t*PI/14),-.201f+.115f*Cos(t*PI/14));
                Tube(Arch(j),Arch(j+1),.017f,j%4==0?gold:paint);
            }
        }

        Vector3 Hood(int i,int j)
        {
            float a=(i-8)*PI/16, b=(j-7)*.217f;
            return new(.183f*Sin(a),.344f+(.12f+.123f*Cos(a))*Cos(b),-.198f+.156f*Sin(b));
        }
        for(int j=0;j<11;j++)
        for(int i=0;i<16;i++)
        {
            var a=Hood(i,j); var b=Hood(i+1,j); var c=Hood(i+1,j+1); var d=Hood(i,j+1);
            m.Face(a,d,c,b,j%3==0?lining:paint);
            m.Face(a,b,c,d,0x9c363e);
            if(j%3==0 || j==10) Tube(a,b,.004f,gold);
            if(j==10)
            {
                Tube(d,c,.008f,gold);
                var p=(d+c)*.5f;
                Tube(p,p-Vector3.up*(i%2==0?.027f:.018f),.006f,i%2==0?rose:lining);
            }
            if(i==0 || i==15)
            {
                var hinge=new Vector3(i==0?-.167f:.167f,.335f,-.193f);
                var start=i==0?a:b; var end=i==0?d:c;
                m.Face(start,hinge,end,end,paint);
                m.Face(end,hinge,start,start,paint);
                if(j%2==0) Tube(start,hinge,.004f,gold);
            }
        }
        // Enamel backboard with a painted lotus, leaf sprays and tassels.
        m.Box(0,.277f,-.328f,.319f,.182f,.057f,blue);
        for(int s=-1;s<=1;s+=2)
        {
            m.Box(0,.277f+.076f*s,-.36f,.304f,.012f,.008f,gold);
            m.Box(.148f*s,.277f,-.36f,.009f,.149f,.008f,ivory);
            for(int i=0;i<4;i++)
            {
                float x=(.054f+i*.022f)*s;
                m.Oval(x,.243f+i*.016f,-.364f,.019f,.05f,.008f,0x7fde73,s*32,0,8);
                m.Oval(x,.317f-i*.005f,-.364f,.017f,.017f,.008f,ivory,0,0,8);
                Tube(new(x,.19f,-.33f),new(x,.158f,-.33f),.006f,i%2==0?rose:gold);
            }
        }
        for(int i=-2;i<=2;i++)
            m.Oval(i*.016f,.278f-Abs(i)*.009f,-.367f,.029f,.078f,.009f,rose,-i*28,0,10);
        m.Oval(0,.242f,-.37f,.073f,.019f,.01f,gold);
        return m.BuildMesh("Dhaka cycle rickshaw");
    }
}
