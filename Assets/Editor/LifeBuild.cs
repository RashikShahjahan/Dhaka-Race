using System;
using System.IO;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;

public static class LifeBuild
{
    const string Scene = "Assets/Scenes/Sadarghat.unity";

    [MenuItem("Dhaka/Run simulation checks")]
    public static void Check()
    {
        void Expect(bool value, string message)
        {
            if (!value) throw new InvalidDataException(message);
        }
        var city = new Dhaka();
        var map = city.DrawMap();
        Expect(city.RoadCount == 140255 && city.AreaCount == 3533, "Map");
        Expect(city.places.Length == 201 && city.catalog.Count == 61 && city.home != null, "Catalog");
        UnityEngine.Object.DestroyImmediate(map);
        foreach(string file in Directory.GetFiles(Path.Combine(Application.streamingAssetsPath,"Dhaka/Models"),"*.glb"))
        {
            string name=Path.GetFileNameWithoutExtension(file);
            bool street=Array.IndexOf(CityScenery.designs,name)>=0;
            var paint=street?new Material(Resources.Load<Shader>("Terracotta")):null;
            var mesh=DhakaModel.Load(name,paint);
            Expect(mesh.vertexCount>0 && mesh.bounds.size.sqrMagnitude>0,"Scenery import "+name);
            if(street)
            {
                if(paint.IsKeywordEnabled("PAINTED"))
                {
                    Expect(mesh.HasVertexAttribute(UnityEngine.Rendering.VertexAttribute.TexCoord0),"Missing UVs "+name);
                    UnityEngine.Object.DestroyImmediate(paint.mainTexture);
                }
                UnityEngine.Object.DestroyImmediate(paint);
            }
            UnityEngine.Object.DestroyImmediate(mesh);
        }
        foreach(var person in Neighbour.All)
        {
            Expect(Resources.Load<AudioClip>("Voices/story"+person.voice)!=null,"Bangla speech");
            Expect(Neighbour.All[city.Contact(Array.Find(city.places,p=>p.name==person.area))]==person,"Neighbour location");
        }
        Figure.CheckMeshes();
        PopulationChecks.Run(city);
        var h = new Household { autonomy = false };
        void Run(int n) { for(int i=0;i<n;i++) h.Tick(city); }
        h.Add(h.Active,new Plan(TaskKind.Work,"Work",120));
        h.Add(h.Other,new Plan(TaskKind.Learn,"Learn",60));
        Run(60);
        Expect(h.Other.craft == 0 && h.Active.Current.elapsed == 60,"Shared desk");
        Run(120);
        Expect(h.funds == 2950 && h.Other.craft == 2, "Income and skill");
        h.Add(h.Other,new Plan(TaskKind.Meal,"Meal",50,230));
        Expect(h.Available == 2720 && h.Add(h.Active,new Plan(TaskKind.Call,"Call",30)) != null,"Joint action");
        Run(20);
        h = JsonUtility.FromJson<Household>(JsonUtility.ToJson(h));
        Run(30);
        Expect(h.funds == 2720 && h.bond == 47 && h.Active.social > 80, "Save and resume");
        Expect(h.Add(h.Active,new Plan(TaskKind.Trip,"Trip",130,3000)) != null, "Budget");
        foreach(var p in city.places)
            Expect(city.Minutes(p,500) >= 60 && city.Minutes(p,5*1440+1110)>=60, "Outing times");
        int palace=Array.FindIndex(city.places,p=>p.name=="Ahsan Manzil");
        h.Add(h.Active,new Plan(TaskKind.Trip,"Trip",66,20){place=palace});
        Run(5);
        Expect(h.PendingVisitor==null,"Encounter too early");
        Run(67);
        h=JsonUtility.FromJson<Household>(JsonUtility.ToJson(h));
        Expect(h.PendingVisitor==h.Active && h.Active.Current.elapsed==6 && h.visits==0,"Pending encounter on reload");
        var legacy=JsonUtility.FromJson<Household>(JsonUtility.ToJson(h));
        legacy.Active.Current.pendingEncounter=false;
        legacy.RestoreEncounters(city);
        Expect(legacy.PendingVisitor==legacy.Active,"Recover a first meeting saved by the old player");
        var cancelled=JsonUtility.FromJson<Household>(JsonUtility.ToJson(h));
        cancelled.Cancel(cancelled.Active,0);
        Expect(cancelled.funds==2700 && cancelled.PendingVisitor==null,"Cancel after meeting");
        int craft=h.Active.craft;
        h.Answer(h.Active,city,false);
        h=JsonUtility.FromJson<Household>(JsonUtility.ToJson(h));
        h.RestoreEncounters(city);
        h.Answer(h.Active,city,true);
        Expect(h.Active.friends[0]==12 && h.Active.craft==craft+1,"Award sketching once");
        Run(60);
        Expect(h.visits == 1 && !h.Visiting(h.Active),"Home again");
        h.autonomy = true;
        Run(1440*7);
        foreach(var person in h.people)
            Expect(person.energy>0 && person.food>0 && person.clean>0 && person.social>0 && person.joy>0,"Autonomy");
        Expect(h.funds==950, "Daily costs");
        var budget=new Household { funds=22, clock=1439, autonomy=false };
        budget.Add(budget.Active,new Plan(TaskKind.Tea,"Milk tea",15,20){item="milk-tea"});
        budget.Tick(city);
        Expect(budget.Available==0 && budget.funds==20,"Daily expense preserves pending payments");
        for(int i=0;i<14;i++) budget.Tick(city);
        Expect(budget.funds==0 && budget.Active.food>65,"Food order");
        for(int i=0;i<4;i++) Expect(budget.Add(budget.Active,new Plan(TaskKind.Cook,"Cook",35))==null,"Queue");
        Expect(budget.Add(budget.Active,new Plan(TaskKind.Cook,"Cook",35))!=null,"Queue limit");
        Debug.Log("Dhaka Life simulation checks passed. Home near " + city.street);
    }

    public static void Prepare()
    {
        PlayerSettings.productName = "Dhaka Life";
        PlayerSettings.companyName = "Buriganga";
        PlayerSettings.defaultScreenWidth = 1440;
        PlayerSettings.defaultScreenHeight = 900;
        PlayerSettings.fullScreenMode = FullScreenMode.Windowed;
        PlayerSettings.resizableWindow = true;
        PlayerSettings.runInBackground = false;
        PlayerSettings.SetApplicationIdentifier(UnityEditor.Build.NamedBuildTarget.Standalone, "com.buriganga.dhakalife");
        var scene = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene,NewSceneMode.Single);
        new GameObject("Household").AddComponent<DhakaLife>();
        EditorSceneManager.SaveScene(scene,Scene);
        EditorBuildSettings.scenes = new[]{new EditorBuildSettingsScene(Scene,true)};
        AssetDatabase.SaveAssets();
    }

    [MenuItem("Dhaka/Build macOS")]
    public static void Build()
    {
        Check();
        if (!File.Exists(Scene)) Prepare();
        var report = BuildPipeline.BuildPlayer(new BuildPlayerOptions {
            scenes = new[]{Scene}, target = BuildTarget.StandaloneOSX,
            locationPathName = Path.GetFullPath("build/Dhaka Life.app"),
            options = BuildOptions.StrictMode
        });
        if (report.summary.result != BuildResult.Succeeded) throw new Exception("Mac build failed");
    }
}
