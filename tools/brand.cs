// Embed a shared, multi-resolution icon group and the app version.
// The LLVM-MinGW distribution used for NeoClip does not ship a resource compiler.
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
class Brand {
 static byte[] Frame(int size){
  using(var image=new Bitmap(size,size,PixelFormat.Format32bppArgb)){
   using(var g=Graphics.FromImage(image))
   using(var bg=new GraphicsPath())
   using(var brush=new SolidBrush(Color.FromArgb(23,17,41)))
   using(var pen=new Pen(Color.FromArgb(121,70,229),12.4f)){
    g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.HighQuality;
    g.ScaleTransform(size/64f,size/64f);
    bg.AddArc(0,0,30,30,180,90);bg.AddArc(34,0,30,30,270,90);
    bg.AddArc(34,34,30,30,0,90);bg.AddArc(0,34,30,30,90,90);bg.CloseFigure();
    g.FillPath(brush,bg);
    pen.StartCap=pen.EndCap=LineCap.Round;
    g.DrawLine(pen,21,17,41,47);
    pen.Color=Color.FromArgb(172,138,255);g.DrawLine(pen,13,47,21,17);
    pen.Color=Color.FromArgb(199,166,255);g.DrawLine(pen,41,47,51,15);
   }
   using(var mem=new MemoryStream())
   using(var w=new BinaryWriter(mem)){
    int stride=((size+31)/32)*4;
    byte[] mask=new byte[size*stride];
    w.Write(40);w.Write(size);w.Write(size*2);w.Write((short)1);w.Write((short)32);
    w.Write(0);w.Write(size*size*4);for(int i=0;i<4;i++)w.Write(0);
    for(int row=0;row<size;row++)for(int x=0;x<size;x++){
     var pixel=image.GetPixel(x,size-1-row);w.Write(pixel.ToArgb());
     if(pixel.A==0)mask[row*stride+x/8]|=(byte)(128>>(x%8));
    }
    w.Write(mask);return mem.ToArray();
   }
  }
 }
 static void WriteIcon(string file){
  int[] sizes={16,20,24,32,40,48,64,96,128,256};
  var frames=new List<byte[]>();int offset=6+16*sizes.Length;
  using(var w=new BinaryWriter(File.Create(file))){
   w.Write((short)0);w.Write((short)1);w.Write((short)sizes.Length);
   foreach(int size in sizes){
    var frame=Frame(size);frames.Add(frame);
    w.Write((byte)size);w.Write((byte)size);w.Write((short)0);
    w.Write((short)1);w.Write((short)32);w.Write(frame.Length);w.Write(offset);offset+=frame.Length;
   }
   foreach(var frame in frames)w.Write(frame);
  }
 }
 [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr LoadLibraryEx(string name,IntPtr file,int flags);
 [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr FindResource(IntPtr module,IntPtr id,IntPtr type);
 [DllImport("kernel32",SetLastError=true)] static extern IntPtr LoadResource(IntPtr module,IntPtr resource);
 [DllImport("kernel32",SetLastError=true)] static extern IntPtr LockResource(IntPtr resource);
 [DllImport("kernel32",SetLastError=true)] static extern int SizeofResource(IntPtr module,IntPtr resource);
 [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr BeginUpdateResource(string file,bool clear);
 [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool UpdateResource(IntPtr handle,IntPtr type,IntPtr name,ushort lang,byte[] data,int length);
 [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool EndUpdateResource(IntPtr handle,bool discard);
 static byte[] Copy(IntPtr lib,IntPtr target,int type,int id) {
  IntPtr r=FindResource(lib,(IntPtr)id,(IntPtr)type);
  if(r==IntPtr.Zero)throw new Win32Exception();
  byte[] bytes=new byte[SizeofResource(lib,r)];
  Marshal.Copy(LockResource(LoadResource(lib,r)),bytes,0,bytes.Length);
  if(!UpdateResource(target,(IntPtr)type,(IntPtr)id,0,bytes,bytes.Length))throw new Win32Exception();
  return bytes;
 }
 static void Main(string[] args){
  if(args[0]=="--icon"){WriteIcon(args[1]);return;}
  var lib=LoadLibraryEx(Path.GetFullPath(args[0]),IntPtr.Zero,2);
  if(lib==IntPtr.Zero)throw new Win32Exception();
  var target=BeginUpdateResource(Path.GetFullPath(args[1]),false);
  if(target==IntPtr.Zero)throw new Win32Exception();
  try{
   var group=Copy(lib,target,14,32512);
   for(int i=0;i<BitConverter.ToUInt16(group,4);i++)Copy(lib,target,3,BitConverter.ToUInt16(group,18+i*14));
   Copy(lib,target,16,1);
  }catch{EndUpdateResource(target,true);throw;}
  if(!EndUpdateResource(target,false))throw new Win32Exception();
 }
}
