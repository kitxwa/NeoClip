using System;
using System.IO;
using System.Collections.Generic;
using System.IO.Compression;
using System.Diagnostics;
using System.Windows.Forms;
using System.Reflection;
[assembly: AssemblyTitle("NeoClip")]
[assembly: AssemblyProduct("NeoClip")]
[assembly: AssemblyCompany("Kitxwa Studio")]
[assembly: AssemblyCopyright("© 2026 kitxwa")]
[assembly: AssemblyVersion("1.0.0.0")]
class Setup{
 static void Extract(string dest){
  string root=Path.GetFullPath(dest)+Path.DirectorySeparatorChar;
  if(Directory.Exists(root))throw new IOException(Lang.T("Папка NeoClip уже существует. Выберите другую папку, чтобы сохранить предыдущую версию.","The NeoClip folder already exists. Choose another folder to keep your previous version."));
  Directory.CreateDirectory(root);
  using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("Payload"))
  using(var zip=new ZipArchive(stream,ZipArchiveMode.Read)){
   foreach(var f in zip.Entries){
    string name=Path.GetFullPath(Path.Combine(root,f.FullName));
    if(!name.StartsWith(root,StringComparison.OrdinalIgnoreCase)||f.FullName.Contains(":"))throw new InvalidDataException();
    if(f.Name.Length==0)continue;
    Directory.CreateDirectory(Path.GetDirectoryName(name));
    using(var file=new FileStream(name,FileMode.CreateNew,FileAccess.Write))
    using(var data=f.Open())data.CopyTo(file);
   }
  }

  foreach(var item in Package.Inventory("Inventory")){
   string path=Package.Target(root,item.Key);
   if(!File.Exists(path)||Package.Digest(path)!=item.Value)throw new IOException(Lang.T("Не удалось проверить файл ","Could not verify file ")+item.Key+Lang.T(". Загрузите установщик заново.",". Download the installer again."));
  }
 }
 static void Install(string dest,bool update){
  var root=Package.Root(dest);
  if(!Directory.Exists(root)){
   string pending=dest.TrimEnd(Path.DirectorySeparatorChar)+".pending-"+Guid.NewGuid().ToString("N");
   try{Extract(pending);Directory.Move(pending,dest);}
   finally{
    if(Directory.Exists(pending)){
     string pendingRoot=Package.Root(pending);
     var dirs=new HashSet<string>(Package.Paths);
     foreach(var item in Package.Inventory("Inventory")){
      string file=Package.Target(pendingRoot,item.Key);
      if(File.Exists(file))File.Delete(file);
      for(string par=Path.GetDirectoryName(file);par.Length>=pendingRoot.Length;par=Path.GetDirectoryName(par))dirs.Add(par);
     }
     var ordered=new List<string>(dirs);ordered.Sort((a,b)=>b.Length.CompareTo(a.Length));
     foreach(var d in ordered)Package.RemoveEmpty(d);
     Package.RemoveEmpty(pending);
    }
   }
   return;
  }
  if(!update)using(var entries=Directory.EnumerateFileSystemEntries(root).GetEnumerator()){
   if(entries.MoveNext())throw new IOException(Lang.T("Папка не пуста. Выберите другую папку.","Folder not empty. Choose another folder."));
  }
  var current=Package.Inventory("Inventory");
  var history=new List<Dictionary<string,string>>();
  foreach(string key in Assembly.GetExecutingAssembly().GetManifestResourceNames())
   if(key=="Previous"||key.StartsWith("Patch-",StringComparison.Ordinal))history.Add(Package.Inventory(key));
  if(update&&!File.Exists(Package.Target(root,@"bin\64bit\NeoClip08.exe"))&&!File.Exists(Package.Target(root,"NeoClip.exe")))
   throw new IOException(Lang.T("В выбранной папке не найдена NeoClip.","NeoClip was not found in this folder."));
  Package.CheckIdle(root);
  var replace=new List<string>();
  foreach(var item in current){
   string path=Package.Target(root,item.Key);
   if(File.Exists(path)){
    var sum=Package.Digest(path);
    if(sum==item.Value)continue;
    if(!history.Exists(version=>{
     string expected;
     return version.TryGetValue(item.Key,out expected)&&sum==expected;
    }))
     throw new IOException(Lang.T("Файл изменён вручную. Чтобы его сохранить, выберите новую папку установки.\n","File modified. To keep it, choose a new installation folder.\n")+path);
   }
   replace.Add(item.Key);
  }
  // Retire only identical, previously shipped sources, engine and relocated helpers. User-edited files stay put.
  var retired=new HashSet<string>(Package.Paths);
  foreach(var version in history){
   foreach(var item in version){
    bool managed=item.Key.StartsWith(@"source\",StringComparison.OrdinalIgnoreCase)
      ||Package.Paths.Equals(item.Key,"runtime-files.txt")
      ||Package.Paths.Equals(item.Key,@"bin\64bit\NeoClip08.exe")
      ||(item.Key.StartsWith(@"bin\64bit\obs-",StringComparison.OrdinalIgnoreCase)&&current.ContainsKey(Path.GetFileName(item.Key)));
    if(!managed||current.ContainsKey(item.Key)||retired.Contains(item.Key))continue;
    var file=Package.Target(root,item.Key);
    if(File.Exists(file)&&Package.Digest(file)==item.Value)retired.Add(item.Key);
   }
  }
  if(replace.Count==0&&retired.Count==0)return;
  string stage=Path.Combine(root,".update-"+Guid.NewGuid().ToString("N"));
  string stageRoot=Package.Root(stage);
  var backups=new Dictionary<string,string>(Package.Paths);
  var installed=new List<string>();
  bool clean=true;
  try{
   Extract(stage);
   foreach(string item in replace){
    string target=Package.Target(root,item);
    string source=Package.Target(stageRoot,item);
    Directory.CreateDirectory(Path.GetDirectoryName(target));
    if(File.Exists(target)){
     string backup=Path.Combine(stage,"backup-"+Guid.NewGuid().ToString("N"));
     File.Move(target,backup);
     try{File.Move(source,target);}
     catch{
      try{File.Move(backup,target);}catch{clean=false;}
      throw;
     }
     backups.Add(target,backup);
    }else File.Move(source,target);
    installed.Add(target);
   }
   foreach(string item in retired){
    string target=Package.Target(root,item);
    string backup=Path.Combine(stage,"retired-"+Guid.NewGuid().ToString("N"));
    File.Move(target,backup);
    backups.Add(target,backup);
    installed.Add(target);
   }
  }catch{
   installed.Reverse();
   foreach(string file in installed){
    try{
     File.Delete(file);
     if(backups.ContainsKey(file))File.Move(backups[file],file);
    }catch{clean=false;}
   }
   if(!clean)throw new IOException(Lang.T("Обновление не завершено. Сохранены резервные копии в папке\n","Update incomplete. Backups saved in\n")+stage);
   throw;
  }finally{
   if(clean){
    var parents=new HashSet<string>(Package.Paths);
    foreach(var item in current){
     string path=Package.Target(stageRoot,item.Key);
     if(File.Exists(path))File.Delete(path);
     for(string dir=Path.GetDirectoryName(path);dir.Length>=stageRoot.Length;dir=Path.GetDirectoryName(dir))parents.Add(dir);
    }
    foreach(string file in backups.Values)if(File.Exists(file))File.Delete(file);
    var sorted=new List<string>(parents);sorted.Sort((a,b)=>b.Length.CompareTo(a.Length));
    foreach(var dir in sorted)Package.RemoveEmpty(dir);
    Package.RemoveEmpty(stage);
   }
  }
 }
 [STAThread] static int Main(string[] args){
  bool test=args.Length==2&&(args[0]=="--verify"||args[0]=="--verify-upgrade");
  try{
   Application.EnableVisualStyles();
   if(!Environment.Is64BitOperatingSystem)throw new Exception(Lang.T("Требуется 64-разрядная Windows.","64-bit Windows required."));
   if(test){Install(args[1],args[0]=="--verify-upgrade");return 0;}
   if(args.Length==4&&(args[0]=="--auto"||args[0]=="--verify-auto")){
    test=args[0]=="--verify-auto";
    foreach(string id in new[]{args[2],args[3]}){
     try{using(var owner=Process.GetProcessById(int.Parse(id))){
      if(!owner.WaitForExit(60000))return 2;
     }}catch(ArgumentException){}
    }
    string dir=Package.Root(args[1]);
    string versionFile=Package.Target(dir,@"source\tools\revision.txt");
    int installed=File.Exists(versionFile)?int.Parse(File.ReadAllText(versionFile)):0;
    using(var reader=new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("Revision"))){
     if(int.Parse(reader.ReadToEnd())<=installed)return 0;
    }
    Install(dir,true);
    if(!test&&!StartMenu.Register(dir,Environment.GetFolderPath(Environment.SpecialFolder.Programs)))return 3;
    return 0;
   }
   string folder="NeoClip 1.0";
   string parent=Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
   string dest=SetupView.FindInstall(parent,folder);
   using(var form=new SetupView(dest,folder,Install)){Application.Run(form);}
   return 0;
  }catch(Exception e){if(!test)MessageBox.Show(e.Message,"NeoClip",MessageBoxButtons.OK,MessageBoxIcon.Error);else Console.Error.WriteLine(e.Message);return 1;}
 }
}
