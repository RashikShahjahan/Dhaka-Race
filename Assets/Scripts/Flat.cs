using UnityEngine;

// The waterfront apartment is fictional. Its open front faces the river.
public class Flat : Pottery
{
    const int teak=0x935439, walnut=0x613c32, oak=0xd79055, brass=0xffb94e, porcelain=0xfff2d5,
        sea=0x238781, rose=0xe65555, black=0x293840, mint=0x97d9b2, leaf=0x318958;
    public static readonly string[] Names = { "Kitchen", "Bed", "Shower", "Sofa", "Studio", "Dining table", "Front door", "Garden", "Phone" };
    public static readonly Vector3[] Objects = {
        new Vector3(-3,1,3.42f), new Vector3(3.85f,.8f,2.36f), new Vector3(-5.27f,1,.28f),
        new Vector3(-3.1f,.88f,-2.49f), new Vector3(5.34f,1,-.87f), new Vector3(-.56f,.78f,.42f),
        new Vector3(.27f,1,3.94f), new Vector3(3.56f,.64f,-3.54f), new Vector3(1.42f,0,-2.08f)
    };
    public static readonly Vector3[] Spots = {
        new Vector3(-2.85f,0,2.23f),new Vector3(2.2f,0,2.05f),new Vector3(-4.05f,0,.42f),
        new Vector3(-2.8f,0,-1.34f),new Vector3(4,0,-.77f),new Vector3(-1.91f,0,.43f),
        new Vector3(.28f,0,3.18f),new Vector3(3.34f,0,-2.68f),new Vector3(1.42f,0,-2.08f)
    };
    int fabric, accent;
    bool Has(int flags,int bit) => (flags & (1<<bit)) != 0;
    public Flat(Household family)
    {
        fabric = new[]{0x148781,0xb7516b,0x536bad}[family.palette];
        accent = new[]{0xf27454,0xefa739,0x69b490}[family.palette];
        Box(-7.12f,-1.28f,0,1.8f,.54f,15.2f,0xbd8051);
        for(int i=0;i<30;i++) Box(-7.12f,-1.035f,i*.5f-7.25f,1.77f,.08f,.488f,0xe2ad77);
        for(int i=0;i<16;i++) Box(-7.96f,-.77f,i-7.5f,.082f,.53f,.082f,walnut);
        Box(-7.96f,-.47f,0,.09f,.1f,15.24f,teak);
        Shell();
        Kitchen();
        Bedroom();
        Lounge();
        Studio();
        if (Has(family.upgrades,0)) { Pot(-2.55f,1.35f,3.55f,.2f,.18f,.34f,rose); Pot(-2.55f,1.55f,3.55f,.21f,.18f,.1f,black); }
        if (Has(family.upgrades,1)) { Rug(3.52f,2.05f,3.35f,3.48f,accent); }
        if (Has(family.upgrades,3)) { Plant(-.6f,0,-3.31f,1.4f,brass); Plant(-1.28f,0,-3.45f,.73f,rose); }
        if (Has(family.upgrades,4)) { Box(5.52f,1.42f,.08f,.12f,1,.68f,black); Box(5.45f,1.42f,.08f,.03f,.9f,.58f,0x195abbc); }
    }

    void Shell()
    {
        Box(0,-.45f,0,12.4f,.65f,8.4f,0x75483f,0,.12f);
        Box(0,-.18f,0,12.46f,.14f,8.46f,0xf5ae62);
        Box(0,-.085f,0,12.35f,.16f,8.35f,walnut);
        var rng = new System.Random(7);
        int[] planks = {0xe8ae73,0xf3bb7f,0xedb677,0xf4bf85,0xe9ad70};
        for (int row=0;row<16;row++)
        {
            float start=-6;
            while (start<6)
            {
                float width=Mathf.Min(6-start,rng.Next(18,40)*.1f);
                Box(start+width/2,-.03f,-3.75f+row*.5f,width-.008f,.06f,.492f,planks[rng.Next(5)],0,.006f);
                start+=width;
            }
        }
        Box(0,1.37f,4,12.26f,2.75f,.18f,0xffd192);
        Box(-6,1.37f,0,.18f,2.75f,8.1f,0x9ed2bf);
        Box(-6,2.76f,0,.25f,.12f,8.25f,porcelain);
        Box(0,2.76f,4,12.34f,.12f,.25f,porcelain);
        Box(-5.89f,.12f,0,.1f,.23f,8.08f,teak);
        Box(0,.12f,3.85f,12,.23f,.1f,teak);
        Box(1.28f,1.29f,2.62f,.16f,2.58f,2.66f,0xefac79);
        Box(1.28f,2.61f,2.62f,.22f,.11f,2.75f,porcelain);
        Box(.17f,1.21f,3.84f,1.34f,2.44f,.15f,walnut);
        Box(.17f,1.15f,3.74f,1.14f,2.30f,.1f,fabric);
        for (int i=-1;i<=1;i++) Box(.17f+i*.32f,1.74f,3.68f,.26f,.71f,.03f,0x1ffecc1);
        Box(.17f,.68f,3.67f,.88f,.94f,.06f,sea);
        Oval(.58f,1.1f,3.6f,.14f,.14f,.14f,brass);
        for (int i=0;i<3;i++)
        {
            float x=new[]{-3.28f,2.19f,5.13f}[i];
            Box(x,1.86f,3.86f,1.39f,1.47f,.12f,teak);
            Box(x,1.86f,3.78f,1.24f,1.3f,.06f,0x1ffedbd);
            for (int j=-1;j<=1;j++) Box(x+.33f*j,1.86f,3.71f,.047f,1.32f,.05f,teak);
            Box(x,2.12f,3.71f,1.3f,.065f,.06f,teak);
            Box(x,1.17f,3.67f,1.56f,.11f,.34f,porcelain);
            for (int j=-1;j<=1;j+=2)
                for(int k=0;k<3;k++) Box(x+j*(.54f+k*.096f),1.99f,3.61f,.125f,1.48f,.17f,k==1?accent:0xffa969,0,.05f);
        }
        // Low edge and flower boxes on the balcony.
        Box(4,-.002f,-3.49f,4,.04f,1.05f,teak);
        for (int i=0;i<=10;i++) Box(2+i*.4f,.35f,-3.98f,.045f,.7f,.045f,black);
        Box(4,.72f,-3.98f,4.15f,.09f,.09f,oak);
        for(int j=0;j<5;j++) Plant(2.5f+j*.72f,.04f,-3.54f,.62f+j%2*.29f,j%2==0?rose:porcelain);
    }

    void Kitchen()
    {
        for(int i=0;i<10;i++) for(int j=0;j<5;j++)
            Box(-5.68f+i*.5f,.013f,1.70f+j*.5f,.49f,.03f,.49f,(i+j)%2==0?0x9ecac0:0xffe4bb);
        for(int j=0;j<4;j++)
        {
            float x=-4.28f+.84f*j;
            Box(x,.56f,3.4f,.83f,1,.87f,fabric);
            Box(x,.55f,2.94f,.72f,.85f,.05f,0x4fb0a2);
            Box(x,.87f,2.90f,.31f,.04f,.045f,brass);
        }
        Box(-3.04f,1.1f,3.39f,3.54f,.16f,1,porcelain);
        Box(-5.31f,1.14f,3.29f,1.02f,2.22f,1.09f,mint,0,.09f);
        Box(-5.31f,1.52f,2.73f,1.01f,.05f,.06f,sea);
        Box(-4.99f,1.18f,2.67f,.08f,.44f,.12f,porcelain);
        Box(-5.44f,1.86f,2.71f,.3f,.39f,.06f,porcelain,-2);
        Oval(-5.4f,2.03f,2.67f,.1f,.1f,.1f,rose);
        Box(-3.32f,1.19f,3.35f,1,.04f,.66f,black);
        Pot(-3.4f,1.39f,3.35f,.24f,.28f,.38f,rose);
        Pot(-3.4f,1.6f,3.35f,.3f,.16f,.10f,porcelain);
        Pot(-3.4f,1.7f,3.35f,.055f,.075f,.1f,black);
        Plant(-4.45f,1.18f,3.4f,.61f,brass);
        Box(-1.79f,2.14f,3.58f,1,.85f,.53f,oak);
        Box(-1.79f,2.14f,3.3f,.91f,.77f,.08f,porcelain);
        for(int i=0;i<3;i++) Pot(-2+i*.23f,1.34f,3.28f,.1f,.1f,.32f,i==1?brass:teak);
        // Tiled wash nook, shower head and folded towels.
        for(int i=0;i<6;i++) for(int j=0;j<6;j++)
            Box(-5.87f,.21f+i*.42f,-.84f+j*.42f,.08f,.405f,.405f,(i+j)%2==0?mint:0x68b9b5);
        Box(-5.23f,.09f,.3f,1.44f,.18f,2.41f,porcelain);
        Box(-5.22f,1.2f,1.49f,1.54f,2.4f,.11f,sea);
        Box(-5.22f,.79f,-.95f,1.54f,1.58f,.13f,0x67c7b8);
        Box(-5.22f,1.58f,-.95f,1.56f,.08f,.15f,brass);
        Box(-5.1f,1.24f,-1.04f,.61f,.78f,.1f,porcelain);
        Pot(-5.72f,1.55f,.6f,.038f,.038f,1.6f,brass);
        Box(-5.46f,2.31f,.6f,.56f,.07f,.07f,brass);
        Pot(-5.2f,2.23f,.6f,.23f,.08f,.14f,brass);
    }

    void Bedroom()
    {
        Box(3.82f,.35f,2.26f,2.17f,.41f,3.01f,teak);
        Box(3.82f,.78f,3.68f,2.27f,1.5f,.19f,walnut);
        for(int i=-3;i<=3;i++) Box(3.82f+i*.28f,1.14f,3.54f,.21f,.67f,.1f,oak);
        Box(3.82f,.63f,2.21f,2.14f,.36f,2.85f,porcelain,0,.15f);
        Box(3.82f,.83f,1.77f,2.18f,.33f,2.02f,accent,0,.15f);
        Box(3.82f,1,2.46f,2.14f,.12f,.3f,porcelain);
        for(int i=0;i<6;i++) Box(3.82f,1,1.03f+i*.21f,2.07f,.02f,.05f,i%2==0?brass:0xffc9a4);
        for(int j=-1;j<=1;j+=2) Box(3.82f+j*.52f,.94f,3.1f,.91f,.29f,.61f,porcelain,0,.13f);
        Box(5.46f,.42f,3.1f,.77f,.83f,.79f,teak);
        Lamp(5.46f,.84f,3.12f);
        Plant(5.54f,0,1.35f,1.56f,porcelain);
        Box(3.71f,2.1f,3.83f,1.07f,1.04f,.09f,walnut);
        Box(3.71f,2.1f,3.77f,.94f,.91f,.06f,porcelain);
        Oval(3.71f,2.17f,3.72f,.54f,.54f,.04f,accent);
        Box(3.71f,1.94f,3.68f,.82f,.19f,.05f,sea);
    }

    void Rug(float x,float z,float w,float d,int color)
    {
        Box(x,.026f,z,w,.035f,d,color);
        Box(x,.047f,z,w-.19f,.012f,d-.19f,porcelain);
        Box(x,.056f,z,w-.27f,.012f,d-.27f,color);
        for(int i=-3;i<=3;i++) for(int j=-1;j<=1;j++)
            Box(x+i*w*.118f,.065f,z+j*d*.29f,.22f,.012f,.22f,j==0?brass:porcelain,45);
    }
    void Lounge()
    {
        Rug(-2.92f,-2.19f,3.85f,2.74f,0xc74b42);
        Box(-3,.42f,-2.48f,3.12f,.55f,1.16f,fabric,0,.13f);
        Box(-3,.94f,-2.07f,3.14f,.93f,.32f,fabric,0,.14f);
        for(int j=-1;j<=1;j++)
        {
            Box(-3+j*.91f,.72f,-2.62f,.89f,.27f,.91f,0x6cc3ac,0,.12f);
            if (j==0) continue;
            Box(-3+j*1.49f,.79f,-2.49f,.26f,.74f,1.17f,fabric,0,.11f);
            Box(-3+j*.92f,1.1f,-2.36f,.57f,.61f,.23f,j==1?brass:porcelain,j*17,.1f);
        }
        Plant(-5.36f,0,-3.12f,1.7f,accent);
        for(int j=-1;j<=1;j++)
        {
            float z=-2.48f+j*.76f;
            Box(-5.82f,1.81f,z,.13f,1.03f,.69f,walnut);
            Box(-5.74f,1.81f,z,.07f,.92f,.58f,porcelain);
            Oval(-5.68f,1.9f,z,.06f,.44f,.43f,j==0?sea:rose);
            Box(-5.65f,1.59f,z,.07f,.23f,.46f,brass);
        }
        Pot(-.56f,.4f,.42f,.4f,.12f,.8f,walnut);
        Pot(-.56f,.83f,.42f,.83f,.83f,.12f,oak,32);
        Pot(-.56f,.91f,.42f,.45f,.45f,.035f,porcelain);
        for(int j=0;j<5;j++) Oval(-.56f+Mathf.Cos(j*1.27f)*.22f,1.04f,.42f+Mathf.Sin(j*1.27f)*.22f,.24f,.23f,.25f,j%2==0?brass:rose);
        for(int j=-1;j<=1;j+=2)
        {
            float z=.42f+j*1.03f;
            Pot(-.56f,.27f,z,.19f,.13f,.54f,teak);
            Pot(-.56f,.56f,z,.36f,.36f,.12f,fabric);
        }
    }
    void Studio()
    {
        Box(5.31f,.84f,-.89f,1.1f,.15f,2.61f,teak);
        for(int j=-1;j<=1;j+=2) Box(5.31f,.4f,-.89f+j*1.04f,.94f,.81f,.31f,oak);
        Box(5.6f,1.44f,-.87f,.12f,1,1.25f,black);
        Box(5.53f,1.44f,-.87f,.04f,.86f,1.13f,0x15bcaca);
        Box(5.12f,.95f,-.87f,.36f,.06f,.85f,porcelain);
        Lamp(5.19f,.92f,-1.83f);
        for(int i=0;i<3;i++) Box(5.18f,.96f+.09f*i,.04f,.59f,.086f,.39f,i==0?rose:i==1?brass:sea,i*5);
        Box(4.49f,.36f,-.85f,.45f,.66f,.48f,walnut);
        Box(4.49f,.7f,-.85f,.67f,.15f,.71f,accent);
    }
    void Lamp(float x,float y,float z)
    {
        Pot(x,y+.05f,z,.23f,.19f,.1f,brass);
        Pot(x,y+.31f,z,.039f,.039f,.52f,walnut);
        Pot(x,y+.65f,z,.31f,.17f,.36f,0x1ffcc65);
    }
    void Plant(float x,float y,float z,float s,int color)
    {
        Pot(x,y+.2f*s,z,.21f*s,.29f*s,.4f*s,color);
        Pot(x,y+.4f*s,z,.31f*s,.31f*s,.08f*s,color);
        Pot(x,y+.444f*s,z,.26f*s,.26f*s,.018f*s,walnut);
        for(int i=0;i<9;i++)
        {
            float a=i*2.4f,k=i<6?.24f:.11f;
            Oval(x+Mathf.Cos(a)*s*k,y+s*(i<6?.67f:.88f),z-Mathf.Sin(a)*s*k,.28f*s,.76f*s,.16f*s,
                i%3==0?0x89bf49:i%3==1?leaf:0x166c53,i<6?-49:-16,a*Mathf.Rad2Deg,8);
        }
    }
}
