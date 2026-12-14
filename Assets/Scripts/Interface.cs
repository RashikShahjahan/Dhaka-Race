using System;
using UnityEngine;
using static Pottery;

public partial class DhakaLife
{
    const int ink=0x173c41, teal=0x116b65, green=0x43ab78, coral=0xe66847, cream=0xfff9e9, sand=0xefe9d6, mutedInk=0x58716a, gold=0xffc44d;
    GUIStyle bold, normal;
    Event input => Event.current;
    Vector2 pointer => input.mousePosition;
    static Rect R(float x,float y,float w,float h) => new Rect(x,y,w,h);
    void Fill(Rect r, int color, float radius=0, byte alpha=255)
    {
        if (input.type==EventType.Repaint)
            GUI.DrawTexture(r,Texture2D.whiteTexture,ScaleMode.StretchToFill,true,0,C(color,alpha),0,radius);
    }
    void Card(Rect r)
    {
        Fill(R(r.x,r.y+5,r.width,r.height),ink,23,55);
        Fill(r,cream,23);
    }
    void Label(Rect r,string text,int size=18,int color=ink,bool center=false,bool light=false)
    {
        if(input.type!=EventType.Repaint) return;
        var style=light?normal:bold;
        style.normal.textColor=C(color);
        style.alignment=center?TextAnchor.MiddleCenter:TextAnchor.MiddleLeft;
        style.fontSize=size;
        while (style.fontSize>12 && style.CalcSize(new GUIContent(text)).x>r.width+1) style.fontSize--;
        GUI.Label(r,text,style);
    }
    bool Click(Rect r)
    {
        if(input.type!=EventType.MouseDown || input.button!=0 || !r.Contains(pointer)) return false;
        input.Use();
        return true;
    }
    bool Button(Rect r,string title,bool solid=false,int size=18)
    {
        bool over=r.Contains(pointer);
        Fill(r,solid?(over?0x228d79:teal):(over?0xffdf94:sand),Mathf.Min(14,r.height*.38f));
        Label(R(r.x+7,r.y,r.width-14,r.height),title,size,solid?cream:ink,true);
        return Click(r);
    }
    void Dot(float x,float y,float d,int color) => Fill(R(x-d/2,y-d/2,d,d),color,d/2);
    void Stroke(float x,float y,float w,float h,float angle,int color)
    {
        Matrix4x4 old=GUI.matrix;
        GUI.matrix=old*Matrix4x4.TRS(new Vector3(x,y,0),Quaternion.Euler(0,0,angle),Vector3.one)
            *Matrix4x4.Translate(new Vector3(-x,-y,0));
        Fill(R(x-w/2,y-h/2,w,h),color,h/2);
        GUI.matrix=old;
    }
    readonly Texture2D[] portraits=new Texture2D[2];

    void Photograph()
    {
        // Render each housemate once, isolated from the apartment.
        var camera=new GameObject("Portrait studio").AddComponent<Camera>();
        camera.enabled=false;
        camera.clearFlags=CameraClearFlags.SolidColor;
        camera.backgroundColor=Color.clear;
        camera.orthographic=true;
        camera.orthographicSize=.222f;
        camera.cullingMask=1<<9;
        var old=RenderTexture.active;
        var frame=RenderTexture.GetTemporary(256,256,24,RenderTextureFormat.ARGB32,RenderTextureReadWrite.Default,4);
        camera.targetTexture=frame;
        Shader.SetGlobalColor("_SkyTint",Color.white);
        sun.transform.rotation=Quaternion.Euler(36,-31,0);
        sun.intensity=.49f;
        for(int i=0;i<2;i++)
        {
            var actor=actors[i];
            var model=actor.root.GetComponentInChildren<SkinnedMeshRenderer>().gameObject;
            model.layer=9;
            camera.transform.rotation=actor.root.rotation*Quaternion.Euler(4,i==0?16:-18,0);
            camera.transform.position=actor.FaceCentre-Vector3.up*.045f-camera.transform.forward*2;
            camera.Render();
            RenderTexture.active=frame;
            var portrait=portraits[i]=new Texture2D(256,256,TextureFormat.RGBA32,true);
            portrait.ReadPixels(new Rect(0,0,256,256),0,0);
            portrait.Apply(true,true);
            model.layer=0;
        }
        camera.targetTexture=null;
        RenderTexture.active=old;
        RenderTexture.ReleaseTemporary(frame);
        Destroy(camera.gameObject);
    }
    void Portrait(float x,float y,int who,bool active)
    {
        Dot(x,y,75,active?teal:sand);
        Dot(x,y,68,active?gold:0xc4ddd2);
        GUI.DrawTexture(R(x-34,y-34,68,68),portraits[who],ScaleMode.StretchToFill,true,0,Color.white,0,34);
    }
    bool cityOverlay;
    void ClosePanel()
    {
        Open(cityOverlay?Panel.Street:Panel.None);
    }
    void Open(Panel target,int spot=-1)
    {
        if(panel==Panel.Encounter && voice) voice.Stop();
        cityOverlay=(panel==Panel.Street || cityOverlay) && (target==Panel.City || target==Panel.Life);
        panel=target;
        station=spot;
        page=0;
        query="";
    }
    void Add(Plan p)
    {
        var error=home.Add(home.Active,p);
        if(error!=null) { Notify(error);return; }
        Open(Panel.None);
        Play("cup");
    }
    void OnGUI()
    {
        if (actors==null) return;
        if(bold==null)
        {
            bold=new GUIStyle {font=Resources.Load<Font>("barlow"),wordWrap=false,clipping=TextClipping.Clip};
            normal=new GUIStyle(bold){font=Resources.Load<Font>("regular")};
        }
        GUI.matrix=Matrix4x4.Scale(new Vector3(Scale,Scale,1));
        if(input.type==EventType.KeyDown)
        {
            var key=input.keyCode;
            if(key==KeyCode.Escape)
            {
                if(panel==Panel.Street) EscapeStreet();
                else if(panel==Panel.None) Open(Panel.Settings);
                else ClosePanel();
                input.Use();
            }
            else if(key==KeyCode.L && (panel==Panel.None || panel==Panel.Life))
            {
                if(panel==Panel.None) { WatchNearby(away??city.home); Open(Panel.Life); }
                else ClosePanel();
                input.Use();
            }
            else if(panel==Panel.None || panel==Panel.Life)
            {
                if(key==KeyCode.Space) speed=speed==0?1:0;
                if(key==KeyCode.Tab) home.selected=1-home.selected;
                if(key==KeyCode.F && panel==Panel.None) { angle=-17; zoom=.32f; }
                if(key==KeyCode.N)
                {
                    if(panel==Panel.Life) EnterStreet(population.people[watched].position,watched);
                    else ResumeCity();
                    input.Use();
                }
                if(key==KeyCode.M) Open(Panel.City);
                if(key==KeyCode.A) Open(Panel.Activities);
                if(key==KeyCode.Alpha1) speed=1;
                if(key==KeyCode.Alpha2) speed=3;
                if(key==KeyCode.Alpha3) speed=8;
            }
        }
        if(panel==Panel.None)
        {
            Header();
            Dashboard();
            Hover();
        }
        else if(panel==Panel.Street) StreetPanel();
        else
        {
            Fill(R(0,0,W,H),0x112b31,0,147);
            if(panel==Panel.Life) CityLifePanel();
            else if(panel==Panel.City) CityPanel();
            else if(panel==Panel.Activities) Actions();
            else if(panel==Panel.Decor) Decor();
            else if(panel==Panel.Queue) Queue();
            else if(panel==Panel.Pantry) Pantry();
            else if(panel==Panel.Encounter) Encounter();
            else if(panel==Panel.People) People();
            else Settings();
        }
        if(Time.unscaledTime<toastTime)
        {
            Fill(R(W/2-212,95,424,41),ink,17);
            Label(R(W/2-203,95,406,41),toast,17,cream,true);
        }
    }

    void Header()
    {
        Card(R(24,21,292,66));
        Dot(59,54,46,teal);
        Stroke(53,49,19,5,-39,cream);
        Stroke(65,49,19,5,39,cream);
        Fill(R(49,51,20,13),cream,2);
        Fill(R(56,56,6,9),teal,2);
        Label(R(94,26,198,29),away?.name??"Sadarghat",23);
        Label(R(94,53,199,23),away==null?city.street+"  ·  Dhaka":away.Pastime+"  ·  Dhaka",15,mutedInk,false,true);
        float x=W/2-185;
        Card(R(x,21,370,66));
        int hr=home.clock/60%24;
        bool night=hr<6 || hr>=19;
        if(!night)
            for(int i=0;i<4;i++) Stroke(x+35,54,40,3,45*i,0xf59e32);
        Dot(x+35,54,31,cream);
        Dot(x+35,54,24,night?0x536bad:gold);
        if(night) Dot(x+41,50,20,cream);
        string day=new[]{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"}[home.clock/1440%7];
        Label(R(x+65,25,109,26),day+"   ·   Day "+(1+home.clock/1440),15,mutedInk);
        Label(R(x+65,47,112,32),$"{(hr+11)%12+1}:{home.clock%60:00} {(hr<12?"AM":"PM")}",22);
        for(int i=0;i<4;i++)
        {
            int rate=new[]{0,1,3,8}[i];
            var rect=R(x+180+i*45,34,41,40);
            if(Button(rect,rate==0?"II":rate+"x",speed==rate,18)) speed=rate;
        }
        Card(R(W-358,21,334,66));
        Dot(W-325,54,33,gold);
        Label(R(W-342,37,34,34),"Tk",16,ink,true);
        Label(R(W-301,33,89,41),home.funds.ToString("N0"),22);
        if(Button(R(W-217,33,116,42),"City map",true)) Open(Panel.City);
        if(Button(R(W-93,33,56,42),"Menu",false,15)) Open(Panel.Settings);
    }

    void Dashboard()
    {
        var r=home.Active;
        float x=W/2-629,y=H-148;
        Card(R(x,y,1258,126));
        for(int i=0;i<2;i++)
        {
            float u=x+55+83*i;
            Portrait(u,y+54,i,i==home.selected);
            Label(R(u-39,y+91,78,23),home.people[i].name,16,i==home.selected?teal:mutedInk,true);
            if(Click(R(u-39,y+12,78,102)))
            {
                if(home.selected==i) zoom=.235f;
                home.selected=i;
            }
        }
        Label(R(x+201,y+16,125,31),r.Mood,23,teal);
        Label(R(x+201,y+53,134,22),"Design   Lv "+r.Level,16,ink);
        Label(R(x+201,y+78,134,22),"Cooking   Lv "+(1+r.cooking/3),16,ink);
        Fill(R(x+339,y+21,2,84),sand);
        Meter(0,"Food",r.food,0xe68a3f);
        Meter(1,"Energy",r.energy,green);
        Meter(2,"Hygiene",r.clean,0x5caaca);
        Meter(3,"Social",r.social,0xe36c7e);
        Meter(4,"Fun",r.joy,0x9272cb);
        void Meter(int index,string title,float value,int color)
        {
            float u=x+365+index*93;
            Label(R(u,y+20,83,25),title,17,mutedInk);
            Label(R(u,y+47,81,26),Mathf.RoundToInt(value).ToString(),23,value<=25?coral:ink);
            Fill(R(u,y+83,78,11),sand,6);
            Fill(R(u,y+83,.78f*value,11),value<25?coral:color,6);
        }
        Fill(R(x+831,y+21,2,84),sand);
        var current=home.Joining(r)?home.Other.Current:r.Current;
        Label(R(x+856,y+14,205,26),current==null?"FREE TIME":home.Waiting(r)?"WAITING":current.automatic?"AUTONOMOUS":"IN PROGRESS",14,mutedInk);
        Label(R(x+856,y+40,206,28),current?.title??"At home",20);
        if(current!=null)
        {
            Fill(R(x+856,y+74,198,7),sand,4);
            Fill(R(x+856,y+74,198f*current.elapsed/current.duration,7),green,4);
            Label(R(x+856,y+85,206,24),(current.duration-current.elapsed)+" min left",15,mutedInk);
        }
        else Label(R(x+856,y+71,213,30),home.Friendship+"  ·  "+home.bond+"/100",16,teal);
        if(Button(R(x+1081,y+16,159,46),"+  Activities",true,20)) Open(Panel.Activities);
        if(Button(R(x+1081,y+70,78,39),"Plans "+r.queue.Count,false,16)) Open(Panel.Queue);
        if(Button(R(x+1166,y+70,74,39),"Decor",false,16)) Open(Panel.Decor);
        Fill(R(x,y-46,340,36),ink,15,222);
        Label(R(x+13,y-46,314,36),home.news,16,cream,true);
        if(Button(R(x+352,y-46,210,36),"City life   ·   "+population.InArea+" nearby",true,16))
        {
            WatchNearby(away??city.home);
            Open(Panel.Life);
        }
        if(Button(R(x+570,y-46,148,36),"Explore 3D   ·   N",true,16)) ResumeCity();
        if(Button(R(x+1110,y-46,45,36),"-")) zoom=Mathf.Min(1.36f,zoom*1.22f);
        if(Button(R(x+1161,y-46,47,36),"Fit",false,15)) { angle=-28; zoom=1; }
        if(Button(R(x+1214,y-46,44,36),"+")) zoom=Mathf.Max(.115f,zoom/1.22f);
    }

    Vector2 Project(Vector3 point)
    {
        Vector3 pos=view.WorldToScreenPoint(point);
        return new Vector2(pos.x,Screen.height-pos.y)/Scale;
    }
    void Hover()
    {
        if(panel!=Panel.None) return;
        bool hud=pointer.y>H-151 || pointer.y<88;
        if(input.type==EventType.ScrollWheel) zoom=Mathf.Clamp(zoom*Mathf.Exp(.075f*input.delta.y),.115f,1.36f);
        if(input.type==EventType.MouseDrag && input.button==1) angle=Mathf.Clamp(angle+input.delta.x*.4f,-79,29);
        for(int i=0;i<2;i++)
        {
            if(!actors[i].root.gameObject.activeSelf) continue;
            Vector2 p=Project(actors[i].Head);
            if(i==home.selected)
            {
                float y=Mathf.Max(103,p.y-8+Mathf.Sin(Time.time*3)*3);
                Stroke(p.x-5,y,17,7,38,cream);
                Stroke(p.x+5,y,17,7,-38,cream);
                Stroke(p.x-5,y-3,16,6,38,teal);
                Stroke(p.x+5,y-3,16,6,-38,teal);
            }
            float radius=13/zoom+10;
            var actorRect=R(p.x-radius,p.y,2*radius,123/zoom);
            if(!hud && actorRect.Contains(pointer))
            {
                var person=home.people[i];
                Hint(p,person.name+"  ·  "+(person.Current?.title??person.Mood));
                if(Click(actorRect)) { if(i==home.selected) Open(Panel.Activities); else home.selected=i; }
                return;
            }
        }
        if(hud || InspectWalker() || away!=null) return;
        int near=-1;
        float best=60/zoom;
        for(int i=0;i<8;i++)
        {
            float d=Vector2.Distance(pointer,Project(Flat.Objects[i]));
            if(d<best) { near=i;best=d; }
        }
        if(near>=0)
        {
            Hint(Project(Flat.Objects[near]),Flat.Names[near]);
            if(Click(R(0,0,W,H))) Open(near==6?Panel.City:Panel.Activities,near);
        }
    }
    void Hint(Vector2 p,string text)
    {
        float x=Mathf.Clamp(p.x,100,W-100),y=Mathf.Clamp(p.y-51,94,H-198);
        Fill(R(x-92,y,184,35),ink,15);
        Label(R(x-84,y,168,35),text,16,cream,true);
    }
}
