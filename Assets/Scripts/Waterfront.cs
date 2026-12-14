using UnityEngine;

public class Waterfront : Pottery
{
    public Waterfront()
    {
        var rng = new System.Random(47);
        // Ripples on the Buriganga and the buildings along the opposite bank.
        Box(0,-2.12f,0,140,.14f,140,0x66aab4);
        for(int i=0;i<1300;i++)
        {
            float x=(float)rng.NextDouble()*42-21, z=(float)rng.NextDouble()*35-17;
            Box(x,-2.04f,z,rng.Next(2,17)*.085f,.012f,.046f,i%6==0?0xcbedd3:i%2==0?0x8fd2c6:0x57a7ac,-17);
        }
        int[] paint = {0xe99d76,0xffce95,0xd57a5d,0xe3b675,0x83baac};
        for(int i=-6;i<=6;i++)
        {
            float x=i*3.06f, z=11+rng.Next(4), h=rng.Next(4,9);
            Box(x,h/2-2,z,3,h,3.4f,paint[rng.Next(5)]);
            Box(x,h-2,z,3.13f,.26f,3.62f,0xffdeb2);
            Pot(x+.54f,h-1.39f,z,.52f,.52f,1.18f,0x46707a);
            for(int j=0;j<3;j++)
                for(int k=0;k<h-1;k++)
                    Box(x+(j-1)*.86f,k-1.24f,z-1.71f,.46f,.61f,.09f,(k+j)%4==0?0x1ffcf83:0x376670);
            Box(x,-1.62f,9.1f,3.07f,.92f,3,0xb38462);
            for(int j=0;j<3;j++)
            {
                float t=x+j*.7f;
                Pot(t,-.23f,8,.11f,.09f,2.1f,0x764d32);
                Oval(t,.8f,8,1.82f,2.12f,1.6f,j%2==0?0x428857:0x79a54f,0,0,8);
            }
        }
        // River launch with painted rails and a small Bangladesh flag.
        // The riverside footway carries a sample of the people active near home.
        Boat(-10.26f,0,1);
        Boat(8,4,.8f);
        Boat(-5,-8,.66f);


    }

    void Boat(float x,float z,float s)
    {
        Box(x,-1.84f,z,4.62f*s,.49f,1.39f*s,0x294c58);
        Box(x,-1.54f,z,4.46f*s,.18f,1.32f*s,0xd95036);
        for(int j=0;j<2;j++)
        {
            Box(x,-1.19f+j*.59f,z,(3.62f-j*.5f)*s,.57f,1.14f*s,0xffecbc);
            for(int k=-3;k<=3;k++)
                Box(x+k*.41f*s,-1.17f+j*.59f,z-.58f*s,.31f*s,.26f,.06f,0x326572);
            Box(x,-.9f+j*.59f,z,(3.92f-j*.5f)*s,.074f,1.33f*s,0x338888);
        }
        Pot(x,0,z,.023f,.023f,1.58f,0x3d4342);
        Box(x+.3f,.54f,z,.6f,.39f,.04f,0x00674d);
        Oval(x+.28f,.54f,z,.22f,.22f,.053f,0xee3344);
    }
}
