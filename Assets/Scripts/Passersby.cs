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
            walkers=new Housemate[8];
            walkerIds=new int[8];
            System.Array.Fill(walkerIds,-1);
        }
        steps+=dt;
        // Keep the same person in the same lane while they're in the area.
        for(int i=0;i<8;i++)
        {
            if(walkerIds[i]>=0 && System.Array.IndexOf(population.nearby,walkerIds[i],0,population.NearbyCount)<0)
            {
                walkerIds[i]=-1;
                walkers[i].root.gameObject.SetActive(false);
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
                int style=Housemate.Design(id,population.people[id].age);
                if(walkers[i]!=null) Destroy(walkers[i].root.gameObject);
                walkers[i]=new Housemate(style,clay);
                walkers[i].SizeFor(id,population.people[id].age);
            }
            var walker=walkers[i];
            walker.root.gameObject.SetActive(true);
            float dir=i%2==0?1:-1;
            float t=Mathf.Repeat(steps*.084f+.25f*(i/2)+(dir>0?.106f:0),1);
            float pos=(t-.5f)*dir;
            var point=away==null ? new Vector3(-7.12f+dir*.32f,-1.01f,pos*13.8f):
                new Vector3(pos*12.4f,.06f,-.68f+dir*.28f);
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
            var actor=walkers[i];
            if(away==null && actor.root.position.z>-2.9f) continue;
            var point=Project(actor.root.position+Vector3.up*.85f);
            var box=R(point.x-16/zoom,point.y-52/zoom,32/zoom,110/zoom);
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
