using System;
using System.IO;
using System.Text;
static class UpdateTests {
 static void Check(bool ok){if(!ok)throw new Exception("Update assertion failed");}
 static void Reject(Action f){try{f();}catch(InvalidDataException){return;}throw new Exception("Accepted invalid file");}
 static void Main(string[] args){
  string feed=File.ReadAllText(args[0]),exe=args[1],dir=args[2];
  int build=int.Parse(feed.Split(' ')[1]);
  Check(Update.Verify(feed,build)==null&&Update.Verify(feed,build+1)==null);
  Check(Update.Verify(feed,build-1)!=null);
  Reject(()=>Update.Verify(feed.Replace(" "+build+" "," "+(build+1)+" "),build));
  int count=0;
  bool bad=true;
  Action<string,Stream,int> fetch=(name,dest,max)=>{
   ++count;
   if(name=="stable.txt"){var s=Encoding.ASCII.GetBytes(feed);dest.Write(s,0,s.Length);}
   else{using(var input=File.OpenRead(exe))input.CopyTo(dest);if(bad)dest.WriteByte(1);}
  };
  Reject(()=>Update.Run(dir,build-1,"check",0,fetch));
  Check(Directory.GetFiles(dir,"*.exe").Length==0);
  Check(Update.Run(dir,build-1,"daily",0,fetch)==3&&count==2);
  bad=false;
  Check(Update.Run(dir,build-1,"check",0,fetch)==10&&count==4);
  Check(Update.Run(dir,build-1,"daily",0,fetch)==10&&count==4);
  File.AppendAllText(Directory.GetFiles(dir,"*.exe")[0],"modified");
  Reject(()=>Update.Run(dir,build-1,"apply",1,fetch));
  Check(Update.Run(dir,build-1,"check",0,fetch)==10&&count==6);
  Check(Update.Run(dir,build,"check",0,fetch)==0&&count==7);
  Check(Directory.GetFiles(dir,"*.exe").Length==0);
  Console.WriteLine("OK signature, rollback, tampering, retry, daily and cache");
 }
}
