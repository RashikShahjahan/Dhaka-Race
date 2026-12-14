using UnityEngine;

public partial class DhakaLife
{
    Housemate[] walkers;
    int[] walkerIds;
    float steps;

    void Walkers(float dt)
    {
        if(walkers==null)
        {
            walkers=new Housemate[16];
            walkerIds=new int[8];
            System.Array.Fill(walkerIds,-1);
            for(int i=0;i<walkers.Length;i++)
            {
                walkers[i]=new Housemate(i%8+4,clay,i>=8);
                walkers[i].root.gameObject.SetActive(false);
            }
        }
        steps+=dt;
        // Keep the same person in the same lane while they're in the area.
        for(int i=0;i<8;i++)
        {
            if(walkerIds[i]>=0 && System.Array.IndexOf(population.nearby,walkerIds[i],0,population.NearbyCount)<0)
            {
                walkerIds[i]=-1;
                walkers[i].root.gameObject.SetActive(false);
                walkers[i+8].root.gameObject.SetActive(false);
            }
        }
        for(int j=0;j<population.NearbyCount;j++)
        {
            int id=population.nearby[j];
            int i=System.Array.IndexOf(walkerIds,id,0,8);
            if(i<0)
            {
                i=System.Array.IndexOf(walkerIds,-1,0,8);
                walkerIds[i]=id;
            }
            var walker=walkers[i+8*((id^i)&1)];
            walker.root.gameObject.SetActive(true);
            var person=population.people[id];
            float scale=person.age<10?.43f:person.age>=65?.58f:.64f;
            walker.root.localScale=Vector3.one*scale;
            float dir=i%2==0?1:-1;
            float t=Mathf.Repeat(steps*.084f+.25f*(i/2)+(dir>0?.106f:0),1);
            float pos=(t-.5f)*dir;
            var point=away==null ? new Vector3(-7.12f+dir*.32f,-1.01f,pos*13.8f):
                new Vector3(pos*12.4f,.06f,-2.88f+dir*.28f);
            walker.Walk(point,away==null?(dir>0?180:0):-dir*90,steps+id%29);
        }
    }

    bool InspectWalker()
    {
        if(walkers==null) return false;
        for(int i=0;i<8;i++)
        {
            int id=walkerIds[i];
            if(id<0) continue;
            var actor=walkers[i+8*((id^i)&1)];
            if(away==null && actor.root.position.z>-2.9f) continue;
            var point=Project(actor.root.position+Vector3.up*.64f);
            var box=R(point.x-16,point.y-34,32,66);
            if(!box.Contains(pointer)) continue;
            var person=population.people[walkerIds[i]];
            Hint(point,person.Name+"  ·  "+labels[(int)person.activity]);
            if(Click(box))
            {
                watched=person.id;
                follow=true;
                heat=false;
                magnification=6;
                Open(Panel.Life);
            }
            return true;
        }
        return false;
    }
}
