using System;
using System.IO;
using System.Net;
using System.Text;
using System.Diagnostics;
using System.Reflection;
using System.Security.Cryptography;
[assembly: AssemblyTitle("NeoClip")]
[assembly: AssemblyCompany("kitxwa")]
[assembly: AssemblyVersion("1.0.0.0")]
static class Update {
 const string Host="https://kitxwa.com/neoclip/";
 static string Resource(string name){
  using(var r=new StreamReader(typeof(Update).Assembly.GetManifestResourceStream(name)))return r.ReadToEnd().Trim();
 }
 static void Download(string name,Stream dest,int limit){
  var req=(HttpWebRequest)WebRequest.Create(Host+name);
  req.Timeout=10000;req.ReadWriteTimeout=15000;req.AllowAutoRedirect=false;
  req.UserAgent="NeoClip-Windows/1.0";
  req.CachePolicy=new System.Net.Cache.RequestCachePolicy(System.Net.Cache.RequestCacheLevel.NoCacheNoStore);
  using(var res=(HttpWebResponse)req.GetResponse()){
   if(res.StatusCode!=HttpStatusCode.OK||res.ContentLength>limit)throw new InvalidDataException();
   using(var input=res.GetResponseStream()){
    var buf=new byte[65536];int n;var timer=Stopwatch.StartNew();
    while((n=input.Read(buf,0,buf.Length))>0){
     if((limit-=n)<0||timer.Elapsed.TotalSeconds>180)throw new InvalidDataException();
     dest.Write(buf,0,n);
    }
   }
  }
 }
 internal static string Verify(string line,int current){
  string[] p=line.Trim().Split(' ');int build;
  if(p.Length!=4||p[0]!="NeoClip-x64"||!int.TryParse(p[1],out build)||build<1||
     !System.Text.RegularExpressions.Regex.IsMatch(p[2],@"\A[A-F0-9]{64}\z"))throw new InvalidDataException();
  using(var key=new RSACryptoServiceProvider(new CspParameters(24){Flags=CspProviderFlags.CreateEphemeralKey})){
   key.FromXmlString(Resource("PublicKey"));
   if(!key.VerifyData(Encoding.ASCII.GetBytes(string.Join(" ",p,0,3)),"SHA256",Convert.FromBase64String(p[3])))throw new InvalidDataException();
  }
  return build>current?p[2]:null;
 }
 static string Hash(Stream f){
  f.Position=0;using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(f)).Replace("-","");
 }
 internal static int Run(string cache,int current,string mode,int parent,Action<string,Stream,int> fetch){
  Directory.CreateDirectory(cache);
  string manifest=Path.Combine(cache,"stable.txt"),stamp=Path.Combine(cache,"checked");
  string line=null,digest=null;
  if(File.Exists(manifest)&&new FileInfo(manifest).Length<=2048){
   try{line=File.ReadAllText(manifest);digest=Verify(line,current);}catch{line=null;}
   if(line!=null&&digest==null){
    File.Delete(manifest);
    File.Delete(Path.Combine(cache,line.Trim().Split(' ')[2]+".exe"));
   }
  }
  if(mode=="apply"){
   if(digest==null||parent<1)return 2;
   string path=Path.Combine(cache,digest+".exe");
   using(var file=File.Open(path,FileMode.Open,FileAccess.Read,FileShare.Read)){
    if(Hash(file)!=digest)throw new InvalidDataException();
    string root=AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
    string args="--auto \""+root+"\" "+parent+" "+Process.GetCurrentProcess().Id;
    using(Process.Start(new ProcessStartInfo(path,args){UseShellExecute=false,WorkingDirectory=cache})){}
   }
   return 0;
  }
  if(digest!=null){
   string existing=Path.Combine(cache,digest+".exe");
   if(File.Exists(existing))using(var f=File.OpenRead(existing))if(Hash(f)==digest)return 10;
  }
  if(mode=="daily"&&File.Exists(stamp)){
   var age=DateTime.UtcNow-File.GetLastWriteTimeUtc(stamp);
   if(age.TotalHours>=0&&age.TotalHours<24)return 3;
  }
  File.WriteAllText(stamp,"");
  using(var buf=new MemoryStream()){
   fetch("stable.txt",buf,2048);line=Encoding.ASCII.GetString(buf.ToArray());
  }
  digest=Verify(line,current);
  if(digest==null)return 0;
  var tmp=Path.Combine(cache,Guid.NewGuid().ToString("N")+".part");
  try{
   using(var f=new FileStream(tmp,FileMode.CreateNew,FileAccess.ReadWrite,FileShare.None)){
    fetch("NeoClip_Setup.exe",f,128*1024*1024);
    if(Hash(f)!=digest)throw new InvalidDataException();
   }
   string target=Path.Combine(cache,digest+".exe");
   if(File.Exists(target))File.Delete(target);
   File.Move(tmp,target);File.WriteAllText(manifest,line);
   return 10;
  }finally{if(File.Exists(tmp))File.Delete(tmp);}
 }
 static int Main(string[] args){
  try{
   if(args.Length<1)return 2;
   int pid=0;
   if(args[0]=="apply")pid=int.Parse(args[1]);
   else if(args[0]!="daily"&&args[0]!="check")return 2;
   ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
   string cache=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"NeoClip-Updates");
   return Run(cache,int.Parse(Resource("Revision")),args[0],pid,Download);
  }catch{return 2;}
 }
}
