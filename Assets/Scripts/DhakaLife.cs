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
    Material clay;
    GameObject flat;
    Housemate[] actors;
    Outing outing;
    Dhaka.Place away;
    Texture2D map;
    AudioSource speaker;
    int speed=1;
    float fraction, zoom=1, angle=-28, toastTime, nextSave;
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
        map = city.DrawMap();
        population=new CityPopulation(city);
        Application.targetFrameRate=60;
        QualitySettings.vSyncCount=1;
        QualitySettings.antiAliasing=4;
        QualitySettings.shadows=ShadowQuality.All;
        QualitySettings.shadowResolution=ShadowResolution.VeryHigh;
        QualitySettings.shadowCascades=2;
        QualitySettings.shadowDistance=46;
        view = new GameObject("Dollhouse camera").AddComponent<Camera>();
        view.orthographic=true;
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
        sun.shadowStrength=.8f;
        sun.shadowBias=.025f;
        sun.shadowNormalBias=.16f;
        clay=new Material(Resources.Load<Shader>("Terracotta"));
        new Waterfront().Bake("Buriganga",transform,clay);
        Furnish();
        actors = new[]{new Housemate(0,clay),new Housemate(1,clay)};
        outing=new Outing(clay);
        nextSave=Time.unscaledTime+45;
        if (preview) { Application.runInBackground=true; StartCoroutine(Preview()); }
        else if(Array.IndexOf(Environment.GetCommandLineArgs(),"-street")>=0)
        {
            population.Advance(home.clock,city.home);
            EnterStreet(city.home.Point,-1,true);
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

    void Update()
    {
        if (Time.unscaledTime>=nextSave) { Save(); nextSave=Time.unscaledTime+45; }
        float dt=panel == Panel.None || panel == Panel.Life ? Time.deltaTime*speed : 0;
        if(!preview)
        {
            fraction += panel==Panel.Street?Time.deltaTime*streetSpeed/8:dt*4;
            while(fraction>=1)
            {
                home.Tick(city,Play);
                fraction--;
            }
        }
        if(panel==Panel.None && speed!=0) CheckEncounters();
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
        foreach (var actor in actors)
        {
            actor.Update(home,dt);
            if(away!=null) actor.root.gameObject.SetActive(false);
        }
        outing.Show(away,focus==home.people[0]?0:1,away==null?0:city.Contact(away),dt);
        float hour=home.clock%1440/60f;
        float daylight=Mathf.SmoothStep(0,1,Mathf.Clamp01(Mathf.Min(hour-5,19-hour)*.63f));
        sun.transform.rotation=Quaternion.Euler(48+daylight*7,-36+Mathf.Sin(hour*.26f)*16,0);
        sun.intensity=.28f+daylight*.16f;
        Shader.SetGlobalColor("_SkyTint",Color.Lerp(new Color(.53f,.59f,.81f),new Color(.96f,.96f,1),daylight));
        bool street=panel==Panel.Street;
        view.cullingMask=street?1<<Neighbourhood.Layer:~(1<<Neighbourhood.Layer);
        sun.cullingMask=view.cullingMask;
        if(street) { StreetFrame(Time.deltaTime); return; }
        if(streets!=null) streets.root.SetActive(false);
        QualitySettings.shadowDistance=46;
        view.orthographicSize=Mathf.Max(6.46f,10.1f/view.aspect)*zoom;
        view.transform.rotation=Quaternion.Euler(away==null?34:27,away==null?angle:angle+11,0);
        view.transform.position = new Vector3(0,.83f,0) - view.transform.forward*29 - view.transform.up*view.orthographicSize*47/H;
    }

    // Take deterministic standalone screenshots without reading or altering a household save.
    IEnumerator Preview()
    {
        yield return new WaitForSecondsRealtime(1.4f);
        foreach(var screen in new[]{Panel.None,Panel.Life,Panel.City,Panel.Activities,Panel.Decor,Panel.Pantry,Panel.People,Panel.Encounter})
        {
            if(screen==Panel.Encounter)
            {
                home.Add(home.Active,new Plan(TaskKind.Trip,"Ahsan Manzil",66,20){place=159});
                for(int i=0;i<8;i++) home.Tick(city);
                CheckEncounters();
            }
            panel=screen;
            if(screen==Panel.Life) WatchNearby(city.home);
            yield return null;
            yield return new WaitForEndOfFrame();
            var texture=ScreenCapture.CaptureScreenshotAsTexture();
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-"+screen+".png"),texture.EncodeToPNG());
            Destroy(texture);
            if(screen==Panel.Life)
            {
                heat=true;
                yield return null;
                yield return new WaitForEndOfFrame();
                var densityImage=ScreenCapture.CaptureScreenshotAsTexture();
                File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Density.png"),densityImage.EncodeToPNG());
                Destroy(densityImage);
                heat=false;
                follow=true;
                magnification=7;
                yield return null;
                yield return new WaitForEndOfFrame();
                var routeImage=ScreenCapture.CaptureScreenshotAsTexture();
                File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Follow.png"),routeImage.EncodeToPNG());
                Destroy(routeImage);
            }
        }
        Connect(25);
        yield return null;
        yield return new WaitForEndOfFrame();
        var photo=ScreenCapture.CaptureScreenshotAsTexture();
        File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-Outing.png"),photo.EncodeToPNG());
        Destroy(photo);
        foreach(string name in new[]{"Street","Walker","School","Gulshan","Night"})
        {
            if(name=="Street") EnterStreet(city.home.Point,-1,true);
            if(name=="Walker") Track(Nearest(streetCentre,true));
            if(name=="School")
            {
                home.clock=627;
                population.Advance(home.clock,city.home);
                Track(Array.Find(population.people,p=>p.activity==CityPopulation.Activity.School).id);
            }
            if(name=="Gulshan") EnterStreet(Array.Find(city.places,p=>p.name=="Gulshan").Point,-1,true);
            if(name=="Night")
            {
                home.clock=95;
                population.Advance(home.clock,city.home);
                Track(Nearest(streetCentre));
            }
            yield return null;
            yield return new WaitForEndOfFrame();
            var snap=ScreenCapture.CaptureScreenshotAsTexture();
            File.WriteAllBytes(Path.Combine(Application.temporaryCachePath,"life-"+name+".png"),snap.EncodeToPNG());
            Destroy(snap);
        }
        home.clock=480;
        population.Advance(home.clock,city.home);
        int districts=0, inhabited=0;
        foreach(var place in city.places)
        {
            if(place.kind!="district") continue;
            EnterStreet(place.Point,-1,true);
            yield return null;
            districts++;
            bool seen=false;
            foreach(var actor in streets.visible.Values)
            {
                Vector3 screenPoint=view.WorldToViewportPoint(actor.root.position+Vector3.up);
                if(screenPoint.x>.03f && screenPoint.x<.97f && screenPoint.y>.16f && screenPoint.y<.86f) seen=true;
            }
            if(seen) inhabited++;
            else Debug.Log("No models in view at 08:00 in "+place.name);
            if(city.District(streetCentre/StreetPlan.Units)!=city.District(place.Point))
                throw new InvalidDataException("Camera left "+place.name);
        }
        int moving=Nearest(streetCentre,true);
        Track(moving);
        yield return null;
        Vector3 start=streets.visible[moving].root.position;
        fraction=.7f;
        yield return null;
        if(start==streets.visible[moving].root.position) throw new InvalidDataException("Walker failed to move");
        ToMap();
        if(panel!=Panel.Life || !follow || watched!=moving) throw new InvalidDataException("Lost resident");
        yield return null;
        Open(Panel.None);
        yield return null;
        Debug.Log($"Street preview visited {districts} districts, {inhabited} with nearby models. Follow and map return passed.");
        Debug.Log("Life preview complete in " + Application.temporaryCachePath);
        Application.Quit();
    }
}
