using System;
using System.IO;
using System.Collections.Generic;
using System.Diagnostics;
using System.Reflection;
using System.Windows.Forms;
using Microsoft.Win32;
[assembly: AssemblyTitle("NeoClip")]
[assembly: AssemblyProduct("NeoClip")]
[assembly: AssemblyCompany("kitxwa")]
[assembly: AssemblyCopyright("© 2026 kitxwa")]
[assembly: AssemblyVersion("1.0.0.0")]
class Uninstall {
 static string self=Assembly.GetExecutingAssembly().Location;
 static string title{get{return Lang.T("Удаление NeoClip","Uninstall NeoClip");}}
 static void ClearStartup(string root){
  const string path=@"Software\Microsoft\Windows\CurrentVersion\Run";
  string launcher="\""+Path.Combine(root,"NeoClip.exe")+"\"";
  string current;
  using(var read=Registry.CurrentUser.OpenSubKey(path,false)){
   if(read==null)return;
   current=read.GetValue("NeoClip") as string;
  }
  if(!Package.Paths.Equals(launcher,current)&&!Package.Paths.Equals(launcher+" --login",current))return;
  using(var key=Registry.CurrentUser.OpenSubKey(path,true)){
   if(key!=null&&Package.Paths.Equals(key.GetValue("NeoClip") as string,current))key.DeleteValue("NeoClip",false);
  }
 }
 static int RemovePackage(string root){
  Package.CheckIdle(root);
  var items=Package.Inventory("Inventory");
  var remove=new List<string>();var folders=new HashSet<string>(Package.Paths);
  int protectedCount=0;
  foreach(var item in items){
   string path=Package.Target(root,item.Key);
   if(!File.Exists(path))continue;
   if(Package.Digest(path)!=item.Value){protectedCount++;continue;}
   remove.Add(path);
   string parent=Path.GetDirectoryName(path);
   while(parent.Length>=root.Length){
    folders.Add(parent);parent=Path.GetDirectoryName(parent);
   }
  }
  ClearStartup(root);
  foreach(string path in remove)File.Delete(path);
  var sorted=new List<string>(folders);
  sorted.Sort((a,b)=>b.Length.CompareTo(a.Length));
  foreach(var dir in sorted)Package.RemoveEmpty(dir);
  return protectedCount;
 }
 [STAThread] static int Main(string[] args){
  try{
   Application.EnableVisualStyles();
   if(args.Length==3&&args[0]=="--finish"){
    string root=Package.Root(args[1]);
    Lang.Load(root);
    string original=Package.Target(root,"Uninstall.exe");
    if(!Package.Paths.Equals(Path.GetDirectoryName(self),Path.GetTempPath().TrimEnd('\\'))||
       !Path.GetFileName(self).StartsWith("NeoClip-Remove-")||Package.Digest(original)!=Package.Digest(self))return 2;
    try{using(var first=Process.GetProcessById(int.Parse(args[2])))first.WaitForExit(4000);}catch(ArgumentException){}
    if(MessageBox.Show(Lang.T("Удалить NeoClip из папки\n","Remove NeoClip from\n")+root+Lang.T("?\n\nКлипы, настройки и ваши файлы останутся на месте.","?\n\nYour clips, settings and personal files will be kept."),
       title,MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return 0;
    int kept=RemovePackage(root);
    StartMenu.Unregister(root,Environment.GetFolderPath(Environment.SpecialFolder.Programs));
    StartMenu.Unregister(root,Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory));
    File.Delete(original);
    Package.RemoveEmpty(root);
    MessageBox.Show(Lang.T("NeoClip удалён. Клипы и настройки сохранены.","NeoClip removed. Your clips and settings were kept.")+(kept==0?"":Lang.T("\nИзменённых файлов оставлено: ","\nModified files kept: ")+kept),
      title,MessageBoxButtons.OK,MessageBoxIcon.Information);
    return 0;
   }
   if(args.Length!=0)return 2;
   string folder=Package.Root(Path.GetDirectoryName(self));
   Lang.Load(folder);
   if(!Package.Paths.Equals(Path.GetFileName(self),"Uninstall.exe")||
      (!File.Exists(Package.Target(folder,"NeoClip.exe"))&&!File.Exists(Package.Target(folder,@"bin\64bit\NeoClip08.exe"))))
      throw new IOException(Lang.T("Откройте Uninstall.exe из папки установленной NeoClip.","Run Uninstall.exe from the NeoClip installation folder."));
   Package.CheckIdle(folder);
   string helper=Path.Combine(Path.GetTempPath(),"NeoClip-Remove-"+Guid.NewGuid().ToString("N")+".exe");
   File.Copy(self,helper,false);
   var info=new ProcessStartInfo(helper,"--finish \""+folder.TrimEnd('\\')+"\" "+Process.GetCurrentProcess().Id);
   info.UseShellExecute=false;info.WorkingDirectory=Path.GetTempPath();Process.Start(info);
   return 0;
  }catch(Exception e){MessageBox.Show(e.Message,title,MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
 }
}
