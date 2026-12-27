using System;
using System.IO;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;
using System.Text;

// Only trust the built-in inventory. Never infer ownership from a directory name.
static class Package {
 public static readonly StringComparer Paths=StringComparer.OrdinalIgnoreCase;
 public static string Digest(string file){
  using(var sha=SHA256.Create())
  using(var f=new FileStream(file,FileMode.Open,FileAccess.Read,FileShare.Read))
   return BitConverter.ToString(sha.ComputeHash(f)).Replace("-","");
 }
 public static Dictionary<string,string> Inventory(string key){
  var names=new Dictionary<string,string>(Paths);
  using(var reader=new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream(key))){
   string line;
   while((line=reader.ReadLine())!=null){
    if(line.Length==0)continue;
    if(line.Length<66||line[64]!=' ')throw new InvalidDataException();
    string rel=line.Substring(65).Replace('/','\\');
    if(rel.StartsWith(@"Clips\",StringComparison.OrdinalIgnoreCase)||Paths.Equals(rel,"NeoClip.ini"))throw new InvalidDataException();
    names.Add(rel,line.Substring(0,64));
   }
  }
  return names;
 }
 public static string Root(string folder){
  string path=Path.GetFullPath(folder).TrimEnd('\\')+"\\";
  if(Paths.Equals(Path.GetPathRoot(path),path))throw new IOException(Lang.T("Укажите отдельную папку программы.","Choose a dedicated application folder."));
  if(Directory.Exists(path)&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)
   throw new IOException(Lang.T("Папка программы является ссылкой. Выберите обычную папку.","The application folder is a link. Choose a regular folder."));
  return path;
 }
 public static string Target(string root,string relative){
  if(relative.Contains(":")||Path.IsPathRooted(relative))throw new InvalidDataException();
  string path=root;
  foreach(string part in relative.Replace('/','\\').Split('\\')){
   if(part==""||part==".."||part==".")throw new InvalidDataException();
   path=Path.Combine(path,part);
   if((File.Exists(path)||Directory.Exists(path))&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)
    throw new IOException(Lang.T("Обнаружена ссылка внутри папки приложения. Операция остановлена.","Link found inside the application folder. Operation stopped."));
  }
  if(!Path.GetFullPath(path).StartsWith(root,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException();
  return path;
 }
 public static void CheckIdle(string root){
  foreach(string file in new[]{"NeoClip.exe",@"bin\64bit\NeoClip08.exe"}){
   string path=Target(root,file);
   if(!File.Exists(path))continue;
   try{using(File.Open(path,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){}}
   catch(IOException){throw new IOException(Lang.T("Завершите NeoClip через значок в трее и повторите попытку. Перед выходом сохраните нужный повтор.","Save any replay, exit NeoClip from the tray and try again."));}
  }
 }
 public static void RemoveEmpty(string folder){
  try{if(Directory.Exists(folder)&&(File.GetAttributes(folder)&FileAttributes.ReparsePoint)==0)Directory.Delete(folder,false);}
  catch(IOException){}catch(UnauthorizedAccessException){}
 }
}

// Per-user shortcuts use the Windows shell directly. The caller supplies the
// Programs directory so package verification never writes to a real Start menu.
static class Lang {
 public static volatile bool English=System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName!="ru";
 public static string T(string ru,string en){return English?en:ru;}
 public static void Load(string folder){
  try{
   string file=Package.Target(Package.Root(folder),"NeoClip.lang");
   if(File.Exists(file)&&new FileInfo(file).Length==2){
    string code=File.ReadAllText(file);
    if(code=="en"||code=="ru"){English=code=="en";return;}
   }
   if(File.Exists(Path.Combine(folder,"NeoClip.exe")))English=false;
  }catch(Exception){}
 }
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
 static extern bool MoveFileEx(string from,string to,uint flags);
 public static bool Save(string folder){
  string tmp=null;
  try{
   string file=Package.Target(Package.Root(folder),"NeoClip.lang");
   tmp=file+"."+Guid.NewGuid().ToString("N");
   using(var stream=new FileStream(tmp,FileMode.CreateNew,FileAccess.Write)){
    var bytes=Encoding.ASCII.GetBytes(T("ru","en"));
    stream.Write(bytes,0,bytes.Length);
   }
   return MoveFileEx(tmp,file,1|8); // REPLACE_EXISTING | WRITE_THROUGH
  }catch(Exception){return false;}
  finally{try{if(tmp!=null&&File.Exists(tmp))File.Delete(tmp);}catch(Exception){}}
 }
}

static class StartMenu {
 const string Ru="NeoClip · Запись экрана и мгновенный повтор",En="NeoClip · Screen recording and instant replay";
 static string Caption{get{return Lang.T(Ru,En);}}
 static readonly string[] Names={"NeoClip.lnk","NeoClip (kitxwa).lnk"};
 [ComImport,Guid("00021401-0000-0000-C000-000000000046")] class ShellLink {}
 [ComImport,Guid("000214F9-0000-0000-C000-000000000046"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
 interface ILink {
  void GetPath([Out,MarshalAs(UnmanagedType.LPWStr)] StringBuilder path,int count,IntPtr data,uint flags);
  void GetIDList(out IntPtr id);
  void SetIDList(IntPtr id);
  void GetDescription([Out,MarshalAs(UnmanagedType.LPWStr)] StringBuilder text,int count);
  void SetDescription([MarshalAs(UnmanagedType.LPWStr)] string text);
  void GetWorkingDirectory([Out,MarshalAs(UnmanagedType.LPWStr)] StringBuilder path,int count);
  void SetWorkingDirectory([MarshalAs(UnmanagedType.LPWStr)] string path);
  void GetArguments([Out,MarshalAs(UnmanagedType.LPWStr)] StringBuilder args,int count);
  void SetArguments([MarshalAs(UnmanagedType.LPWStr)] string args);
  void GetHotkey(out short key);
  void SetHotkey(short key);
  void GetShowCmd(out int command);
  void SetShowCmd(int command);
  void GetIconLocation([Out,MarshalAs(UnmanagedType.LPWStr)] StringBuilder icon,int count,out int index);
  void SetIconLocation([MarshalAs(UnmanagedType.LPWStr)] string icon,int index);
  void SetRelativePath([MarshalAs(UnmanagedType.LPWStr)] string path,uint reserved);
  void Resolve(IntPtr window,uint flags);
  void SetPath([MarshalAs(UnmanagedType.LPWStr)] string target);
 }
 [DllImport("shell32.dll",CharSet=CharSet.Unicode)]
 static extern void SHChangeNotify(int change,uint flags,string path,IntPtr unused);
 static bool Owns(string path,string exe){
  if(!File.Exists(path)||(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)return false;
  object obj=new ShellLink();
  try{
   ((IPersistFile)obj).Load(path,0);
   var link=(ILink)obj;
   var value=new StringBuilder(32768);
   link.GetPath(value,value.Capacity,IntPtr.Zero,4);
   if(!Package.Paths.Equals(value.ToString(),exe))return false;
   value.Length=0;link.GetDescription(value,value.Capacity);
   if(value.ToString()!=Ru&&value.ToString()!=En)return false;
   value.Length=0;link.GetArguments(value,value.Capacity);
   return value.Length==0;
  }catch(COMException){return false;}
  finally{Marshal.FinalReleaseComObject(obj);}
 }
 public static bool Exists(string folder,string programs){
  try{
   if(!String.IsNullOrEmpty(programs))
    foreach(string name in Names)if(Owns(Path.Combine(programs,name),Path.Combine(folder,"NeoClip.exe")))return true;
  }catch(Exception){}
  return false;
 }
 public static bool Register(string folder,string programs){
  try{
   if(String.IsNullOrEmpty(programs))return false;
   var exe=Path.Combine(folder,"NeoClip.exe");
   if(!File.Exists(exe))return false;
   Directory.CreateDirectory(programs);
   foreach(string name in Names)if(Owns(Path.Combine(programs,name),exe))return true;
   foreach(string name in Names){
    var file=Path.Combine(programs,name);
    if(File.Exists(file)||Directory.Exists(file))continue;
    var tmp=Path.Combine(programs,".NeoClip-"+Guid.NewGuid().ToString("N")+".lnk");
    object obj=new ShellLink();
    try{
     var link=(ILink)obj;
     link.SetPath(exe);link.SetDescription(Caption);link.SetWorkingDirectory(folder);link.SetIconLocation(exe,0);
     ((IPersistFile)obj).Save(tmp,true);
     if(!Owns(tmp,exe))return false;
     File.Move(tmp,file);
     SHChangeNotify(2,5,file,IntPtr.Zero);
     return true;
    }finally{
     Marshal.FinalReleaseComObject(obj);
     if(File.Exists(tmp))File.Delete(tmp);
    }
   }
  }catch(Exception){return false;}
  return false;
 }
 public static void Unregister(string folder,string programs){
  if(String.IsNullOrEmpty(programs))return;
  foreach(string name in Names){
   string file=Path.Combine(programs,name);
   try{
    if(!Owns(file,Path.Combine(folder,"NeoClip.exe")))continue;
    File.Delete(file);SHChangeNotify(4,5,file,IntPtr.Zero);
   }catch(IOException){}catch(UnauthorizedAccessException){}catch(COMException){}
  }
 }
}
