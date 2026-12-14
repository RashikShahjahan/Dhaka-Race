using System;
using System.IO;
using System.Collections;
using UnityEngine;
using UnityEngine.Rendering;

public partial class DhakaLife : MonoBehaviour
{
    Household home;
    Dhaka city;
    Camera view;
    Light sun;
    Lens lens;
    readonly Vector4[] soles=new Vector4[4];
    Material clay;
    GameObject flat;
    Housemate[] actors;
    float chatTime;
    Outing outing;
    Dhaka.Place away;
    Texture2D map;
    AudioSource speaker;
    // Both clocks share pause, but their speed scales are different.
    bool paused;
    int homeRate=1, streetRate=1;
    int speed {
        get => paused?0:homeRate;
        set { paused=value==0; if(!paused) homeRate=value; }
    }
    int streetSpeed {
        get => paused?0:streetRate;
        set { paused=value==0; if(!paused) streetRate=value; }
    }
    float fraction, zoom=.32f, angle=-17, toastTime, nextSave;
    bool preview, muted;
    string toast;
    string SaveFile => Path.Combine(Application.persistentDataPath,"household.json");
    enum Panel { None, Activities, City, Decor, Queue, Settings, Pantry, Encounter, People, Life, Street }
    Panel panel;
    int station=-1, page, destination=159;
    string query="";
    float Scale => Mathf.Min(Screen.height / 840f, Screen.width / 1320f);
    float W => Screen.width/Scale;
    float H => Screen.height/Scale;

    void Start()
    {
        preview = Array.IndexOf(Environment.GetCommandLineArgs(),"-lifePreview") >= 0;
        home = new Household();
        if(!preview && File.Exists(SaveFile))
        {
            try {
                var loaded = JsonUtility.FromJson<Household>(File.ReadAllText(SaveFile));
                if (loaded.people.Length != 2 || loaded.selected < 0 || loaded.selected > 1) throw new InvalidDataException();
                home = loaded;
            } catch (Exception e) {
                Debug.LogWarning(e);
                File.Copy(SaveFile,SaveFile+".backup",true);
                Notify("Could not read save. A backup was kept.");
            }
        }
        city = new Dhaka();
        home.RestoreEncounters(city);
        map = city.DrawMap();
        population=new CityPopulation(city);
        transit=new Transit(city,home,population);
        Application.targetFrameRate=60;
        QualitySettings.vSyncCount=preview?0:1;
        QualitySettings.antiAliasing=4;
        QualitySettings.shadows=ShadowQuality.All;
        QualitySettings.shadowResolution=ShadowResolution.VeryHigh;
        QualitySettings.shadowCascades=2;
        QualitySettings.shadowDistance=46;
        view = new GameObject("Life camera").AddComponent<Camera>();
        view.orthographic=true;
        view.farClipPlane=320;
        lens=view.gameObject.AddComponent<Lens>();
        view.clearFlags=CameraClearFlags.SolidColor;
        view.backgroundColor=Pottery.C(0x8bc7ca);
        view.gameObject.AddComponent<AudioListener>();
        speaker=gameObject.AddComponent<AudioSource>();
        voice=gameObject.AddComponent<AudioSource>();
        music=gameObject.AddComponent<AudioSource>();
        music.clip=Resources.Load<AudioClip>("music");
        music.loop=true;
        music.volume=.23f;
        sun = new GameObject("Sun").AddComponent<Light>();
        sun.type=LightType.Directional;
        sun.color=new Color(1,.9f,.74f);
        sun.shadows=LightShadows.Soft;
        sun.shadowStrength=.92f;
        sun.shadowBias=.04f;
        sun.shadowNormalBias=.19f;
        Shader.SetGlobalTexture("_Lettering",Resources.Load<Texture2D>("Lettering"));
        clay=new Material(Resources.Load<Shader>("Terracotta"));
        new Waterfront().Bake("Buriganga",transform,clay);
        Furnish();
        actors = new[]{new Housemate(0,clay),new Housemate(1,clay)};
        Photograph();
        outing=new Outing(clay);
        nextSave=Time.unscaledTime+45;
        if (preview) { Application.runInBackground=true; StartCoroutine(Preview()); }
        else if(Array.IndexOf(Environment.GetCommandLineArgs(),"-home")<0)
        {
            population.Advance(home.clock,city.home);
            ResumeCity();
        }
    }

    void Furnish()
    {
        if(flat)
        {
            Destroy(flat.GetComponent<MeshFilter>().sharedMesh);
            Destroy(flat);
        }
        flat = new Flat(home).Bake("Sadarghat flat",transform,clay);
    }
    void Notify(string text) { toast=text; toastTime=Time.unscaledTime+3; }
    void Play(string clip)
    {
        if (!muted && !preview) speaker.PlayOneShot(Resources.Load<AudioClip>(clip),.42f);
    }
    void Save()
    {
        if(preview || home==null) return;
        try {
            File.WriteAllText(SaveFile+".tmp",JsonUtility.ToJson(home,true));
            if(File.Exists(SaveFile)) File.Replace(SaveFile+".tmp",SaveFile,null);
            else File.Move(SaveFile+".tmp",SaveFile);
        } catch(Exception e) { Debug.LogWarning(e); Notify("Could not write the save file"); }
    }
    void OnApplicationQuit() => Save();
    void OnApplicationPause(bool paused) { if(paused) Save(); }

    void AdvanceClock(float seconds)
    {
        if(panel!=Panel.None && panel!=Panel.Life && panel!=Panel.Street) return;
        CheckEncounters(); // Also restore an unanswered choice before the first tick.
        if(panel==Panel.Encounter) return;
        fraction+=seconds*(panel==Panel.Street?streetSpeed/8f:speed*4);
        while(fraction>=1)
        {
            home.Tick(city,Play);
            if(home.lines.Count>0)
            {
                population.Advance(home.clock,city.home);
                transit.Tick();
            }
            fraction--;
            if(home.PendingVisitor!=null)
            {
                fraction=0;
                CheckEncounters();
                break;
            }
        }
    }

    void Update()
    {
        if (Time.unscaledTime>=nextSave) { Save(); nextSave=Time.unscaledTime+45; }
        if(!preview) AdvanceClock(Time.deltaTime);
        float dt=panel == Panel.None || panel == Panel.Life ? Time.deltaTime*speed : 0;
        bool listening = Array.Exists(home.people, r=>r.Current?.kind==TaskKind.Music && !home.Waiting(r));
        if (listening && dt>0 && !muted && !preview)
        {
            if(!music.isPlaying) music.Play();
        }
        else if(music.isPlaying) music.Stop();
        var focus=panel==Panel.Encounter?visitor:home.Active;
        away=home.Visiting(focus)?city.places[focus.Current.place]:null;
        population.Advance(home.clock,away??city.home);
        Walkers(dt);
        flat.SetActive(away==null);
        bool chatting=actors[0].AtTable && actors[1].AtTable &&
            (home.people[0].Current?.kind==TaskKind.Chat || home.people[1].Current?.kind==TaskKind.Chat);
        chatTime=chatting?chatTime+dt:0;
        foreach (var actor in actors)
        {
            actor.Update(home,dt,chatTime);
            if(away!=null) actor.root.gameObject.SetActive(false);
        }
        outing.Show(away,focus==home.people[0]?0:1,away==null?0:city.Contact(away),dt);
        float hour=home.clock%1440/60f;
        float daylight=Mathf.SmoothStep(0,1,Mathf.Clamp01(Mathf.Min(hour-5,19-hour)*.63f));
        sun.transform.rotation=Quaternion.Euler(48+daylight*7,-36+Mathf.Sin(hour*.26f)*16,0);
        sun.intensity=.17f+daylight*.42f;
        Shader.SetGlobalColor("_SkyTint",Color.Lerp(new Color(.53f,.59f,.81f),new Color(.96f,.96f,1),daylight));
        bool street=panel==Panel.Street || cityOverlay;
        Shader.SetGlobalFloat("_Apartment",!street && away==null?1:0);
        view.cullingMask=street?1<<Neighbourhood.Layer:~(1<<Neighbourhood.Layer);
        sun.cullingMask=view.cullingMask;
        if(street)
        {
            StreetFrame(Time.deltaTime);
            lens.focus=view.WorldToViewportPoint(StreetPlan.At(streetCentre,view.orthographic?.86f:StreetPlan.ModelScale*1.1f)).z;
            return;
        }
        view.orthographic=true;
        view.nearClipPlane=.3f;
        view.farClipPlane=320;
        lens.focus=19;
        if(away==null)
        {
            for(int i=0;i<4;i++) soles[i]=actors[i/2].root.gameObject.activeSelf?actors[i/2].Sole(i%2):Vector3.down*5;
            Shader.SetGlobalVectorArray("_Soles",soles);
        }
        if(streets!=null) streets.root.SetActive(false);
        QualitySettings.shadowDistance=36;
        view.orthographicSize=Mathf.Max(6.46f,10.1f/view.aspect)*zoom;
        float detail=1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(.28f,.95f,zoom));
        float close=1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(.22f,.32f,zoom));
        var target=away==null?actors[home.selected].Focus:new Vector3(-.7f,.97f,-1.76f);
        var middle=away==null?new Vector3(.15f,.90f,-1.6f):new Vector3(0,1,-1.76f);
        // Keep both housemates framed at the opening distance. Follow the
        // selected person out of the lounge or when zooming closer.
        float track=Mathf.Max(close,Mathf.InverseLerp(1.4f,2.6f,(target-middle).magnitude));
        var aim=Vector3.Lerp(new Vector3(0,.83f,0),Vector3.Lerp(middle,target,track),detail);
        float portrait=1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(.115f,.23f,zoom));
        aim=Vector3.Lerp(aim,away==null?actors[home.selected].FaceCentre-Vector3.up*.159f:target+Vector3.up*.36f,portrait);
        if(away==null && (home.Joining(home.Active) || home.Active.Current?.Together==true))
            aim=Vector3.Lerp(aim,new Vector3(-.56f,.8f,.42f),detail*(1-close));
        if(!cameraReady || zoom==1) cameraAim=aim;
        else cameraAim=Vector3.Lerp(cameraAim,aim,1-Mathf.Exp(-Time.unscaledDeltaTime*12));
        cameraReady=true;
        float pitch=Mathf.Lerp(away==null?34:27,15,detail);
        if(away==null && target.z>1) pitch+=detail*Mathf.InverseLerp(1,2,target.z)*18;
        pitch=Mathf.Lerp(pitch,7,portrait);
        view.transform.rotation=Quaternion.Euler(pitch,away==null?angle:angle+11,0);
        view.transform.position=cameraAim-view.transform.forward*19-view.transform.up*view.orthographicSize*102/H;
    }
    Vector3 cameraAim;
    bool cameraReady;

    // Contact sheets make it possible to inspect every outfit after retargeting.
    void PreviewWardrobe()
    {
        var studio=new GameObject("Wardrobe preview").AddComponent<Camera>();
        studio.enabled=false;
        studio.orthographic=true;
        studio.orthographicSize=2.2f;
        studio.clearFlags=CameraClearFlags.SolidColor;
        studio.backgroundColor=Pottery.C(0xebe1cb);
        studio.cullingMask=1<<9;
        studio.transform.position=new Vector3(0,2.06f,-6);
        var old=RenderTexture.active;
        var frame=RenderTexture.GetTemporary(2048,1024,24,RenderTextureFormat.ARGB32,RenderTextureReadWrite.Default,4);
        studio.targetTexture=frame;
        var photo=new Texture2D(frame.width,frame.height,TextureFormat.RGB24,false);
        const int columns=9, count=columns*2;
        for(int page=0;page*count<Figure.ResidentLooks;page++)
        {
            var cast=new GameObject("Cast");
            for(int j=0;j<count && page*count+j<Figure.ResidentLooks;j++)
            {
                int style=4+page*count+j;
                var actor=new Housemate(style,clay);
                actor.root.SetParent(cast.transform);
                foreach(var child in actor.root.GetComponentsInChildren<Transform>(true)) child.gameObject.layer=9;
                actor.SizeFor(style*19,style>=46?70:style>=36?12:30);
                actor.Explore(new Vector3((j%columns-4)*.923f,2.1f-2.02f*(j/columns),0),
                    180+17*(j%3-1),style*.29f,false);
            }
            studio.Render();
            RenderTexture.active=frame;
            photo.ReadPixels(new Rect(0,0,frame.width,frame.height),0,0);
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,$"life-Cast{page}.png"),photo.EncodeToPNG());
            cast.SetActive(false);
            Destroy(cast);
        }
        var cycle=VehicleModels.Rickshaw(0xc52241,0x009b91);
        var rider=Figure.StreetCycle(21,true);
        studio.orthographicSize=.43f;
        studio.transform.position=new Vector3(0,.315f,-3);
        var display=new GameObject("Rickshaws");
        for(int i=0;i<2;i++)
        {
            void Place(Mesh mesh,Vector3 offset,float yaw,float size)
            {
                var part=new GameObject(mesh.name);
                part.layer=9;
                part.transform.SetParent(display.transform);
                var rotation=Quaternion.Euler(0,i==0?33:-102,0);
                part.transform.position=new Vector3(i==0?-.45f:.364f,0,0)+rotation*offset;
                part.transform.rotation=rotation*Quaternion.Euler(0,yaw,0);
                part.transform.localScale=Vector3.one*size;
                part.AddComponent<MeshFilter>().sharedMesh=mesh;
                part.AddComponent<MeshRenderer>().sharedMaterial=clay;
            }
            Place(cycle,Vector3.zero,0,1);
            Place(rider[i*2],new Vector3(0,.048f,.042f),180,.27f);
        }
        studio.Render();
        RenderTexture.active=frame;
        photo.ReadPixels(new Rect(0,0,frame.width,frame.height),0,0);
        File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Rickshaw.png"),photo.EncodeToPNG());
        Destroy(display);
        Destroy(cycle);
        foreach(var mesh in rider) Destroy(mesh);
        studio.targetTexture=null;
        RenderTexture.active=old;
        RenderTexture.ReleaseTemporary(frame);
        Destroy(photo);
        Destroy(studio.gameObject);
    }

    Texture2D PreviewFrame()
    {
        if(!Application.isBatchMode) return ScreenCapture.CaptureScreenshotAsTexture();
        // Batch players have no presentation surface or IMGUI overlay.
        var frame=view.targetTexture;
        view.Render();
        var old=RenderTexture.active;
        RenderTexture.active=frame;
        var texture=new Texture2D(frame.width,frame.height,TextureFormat.RGB24,false);
        texture.ReadPixels(new Rect(0,0,frame.width,frame.height),0,0);
        RenderTexture.active=old;
        return texture;
    }

    void CheckViewClock()
    {
        home=new Household {autonomy=false};
        fraction=0;
        Open(Panel.Street);
        streetSpeed=0;
        ToMap();
        AdvanceClock(4);
        ClosePanel();
        if(home.clock!=480 || streetSpeed!=0 || panel!=Panel.Street)
            throw new InvalidDataException("Residents overrode the street pause");
        ToMap();
        speed=8;
        foreach(var person in home.people)
            home.Add(person,new Plan(TaskKind.Trip,"Ahsan Manzil",66,20){place=159});
        AdvanceClock(3);
        if(panel!=Panel.Encounter || home.clock!=486 || visitor!=home.Active)
            throw new InvalidDataException("Missed outing in Residents");
        Connect(true);
        if(panel!=Panel.Encounter || visitor!=home.Other) throw new InvalidDataException("Lost simultaneous encounter");
        Connect(false);
        if(panel!=Panel.Life || home.Active.friends[0]!=25 || home.Other.friends[0]!=12)
            throw new InvalidDataException("Failed to return to Residents after encounters");
        ClosePanel();
        if(panel!=Panel.Street || streetSpeed==0) throw new InvalidDataException("Lost street resume");
        AdvanceClock(480);
        if(home.visits!=2 || home.funds!=2460) throw new InvalidDataException("Outing settlement");
        home.Add(home.Active,new Plan(TaskKind.Trip,"Ahsan Manzil",66,20){place=159});
        AdvanceClock(48);
        if(panel!=Panel.Encounter) throw new InvalidDataException("Missed street encounter");
        home=JsonUtility.FromJson<Household>(JsonUtility.ToJson(home));
        home.RestoreEncounters(city);
        Open(Panel.Street);
        AdvanceClock(8);
        if(panel!=Panel.Encounter || visitor!=home.Active || visitor.Current.elapsed!=6)
            throw new InvalidDataException("Missed repeat encounter on reload");
        Connect(false);
        if(panel!=Panel.Street || home.Active.friends[0]!=37) throw new InvalidDataException("Street encounter reward");
        speed=1;
        Debug.Log("Street pause, Residents resume, simultaneous encounters and reloaded street choice passed.");
    }

    // Take deterministic standalone screenshots without reading or altering a household save.
    IEnumerator Preview()
    {
        if(Application.isBatchMode)
            view.targetTexture=RenderTexture.GetTemporary(1440,900,24,RenderTextureFormat.ARGB32,RenderTextureReadWrite.Default,4);
        yield return new WaitForSecondsRealtime(1.4f);
        PreviewWardrobe();
        foreach(var screen in new[]{Panel.None,Panel.Life,Panel.City,Panel.Activities,Panel.Decor,Panel.Pantry,Panel.People,Panel.Encounter})
        {
            if(screen==Panel.Encounter)
            {
                cameraReady=false;
                home.Add(home.Active,new Plan(TaskKind.Trip,"Ahsan Manzil",66,20){place=159});
                Open(Panel.None);
                for(int i=0;i<6;i++) home.Tick(city);
                CheckEncounters();
            }
            panel=screen;
            if(screen==Panel.Life) WatchNearby(city.home);
            yield return null;
            yield return new WaitForEndOfFrame();
            var texture=PreviewFrame();
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-"+screen+".png"),texture.EncodeToPNG());
            Destroy(texture);
            if(screen==Panel.None)
            {
                foreach(var level in new[]{.23f,.115f,1f})
                {
                    zoom=level;
                    cameraReady=false;
                    yield return null;
                    yield return new WaitForEndOfFrame();
                    var detail=PreviewFrame();
                    File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,level==1?"life-Flat.png":level<.2f?"life-Portrait.png":"life-Detail.png"),detail.EncodeToPNG());
                    Destroy(detail);
                }
                zoom=.32f;
            }
            if(screen==Panel.Life)
            {
                heat=true;
                yield return null;
                yield return new WaitForEndOfFrame();
                var densityImage=PreviewFrame();
                File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Density.png"),densityImage.EncodeToPNG());
                Destroy(densityImage);
                heat=false;
                follow=true;
                magnification=7;
                yield return null;
                yield return new WaitForEndOfFrame();
                var routeImage=PreviewFrame();
                File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Follow.png"),routeImage.EncodeToPNG());
                Destroy(routeImage);
            }
        }
        Connect(true);
        yield return null;
        yield return new WaitForEndOfFrame();
        var photo=PreviewFrame();
        File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Outing.png"),photo.EncodeToPNG());
        Destroy(photo);
        foreach(string name in new[]{"Street","Walker","School","Gulshan","Night"})
        {
            if(name=="Street") EnterStreet(city.home.Point);
            if(name=="Walker") Track(Nearest(streetCentre,true));
            if(name=="School")
            {
                home.clock=627;
                population.Advance(home.clock,city.home);
                Track(Array.Find(population.people,p=>p.activity==CityPopulation.Activity.School).id);
            }
            if(name=="Gulshan") EnterStreet(Array.Find(city.places,p=>p.name=="Gulshan").Point);
            if(name=="Night")
            {
                home.clock=95;
                population.Advance(home.clock,city.home);
                Track(Nearest(streetCentre));
            }
            yield return null;
            yield return new WaitForEndOfFrame();
            var snap=PreviewFrame();
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-"+name+".png"),snap.EncodeToPNG());
            Destroy(snap);
        }
        home.clock=480;
        population.Advance(home.clock,city.home);
        EnterStreet(city.home.Point);
        yield return null;
        var explorer=streets.ExplorerRoot(home.selected);
        var initial=explorer.position;
        float doorway=StreetFront.EntranceHeight*StreetPlan.ModelScale;
        float Height(Transform actor) => actor.GetComponentInChildren<SkinnedMeshRenderer>().sharedMesh.bounds.size.y*actor.lossyScale.y;
        float playerHeight=Height(explorer);
        if(playerHeight<doorway*.70f || playerHeight>doorway*.9f)
            throw new InvalidDataException("Explorer out of proportion to the shop entrance");
        Debug.Log($"Explorer {playerHeight:F3}, shop entrance {doorway:F3} street units.");
        var forward=StreetPlan.At(StreetPlan.Flat(view.transform.forward)).normalized;
        if(view.orthographic || !explorer.gameObject.activeInHierarchy ||
           Vector3.Dot(forward,-explorer.forward)<.99f || Vector3.Dot(forward,initial-view.transform.position)<1)
            throw new InvalidDataException("Expected a third-person street camera");
        for(int i=0;i<18;i++)
        {
            MoveStreet(Vector2.up,1f/30);
            yield return null;
        }
        if(Vector3.Dot(explorer.position-initial,forward)<.24f)
            throw new InvalidDataException("Walking did not advance along the street");
        Orbit(new Vector2(90,8));
        yield return null;
        var feet=view.WorldToViewportPoint(explorer.position);
        if(Mathf.Abs(feet.x-.5f)>.01f || feet.y<.14f || feet.y>.5f || feet.z<=0 ||
           Mathf.Abs(Vector3.Dot(view.transform.forward,forward))>.01f)
            throw new InvalidDataException("Camera lost the explorer while turning");
        // With the clock frozen, walk directly up to a nearby extra. Check
        // the rendered position since pooled rigs can change between frames.
        Vector2 target=default;
        float nearest=4;
        var scheduled=new System.Collections.Generic.HashSet<Transform>();
        foreach(var person in streets.visible.Values) scheduled.Add(person.root);
        foreach(Transform actor in streets.root.transform)
        {
            if(actor==explorer || !actor.gameObject.activeInHierarchy || scheduled.Contains(actor)) continue;
            if(Mathf.Abs(Height(actor)/playerHeight-1)>.18f)
                throw new InvalidDataException("Street extra out of proportion to explorer");
            var point=StreetPlan.Flat(actor.position);
            var delta=point-streetCentre;
            if(delta.sqrMagnitude>=nearest || delta.sqrMagnitude<.09f) continue;
            if(Vector2.Distance(streets.contacts.Move(streetCentre,delta),point)>StreetContacts.Radius*2+.005f) continue;
            target=point;
            nearest=delta.sqrMagnitude;
        }
        if(nearest==4) throw new InvalidDataException("No reachable street crowd");
        var approach=target-streetCentre;
        streetYaw=Mathf.Atan2(approach.x,-approach.y)*Mathf.Rad2Deg;
        MoveStreet(Vector2.up,approach.magnitude/WalkSpeed);
        yield return null;
        float separation=Vector2.Distance(streetCentre,target);
        bool present=false;
        foreach(Transform actor in streets.root.transform)
            if(actor.gameObject.activeInHierarchy && Vector2.Distance(StreetPlan.Flat(actor.position),target)<.01f) present=true;
        if(!present || Mathf.Abs(separation-2*StreetContacts.Radius)>.005f)
            throw new InvalidDataException("Lost pedestrian at contact");
        Debug.Log($"Street crowd stayed visible at contact, separation {separation:F3}.");
        // Replay the Ahsanullah Road camera at Sonar Bangla Jewellers.
        streetCentre=new Vector2(93.0627f,837.5482f);
        streetYaw=109.84f;
        yield return null;
        MoveStreet(Vector2.up,.96f/WalkSpeed);
        yield return null;
        var wall=streetCentre;
        MoveStreet(Vector2.up,1.4f);
        yield return null;
        var expectedWall=new Vector2(93.8697f,837.8393f)-StreetPlan.Flat(view.transform.forward).normalized*StreetContacts.Radius;
        if(Vector2.Distance(wall,streetCentre)>.01f || Vector2.Distance(wall,expectedWall)>.03f)
            throw new InvalidDataException("Shop wall contact moved");
        yield return new WaitForEndOfFrame();
        var shop=PreviewFrame();
        File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Shop.png"),shop.EncodeToPNG());
        Destroy(shop);
        StreetZoom(22/streetSize,new Vector2(W,H)*.5f);
        yield return null;
        if(!view.orthographic || explorer.gameObject.activeInHierarchy)
            throw new InvalidDataException("Expected the aerial map after zooming out");
        var anchor=new Vector2(W*.62f,H*.43f);
        var offset=anchor-new Vector2(W,H)*.5f;
        var ground=streetCentre+GroundDelta(offset);
        StreetZoom(4,anchor);
        if(panel!=Panel.Street || Vector2.Distance(ground,streetCentre+GroundDelta(offset))>.01f)
            throw new InvalidDataException("Lost cursor anchor while zooming to aerial view");
        Open(Panel.City);
        ClosePanel();
        if(panel!=Panel.Street) throw new InvalidDataException("Lost city while closing search");
        EnterStreet(city.home.Point);
        foreach(string name in new[]{"River","Transition","Aerial","Citywide","Stops","Bus","Dusk"})
        {
            if(name=="River") streetSize=15;
            if(name=="Transition") streetSize=41;
            if(name=="Aerial") streetSize=155;
            if(name=="Citywide") { streetSize=Wide; streetCentre=city.World(Vector2.one*.5f)*StreetPlan.Units; }
            if(name=="Stops")
            {
                network=true;
                BeginLine();
                PickStop(city.home.Point);
                PickStop(Array.Find(city.places,p=>p.name=="Dhaka University" || p.name=="Curzon Hall").Point);
                if(proposal==null) throw new InvalidDataException("Bus stop selection");
                FitLine(proposal);
            }
            if(name=="Bus")
            {
                if(!transit.Launch(proposal)) throw new InvalidDataException("Launch");
                FollowBus(proposal);
                CancelPlan();
                fraction=.35f;
            }
            if(name=="Dusk")
            {
                fraction=0;
                home.clock=1120;
                EnterStreet(Array.Find(city.places,p=>p.name=="Gulshan").Point);
                streetSize=12;
            }
            yield return null;
            yield return new WaitForEndOfFrame();
            var capture=PreviewFrame();
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-"+name+".png"),capture.EncodeToPNG());
            Destroy(capture);
            if(name=="Bus")
            {
                StreetZoom(.1f,new Vector2(W,H)*.5f);
                yield return null;
                var rear=StreetPlan.At(streetCentre,.05f)-StreetPlan.At(StreetPlan.Flat(view.transform.forward)).normalized*.82f;
                var screen=view.WorldToViewportPoint(rear);
                if(view.orthographic || screen.z<=0 || screen.y<.14f || Mathf.Abs(screen.x-.5f)>.01f)
                    throw new InvalidDataException("Bus left the frame at close zoom");
            }
        }
        home.clock=480;
        population.Advance(home.clock,city.home);
        home.lines.Clear();
        int districts=0, inhabited=0;
        float benchmark=Time.realtimeSinceStartup;
        foreach(var place in city.places)
        {
            if(place.kind!="district") continue;
            EnterStreet(place.Point);
            yield return null;
            if(view.orthographic || !streets.ExplorerRoot(home.selected).gameObject.activeInHierarchy)
                throw new InvalidDataException("Missing street view in "+place.name);
            districts++;
            bool seen=false;
            foreach(var actor in streets.visible.Values)
            {
                Vector3 screenPoint=view.WorldToViewportPoint(actor.root.position+Vector3.up*.3f);
                if(screenPoint.z>0 && screenPoint.x>.03f && screenPoint.x<.97f && screenPoint.y>.16f && screenPoint.y<.86f) seen=true;
            }
            if(seen) inhabited++;

            if(city.District(streetCentre/StreetPlan.Units)!=city.District(place.Point))
                throw new InvalidDataException("Camera left "+place.name);
        }
        Debug.Log($"District camera sweep took {Time.realtimeSinceStartup-benchmark:F2} s.");
        int moving=Nearest(streetCentre,true);
        Track(moving);
        yield return null;
        if(view.orthographic || streets.ExplorerRoot(home.selected).gameObject.activeInHierarchy)
            throw new InvalidDataException("Expected the camera to follow the walker");
        Vector3 start=streets.visible[moving].root.position;
        fraction=.7f;
        yield return null;
        if(start==streets.visible[moving].root.position) throw new InvalidDataException("Walker failed to move");
        ToMap();
        if(panel!=Panel.Life || !follow || watched!=moving) throw new InvalidDataException("Lost resident");
        yield return null;
        Open(Panel.None);
        yield return null;
        if(!view.orthographic) throw new InvalidDataException("Street perspective leaked into apartment");
        CheckViewClock();
        Open(Panel.None);
        // Exercise seated, inclined and standing poses in the furnished flat.
        foreach(var kind in new[]{TaskKind.Chat,TaskKind.Cook,TaskKind.Work,TaskKind.Read,TaskKind.Sleep,TaskKind.Shower})
        {
            home=new Household { autonomy=false };
            home.Add(home.Active,new Plan(kind,kind.ToString(),60));
            foreach(var actor in actors) actor.Update(home,10);
            cameraReady=false;
            zoom=.27f;
            yield return null;
            yield return new WaitForEndOfFrame();
            var pose=PreviewFrame();
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-"+kind+".png"),pose.EncodeToPNG());
            Destroy(pose);
        }
        Debug.Log($"Street preview visited {districts} districts, {inhabited} with visible scheduled walkers. Follow and map return passed.");
        Debug.Log("Life preview complete in " + Application.temporaryCachePath);
        if(Application.isBatchMode)
        {
            var frame=view.targetTexture;
            view.targetTexture=null;
            RenderTexture.ReleaseTemporary(frame);
        }
        Application.Quit();
    }
}
