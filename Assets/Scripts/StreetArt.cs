using UnityEngine;
using static CityPopulation;

// Modular buildings and open rooms. All copies of a design share a single mesh.
public static class StreetArt
{
    const int ivory=0xffedc8, wood=0x9d5035, dark=0x3c313b, leaf=0x398750;
    static readonly int[] paint={0xe29a70,0x71bfb4,0xeebd5f,0xd77861,0xa5b7cd,0xf0d7aa,0xb18baf,0x9abb89};

    public static Mesh Block(int seed)
    {
        var m=new Pottery();
        int tint=paint[seed%8],trim=seed%2==0?0x247579:0xb63a39;
        int floors=1+seed/8;
        float top=floors*2.35f;
        m.Box(0,top/2,0,4.31f,top,4.15f,tint);
        m.Box(0,.12f,0,4.56f,.24f,4.4f,0xad8971);
        for(int i=0;i<floors;i++)
        {
            float h=i*2.35f;
            m.Box(0,h+2.32f,0,4.52f,.18f,4.42f,ivory);
            for(int side=-1;side<=1;side+=2)
            {
                for(int j=-1;j<=1;j++)
                {
                    float x=j*1.31f;
                    int glass=(seed+j+i)%3==0?0x1ffcf69:0x335464;
                    m.Box(x,h+1.27f,side*2.08f,.87f,1.18f,.08f,ivory);
                    m.Box(x,h+1.27f,side*2.13f,.71f,1,.08f,glass);
                    m.Box(x,h+1.26f,side*2.18f,.065f,1,.06f,trim);
                    m.Box(side*2.16f,h+1.28f,x,.09f,1.1f,.68f,glass);
                    m.Box(side*2.21f,h+1.91f,x,.28f,.09f,.92f,ivory);
                }
            }
            if(i==0) continue;
            m.Box(0,h+.15f,-2.28f,4.29f,.15f,.81f,ivory);
            m.Box(0,h+.56f,-2.58f,4.19f,.66f,.09f,trim);
            for(int j=0;j<3;j++) m.Box(j*.63f-.7f,h+.89f,-2.65f,.5f,.58f,.045f,paint[(j*3+seed)%8]);
        }
        m.Box(0,top+.29f,0,4.24f,.42f,4.1f,tint);
        m.Box(0,top+.52f,0,4.33f,.07f,4.16f,ivory);
        m.Pot(1,top+1,.8f,.56f,.53f,.93f,0x304659,10);
        m.Pot(1,top+1.48f,.8f,.34f,.34f,.09f,0x202e3c,10);
        m.Box(-.92f,top+.86f,.87f,1.35f,.69f,1.46f,tint);
        m.Box(-.92f,top+1.24f,.87f,1.55f,.12f,1.63f,ivory);
        m.Box(0,1,-2.21f,1.06f,1.93f,.12f,wood);
        m.Box(0,.17f,-2.42f,1.29f,.21f,.53f,ivory);
        for(int i=-4;i<=4;i++)
        {
            int stripe=i%2==0?trim:ivory;
            m.Box(.46f*i,2.09f,-2.37f,.46f,.11f,.82f,stripe);
            m.Box(.46f*i,1.98f,-2.76f,.46f,.25f,.09f,stripe);
        }
        return m.BuildMesh("Balconies");
    }

    public static Mesh Tree(int seed)
    {
        var m=new Pottery();
        m.Pot(0,1.3f,0,.22f,.13f,2.6f,wood,8);
        m.Pot(0,.095f,0,.67f,.65f,.19f,0xb58961,10);
        for(int i=0;i<5;i++)
        {
            float a=i*Mathf.PI*.4f;
            m.Oval(Mathf.Sin(a)*.71f,2.35f+i*.18f,Mathf.Cos(a)*.71f,1.87f,1.8f,1.84f,
                (i+seed)%2==0?0x78b647:leaf,0,0,8);
        }
        m.Oval(0,3.49f,0,2.24f,1.96f,2.21f,seed==0?0x69a93e:0x92c244,0,0,8);
        return m.BuildMesh("Shade tree");
    }

    public static Mesh Room(Activity act,bool walls)
    {
        var m=new Pottery();
        bool home=act==Activity.Home;
        int tint=home?0xec9e69:act==Activity.Work?0x7795ad:act==Activity.School?0x50a89a:0xe5a248;
        m.Box(0,.09f,0,5.28f,.18f,5.28f,0xb7684e);
        for(int i=-3;i<=3;i++) m.Box(0,.2f,i*.744f,5.21f,.054f,.736f,i%2==0?0xf7d3a2:0xf4c796);
        if(walls)
        {
            m.Box(0,1.28f,2.53f,5.28f,2.35f,.17f,tint);
            m.Box(0,2.46f,2.53f,5.36f,.11f,.23f,ivory);
            for(int j=-1;j<=1;j+=2)
            {
                m.Box(j*2.55f,.53f,0,.136f,.68f,5.23f,tint);
                m.Box(j*2.55f,.89f,0,.19f,.08f,5.25f,ivory);
                m.Box(j*1.33f,1.47f,2.41f,1.54f,1.55f,.11f,ivory);
                if(act==Activity.Work && j>0)
                {
                    for(int k=0;k<2;k++)
                    {
                        m.Box(1.33f,1+k*.62f,2.26f,1.6f,.077f,.33f,wood);
                        for(int i=0;i<7;i++) m.Box(.75f+.185f*i,1.28f+k*.62f,2.23f,.17f,.42f+i%3*.048f,.23f,paint[(i+3*k)%8]);
                    }
                }
                else
                {
                    bool window=act!=Activity.School;
                    m.Box(j*1.33f,1.47f,2.34f,1.36f,1.34f,.11f,window?0x598a93:0x256257);
                    for(int i=-1;i<=1;i++) m.Box(j*1.33f+(window?i*.32f:0),1.47f+(window?0:i*.29f),
                        2.27f,window?.054f:1-.17f*i,window?1.35f:.056f,.05f,ivory);
                }
            }
            m.Box(0,1.95f,2.35f,.68f,.11f,.27f,wood);
            m.Box(0,1.87f,2.35f,.48f,.12f,.21f,0x1fff0a5);
            if(act==Activity.Shopping || act==Activity.Visiting)
            {
                for(int j=-5;j<=5;j++)
                {
                    int stripe=j%2==0?ivory:0xd24044;
                    m.Box(j*.48f,2.55f,1.95f,.48f,.12f,1.24f,stripe);
                    m.Box(j*.48f,2.41f,1.36f,.48f,.23f,.08f,stripe);
                }
            }
        }
        if(home)
        {
            m.Box(0,.24f,0,4.56f,.022f,3.99f,0xbe584b);
            m.Box(0,.256f,0,4.32f,.014f,3.75f,0xf3ba61);
            m.Box(0,.265f,0,4.21f,.012f,3.63f,0xd66b4f);
        }
        return m.BuildMesh("Courtyard");
    }

    public static Mesh Furniture(Activity act)
    {
        var m=new Pottery();
        if(act==Activity.Sleeping)
        {
            m.Box(0,.14f,0,1.3f,.28f,2.18f,wood);
            m.Box(0,.37f,0,1.28f,.23f,2.16f,0x6ab6ae);
            m.Oval(0,.53f,.67f,1,.22f,.69f,ivory);
            m.Box(0,.83f,-.59f,1.21f,.59f,1.03f,0x439395);
            m.Box(0,1.12f,-.3f,1.22f,.05f,.11f,ivory);
        }
        else if(act==Activity.Home || act==Activity.Visiting)
        {
            m.Box(0,.22f,.03f,1.19f,.44f,.87f,0x236964);
            m.Box(0,.45f,0,1.14f,.15f,.79f,0x65b9a5);
            m.Box(0,.78f,.4f,1.18f,.73f,.17f,0x308d82);
            for(int j=-1;j<=1;j+=2) m.Box(j*.54f,.62f,0,.15f,.39f,.89f,0x37938b);
        }
        else
        {
            if(act!=Activity.Shopping)
            {
                m.Box(0,.25f,0,.67f,.48f,.51f,wood);
                m.Box(0,.78f,.27f,.67f,.73f,.1f,wood);
            }
            m.Box(0,.38f,-.73f,1.14f,.72f,.41f,wood);
            m.Box(0,.8f,-.73f,1.33f,.13f,.72f,0xd49350);
            if(act==Activity.Work)
            {
                m.Box(0,.89f,-.72f,.84f,.04f,.41f,dark);
                m.Box(0,1.17f,-.95f,.84f,.62f,.07f,0x294458);
                m.Box(0,1.2f,-.9f,.74f,.45f,.04f,0x18cd5df);
            }
            if(act==Activity.School)
            {
                for(int j=-1;j<=1;j+=2)
                {
                    m.Box(j*.23f,.91f,-.7f,.45f,.09f,.61f,ivory);
                    for(int k=-1;k<=1;k++) m.Box(j*.23f,.96f,-.7f+k*.12f,.29f,.014f,.021f,0x447387);
                }
            }
            if(act==Activity.Eating)
            {
                m.Pot(0,.9f,-.76f,.24f,.31f,.09f,ivory);
                m.Oval(0,.98f,-.76f,.42f,.13f,.4f,0xffba37);
                m.Pot(.44f,1,-.86f,.092f,.113f,.29f,0x338d9a);
            }
            if(act==Activity.Shopping)
            {
                m.Box(0,.92f,-.74f,1.3f,.18f,.64f,0xc8653a);
                for(int k=-2;k<=2;k++) for(int j=-1;j<=1;j+=2)
                    m.Oval(k*.243f,1.07f,-.74f+j*.14f,.235f,.25f,.25f,k<0?0xf14231:k==0?leaf:0xffb127,0,0,8);
            }
        }
        return m.BuildMesh(act.ToString());
    }
}
