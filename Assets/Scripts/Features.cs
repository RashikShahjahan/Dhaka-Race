using UnityEngine;
using static UnityEngine.Mathf;

public sealed partial class Figure
{
    // Sculpt the face and sample the same surface for the eyes and lips.
    static float Bell(float x,float y) => Exp(-x*x-y*y);
    float Relief(float x,float y)
    {
        x=Abs(x);
        return 4*Bell((x-39)/30,(y-1594)/18)-7*Bell((x-45)/32,(y-1564)/22)
            -4*Bell((x-37)/32,(y-1615)/13)-9*Bell(x/13,(y-1581)/34)
            -(woman?14:18)*Bell(x/13,(y-1559)/11)-5*Bell((x-12)/8,(y-1556)/7)
            -6*Bell(x/30,(y-1531)/16)-4*Bell(x/24,(y-1504)/13)
            +2*Bell((x-29)/6,(y-1536)/6);
    }
    void Face()
    {
        Part(Head,Skin);
        float jaw=style<4?1:.81f+.1f*(style%5);
        Ring[] shape={new(1476,2,3,-60),new(1480,23,24,-51),new(1491,43,47,-36),
            new(1509,(woman?62:70)*jaw,69,-18),new(1533,(woman?78:83)*Lerp(1,jaw,.55f),86,-4),new(1556,90,99,6),
            new(1583,95,106,12),new(1612,96,108,14),new(1636,94,105,15),
            new(1666,86,98,18),new(1696,62,74,22),new(1714,31,37,23),new(1719,1,1,23)};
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
            return r.z-r.d*Pow(f,.76f)+Relief(x,y)*f;
        }
        Patch(88,72,(u,t)=>{
            float y=1476+t*243,a=u*PI*2;
            var r=Section(y);
            float x=r.w*Sin(a);
            float z=Cos(a)<0?Front(x,y):r.z+r.d*Cos(a);
            float blush=Bell((Abs(x)-52)/27,(y-1564)/20);
            Color c=Color.Lerp(Pottery.C(skin),Pottery.C(0xde5347),blush*(woman?.32f:.17f));
            if(beard)
            {
                float line=1505+.78f*Abs(x)+28*Pow(Abs(x)/95,6);
                float stubble=InverseLerp(line+6,line-3,y)*InverseLerp(12,21,Abs(y-1530)+Abs(x)*.38f);
                float moustache=Bell(x/27,(y-1541+Abs(x)*.13f)/5);
                c=Color.Lerp(c,Pottery.C(hair),.85f*Max(stubble,moustache));
            }
            Color32 b=c;
            Point(new(x,y,z),(b.r<<16)|(b.g<<8)|b.b,1-.12f*Bell((Abs(x)-38)/29,(y-1601)/13));
        });
        for(int side=-1;side<=1;side+=2)
        {
            int s=side;
            Part(Head,Skin);
            if(!scarf) Egg(skin,92*s,1571,3,14,26,14,-s*12);
            if(!scarf) Egg(0x9b4c3c,98*s,1573,-5,6,14,6,-s*12);
            Egg(0x763730,9*s,1553,Front(9,1553),3,1.3f,2);
            if(woman && !casual && !scarf)
            {
                Part(Head,Metal);
                Egg(gold,96*s,1552,-10,6,6,5);
                Egg(gold,96*s,1541,-10,2,9,2);
                Loft(gold,96*s,0,new(1520,11,10,-10),new(1524,12,11,-10),new(1533,6,6,-10),new(1536,1,1,-10));
                for(int j=-1;j<=1;j++) Egg(cream,96*s+j*7,1517+Abs(j)*2,-15,3,4,3);
            }
            Part(Head,255);
            Patch(20,3,(u,t)=>{
                float x=15+55*u,y=1616+(style<4?6:3+style%7)*Sin(u*PI)-3*u+(t-.5f)*(woman?6:9)*(1-u*u);
                Point(new(s*x,y,Front(x,y)-2),hair);
            },false,s>0);
            Part(Eyes,255);
            float EyeZ(float x,float y)=>Front(x,y)-2-8*Bell((x-39)/23,(y-1592)/16);
            float Lid(float u,float t)
            {
                float arc=Pow(Max(0,Sin(PI*u)),.78f)*(woman?1:.9f);
                return 1590+3*u+Lerp(-9,12,t)*arc;
            }
            Patch(28,8,(u,t)=>{
                float x=15+48*u,y=Lid(u,t);
                Point(new(s*x,y,EyeZ(x,y)),0xfff2e5,.8f+.2f*Sin(t*PI));
            },false,s>0);
            // Clip the iris to the lids. A warm lower crescent and a single
            // catchlight stay readable even in the small household portraits.
            float radius=woman?11.6f:10.5f;
            for(int k=0;k<4;k++)
            {
                float r=k==0?radius:k==1?radius-1.9f:k==2?6.9f:2.65f;
                Patch(28,5,(u,t)=>{
                    float x=38+Cos(u*2*PI)*r*t+(k==3?-s*3.5f:0);
                    float f=(x-15)/48;
                    float y=Clamp(1593+Sin(u*2*PI)*r*t+(k==3?4:0),Lid(f,0),Lid(f,1));
                    Point(new(s*x,y,EyeZ(x,y)-.7f-k*.55f),k==0?ink:k==1?0xa75c2c:k==2?0x1d1019:0xffffff,
                        k==1?Lerp(1,.22f,InverseLerp(1584,1597,y)):1);
                },true,s<0);
            }
            Patch(32,3,(u,t)=>{
                float x=15+53*u,f=Min(1,(x-15)/48);
                float y=Lid(f,1)+Max(0,u-.88f)*40+(t-.28f)*(woman?4.6f:3.2f)*Sin(PI*u);
                Point(new(s*x,y,EyeZ(x,y)-3),ink);
            },false,s>0);
        }
        Part(Head,Skin);
        for(int j=0;j<3;j++)
            Patch(32,5,(u,t)=>{
                float f=2*u-1,x=f*29,arc=1-f*f;
                float y=1529+(style<4?6:2+style%6)*f*f+f;
                if(j==0) y+=t*arc*(4+1.5f*Sin(Abs(f)*8));
                if(j==1) y-=t*arc*6;
                if(j==2) y+=arc*(2.6f*t-1.3f);
                Point(new(x,y,Front(x,y)-1-(j==2?5:3+1.6f*Sin(PI*t))*arc),
                    j==2?0x571e26:woman?j==0?0x992f40:0xe46060:j==0?0x903c32:0xbe6150);
            },false,j!=1);
        if(woman && !casual && !scarf) Egg(0xb20d35,0,1626,Front(0,1626)-1,4.4f,5,3);
    }

    void Hairdo()
    {
        Part(Head,Hair);
        // A swept, ridged cap. The part curves back across the crown and
        // the hairline dips at the temple before wrapping behind the ears.
        float part=style%4<2?-.28f:.22f;
        Patch(96,36,(u,t)=>{
            float a=2*PI*u-PI;
            float side=Abs(a),front=1-SmoothStep(0,1,InverseLerp(.62f,1.57f,side));
            float line=Lerp(woman?-1.12f:-.76f,.08f,InverseLerp(2.52f,1.43f,side));
            float fringe=woman?.54f+.05f*Cos(5*a):.48f+.12f*Sin(4*a);
            line=Lerp(line,fringe,front)-.12f*Bell((a-part)/.15f,0);
            float b=Lerp(line,PI*.5f,t);
            float strand=a-part+.45f*Sin(PI*t)*Sin(a-part);
            float wave=Cos(strand*15+t*3)+.35f*Cos(strand*31);
            float lift=front*Sin(PI*(.16f+.84f*t))*(woman?9:20);
            float shell=1+.018f*wave-.035f*Bell(strand/.1f,0)+.035f*Sin(PI*t);
            float r=Cos(b)*shell;
            Point(new(-105*Sin(a)*r,1600+(138+lift)*Sin(b)+wave*Cos(b)*1.4f,
                15-(126+lift)*Cos(a)*r),hair,.91f+.17f*t+.08f*wave);
        });
        if(woman)
        {
            for(int s=-1;s<=1;s+=2)
                Sweep(hair,5,new(s*81,1643,-54),new(s*109,1595,-49),new(s*71,1564,-47),new(s*89,1537,-24),.05f);
            if(style%4==0 || style==10)
            {
                Patch(52,26,(u,t)=>{
                    float a=2*PI*u,b=PI*(t-.5f);
                    float r=Cos(b)*(1+.067f*Cos(10*a+5*b));
                    Point(new(80*Sin(a)*r,1698+74*Sin(b),119+77*Cos(a)*r),hair,1.15f+.24f*Cos(10*a+5*b));
                });
                Part(Head,Metal);
                for(int j=-6;j<=6;j++)
                {
                    float a=j*.24f;
                    float x=82*Sin(a),y=1660-19*Cos(a),z=116+72*Cos(a);
                    if(style==0 || style==12)
                    {
                        for(int i=0;i<5;i++)
                        {
                            float p=i*2*PI/5;
                            Egg(cream,x+7*Sin(p),y+7*Cos(p),z,5,5,5,0,8);
                        }
                        Egg(gold,x,y,z+4,5,5,5,0,8);
                    }
                    else Egg(j%2==0?cream:gold,x,y,z,9,9,9);
                }
            }
            else
            {
                Egg(hair,0,1517,87,105,172,59,0,24);
                for(int j=-3;j<=3;j++)
                    Sweep(hair,22,new(21*j,1640,99),new(31*j,1520,174),
                        new(26*j-28,1450,95),new(30*j,1330+Abs(j)*13,139),.1f);
            }
        }
        else
        {
            for(int j=0;j<3;j++)
                Sweep(hair,12+j*2,new(-72,1647+j*7,-58),new(-37,1625+j*12,-119),
                    new(36,1717+j*10,-104),new(83,1651,-32+j*16),.05f);
        }
    }
}
