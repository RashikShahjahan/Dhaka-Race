using UnityEngine;
using static UnityEngine.Mathf;

public sealed partial class Figure
{
    // The face and its features sample the same curved surface. Z is negative
    // in front. Compact falloffs shape the sockets, cheekbones and nose.
    static float Bell(float x,float y) => Exp(-x*x-y*y);
    float Relief(float x,float y)
    {
        x=Abs(x);
        return 6*Bell((x-38)/29,(y-1594)/16)-6*Bell((x-45)/30,(y-1566)/18)
            -6*Bell((x-35)/34,(y-1615)/11)-11*Bell(x/11,(y-1581)/32)
            -21*Bell(x/13,(y-1558)/11)-7*Bell((x-12)/7,(y-1554)/6)
            -5*Bell(x/24,(y-1529)/13)-5*Bell(x/19,(y-1496)/12);
    }
    void Face()
    {
        Part(Head,Skin);
        Ring[] shape={new(1476,5,6,-69),new(1481,24,25,-57),new(1494,44,48,-39),
            new(1516,woman?61:69,70,-20),new(1543,77,89,-3),new(1570,89,101,7),
            new(1600,91,106,12),new(1633,92,106,13),new(1666,86,98,18),
            new(1696,62,74,22),new(1714,31,37,23),new(1719,1,1,23)};
        Ring Section(float y)
        {
            int k=1;
            while(k<shape.Length-1 && y>shape[k].y) k++;
            var a=shape[k-1]; var b=shape[k];
            float f=InverseLerp(a.y,b.y,y);
            return new Ring(y,Lerp(a.w,b.w,f),Lerp(a.d,b.d,f),Lerp(a.z,b.z,f));
        }
        float Front(float x,float y)
        {
            var r=Section(y);
            float f=Sqrt(Max(0,1-x*x/(r.w*r.w)));
            return r.z-r.d*Pow(f,.78f)+Relief(x,y)*f;
        }
        Patch(80,68,(u,t)=>{
            float y=1476+t*243,a=u*PI*2;
            var r=Section(y);
            float x=r.w*Sin(a);
            float z=Cos(a)<0?Front(x,y):r.z+r.d*Cos(a);
            float blush=Bell((Abs(x)-48)/23,(y-1562)/17);
            Color c=Color.Lerp(Pottery.C(skin),Pottery.C(0xc3403e),blush*(woman?.38f:.17f));
            if(!woman && style%4==1)
            {
                float beard=Clamp01((1506+Abs(x)*.78f-y)/11)*Clamp01((Abs(y-1529)+Abs(x)*.43f-12)/9);
                c=Color.Lerp(c,Pottery.C(hair),.76f*beard);
            }
            Color32 b=c;
            Point(new(x,y,z),(b.r<<16)|(b.g<<8)|b.b,1-.13f*Bell((Abs(x)-38)/29,(y-1598)/14));
        });
        for(int side=-1;side<=1;side+=2)
        {
            int s=side;
            Part(Head,Skin);
            Egg(skin,88*s,1571,3,14,29,14,-s*12);
            Egg(0x934132,95*s,1573,-5,6,15,6,-s*12);
            Egg(0x662b29,10*s,1552,Front(10,1552),4,1.9f,3);
            if(woman)
            {
                Part(Head,Metal);
                Egg(gold,91*s,1551,-8,7,7,6);
                Egg(gold,92*s,1536,-8,2,12,2);
                Egg(gold,92*s,1522,-8,10,13,9);
                Egg(cream,92*s,1510,-8,4,5,4);
            }
            Part(Head,255);
            Patch(20,3,(u,t)=>{
                float x=13+56*u,y=1613+8*Sin(u*PI)-2*u+(t-.5f)*(woman?7:10)*(1-u*u);
                Point(new(s*x,y,Front(x,y)-2),hair);
            },false,s>0);
            Part(Eyes,255);
            // Almond-shaped lid and lash line with a dark limbal ring.
            float EyeZ(float x,float y)=> Front(x,y)-2-8*Bell((x-38)/20,(y-1592)/13);
            for(int k=0;k<2;k++)
            {
                Patch(24,8,(u,t)=>{
                    float x=16+u*(k==0?43:46);
                    float mid=1590+4*u;
                    float arc=Pow(Max(0,Sin(PI*u)),.8f)*(woman?1:.86f);
                    float y=k==0?mid+Lerp(-7,9,t)*arc:mid+arc*(7+4*t)+2*u*u;
                    Point(new(s*x,y,EyeZ(x,y)-k),k==0?0xf5ddcb:ink,.91f+.09f*Sin(t*PI));
                },false,s>0);
            }
            for(int k=0;k<4;k++)
            {
                float radius=k==0?9:k==1?7.4f:k==2?5.2f:2.4f;
                Patch(24,4,(u,t)=>{
                    float x=38+Cos(u*2*PI)*radius*t+(k==3?-s*3:0);
                    float y=1593+Sin(u*2*PI)*radius*t+(k==3?3:0);
                    Point(new(s*x,y,EyeZ(x,y)-1-k*.5f),k==0?ink:k==1?0x754027:k==2?0x160f1a:0xffffff);
                },true,s<0);
            }
        }
        Part(Head,Skin);
        for(int j=0;j<3;j++)
            Patch(28,5,(u,t)=>{
                float f=2*u-1,x=f*26,arc=1-f*f;
                float y=1526+6*f*f;
                if(j==0) y+=t*arc*(5+2*Sin(Abs(f)*8));
                if(j==1) y-=t*arc*6;
                if(j==2) y+=arc*(2*t-1);
                Point(new(x,y,Front(x,y)-1-(j==2?5:3+1.6f*Sin(PI*t))*arc),
                    j==2?0x571e26:woman?j==0?0x932038:0xda4656:j==0?0x873530:0xb65249);
            },false,j!=1);
        if(woman && !casual) Egg(0xb20d35,0,1624,-96,5,6,3);
    }

    void Hairdo()
    {
        Part(Head,Hair);
        int highlight=style>=14?0x89776a:0x452b31;
        Patch(48,20,(u,t)=>{
            float a=2*PI*u,x=Sin(a),z=Cos(a);
            float line=Clamp01(.5f-z*.7f);
            float b=Lerp(-1.26f+.34f*line+.22f*line*line+1.16f*Pow(line,6)-.05f*Cos(5*a),PI*.5f,t);
            if(!woman) b=Lerp(-.81f+1.3f*Pow(line,3),PI*.5f,t);
            float r=(woman?1:.96f)+.014f*Sin(21*a+t*5);
            Point(new(102*x*Cos(b)*r,1601+134*Sin(b),17+121*z*Cos(b)*r),hair,.85f+.25f*t);
        });
        for(int s=-1;s<=1;s+=2)
        {
            for(int i=0;i<5;i++)
            {
                float y=i*10;
                Sweep(i==2?highlight:hair,13,new(-20,1653+y,-90+y*.45f),
                    new(s*48,1675+y,-109+y*.6f),new(s*110,1640+y,-57),new(s*91,(woman?1572:1602)+y,21),.12f);
            }
            if(woman) Sweep(hair,6,new(s*82,1630,-46),new(s*100,1590,-43),new(s*71,1564,-47),new(s*87,1537,-24),.05f);
        }
        if(woman)
        {
            if(style%4==0 || style==10)
            {
                Egg(hair,0,1701,108,79,73,77,0,24);
                for(int j=0;j<6;j++) Egg(j==2?highlight:hair,0,1666+j*14,114,82,24,73,15,16);
                Part(Head,Metal);
                for(int j=-5;j<=5;j++)
                {
                    float a=j*.29f;
                    Egg(j%2==0?cream:gold,84*Sin(a),1658-22*Cos(a),100+67*Cos(a),10,10,10);
                }
            }
            else
            {
                Egg(hair,0,1518,85,108,183,64,0,24);
                for(int j=-3;j<=3;j++)
                    Sweep(j%3==0?highlight:hair,22,new(21*j,1640,99),new(31*j,1520,174),
                        new(26*j-28,1450,95),new(30*j,1330+Abs(j)*13,139),.1f);
            }
        }
        else
        {
            if(style%4==3)
            {
                for(int j=-3;j<=3;j++)
                    Egg(hair,j*22,1696-j*j*2,-39,31,49,60,-j*9,16);
                return;
            }
            for(int j=0;j<7;j++)
                Sweep(j==3?highlight:hair,19,new(-81,1654,-40+j*9),new(-68,1760,-140+j*15),
                    new(62,1716,-118+j*11),new(88,1636,-26+j*10),.15f);
        }
    }
}
