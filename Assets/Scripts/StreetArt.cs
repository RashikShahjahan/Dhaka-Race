using UnityEngine;
using static CityPopulation;

// Modular buildings and open rooms. All copies of a design share a single mesh.
public static class StreetArt
{
    const int ivory=0xffedc8, wood=0x9d5035, dark=0x3c313b, leaf=0x398750;
    static readonly int[] paint={0xe29a70,0x71bfb4,0xeebd5f,0xd77861,0xa5b7cd,0xf0d7aa,0xb18baf,0x9abb89};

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
                    for(int i=-1;i<=1;i++)
                    {
                        if(window) m.Box(j*1.33f+i*.32f,1.47f,2.27f,.054f,1.35f,.05f,ivory);
                        else m.Sign(j*1.33f,1.47f-i*.37f,2.28f,1.26f,.36f,(j<0?1:4)+i,i<0?0xffdc73:ivory);
                    }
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
            m.Soft(0,.684f,-.59f,1.26f,.426f,1.03f,0x439395,.35f);
            m.Box(0,.901f,-.3f,1.22f,.03f,.11f,ivory);
        }
        else if(act==Activity.Home || act==Activity.Visiting)
        {
            m.Box(0,.22f,.03f,1.19f,.44f,.87f,0x236964);
            m.Soft(0,.45f,0,1.14f,.15f,.79f,0x65b9a5,.32f);
            m.Soft(0,.78f,.4f,1.18f,.73f,.17f,0x308d82,.32f);
            for(int j=-1;j<=1;j+=2) m.Box(j*.54f,.62f,0,.15f,.39f,.89f,0x37938b);
        }
        else
        {
            if(act!=Activity.Shopping)
            {
                for(int j=-1;j<=1;j+=2) for(int k=-1;k<=1;k+=2)
                {
                    m.Pot(j*.211f,.21f,k*.198f,.021f,.027f,.42f,dark,8);
                    m.Pot(j*.435f,.36f,-.619f+k*.217f,.026f,.03f,.72f,dark,8);
                    if(k>0) m.Pot(j*.211f,.685f,.21f,.019f,.021f,.545f,dark,8);
                }
                m.Box(0,.448f,0,.52f,.079f,.49f,wood);
                m.Box(0,.883f,.22f,.51f,.203f,.058f,wood);
            }
            else m.Box(0,.38f,-.73f,1.14f,.72f,.41f,wood);
            m.Box(0,.741f,-.623f,1.045f,.061f,.602f,0x2c58855);
            if(act==Activity.Work)
            {
                m.Model("laptop",0,.772f,-.673f,.521f,.365f,.38f,180);
            }
            if(act==Activity.School)
            {
                for(int j=-1;j<=1;j+=2)
                {
                    m.Box(j*.124f,.796f,-.593f,.237f,.042f,.35f,ivory);
                    for(int k=-3;k<=3;k++) m.Box(j*.124f,.82f,-.593f+k*.038f,.154f,.003f,.006f,0x447387);
                }
                m.Box(.321f,.782f,-.596f,.015f,.015f,.196f,0xe3482e,-10);
            }
            if(act==Activity.Eating)
            {
                m.Model("plate",0,.772f,-.56f,.342f,.041f,.342f);
                m.Model("bread",0,.804f,-.56f,.205f,.043f,.213f,12);
                m.Model("egg-cooked",0,.846f,-.56f,.157f,.045f,.144f);
                m.Model("cup-tea",.311f,.772f,-.65f,.19f,.134f,.185f);
            }
            if(act==Activity.Shopping)
            {
                m.Box(0,.831f,-.74f,1.3f,.13f,.64f,0xc8653a);
                string[] fruit={"pineapple","apple","cabbage","pumpkin","eggplant"};
                for(int k=0;k<5;k++) for(int j=-1;j<=1;j+=2)
                    m.Model(fruit[k],(k-2)*.243f,.896f,-.74f+j*.14f,.209f,k==0?.361f:.209f,.214f,k*33);
            }
        }
        return m.BuildMesh(act.ToString());
    }
}
