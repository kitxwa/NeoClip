using System;
using System.IO;
using Microsoft.Win32;
using System.Windows.Forms;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;

// Interactive setup uses the same transaction as the unattended package tests.
sealed class SetupView:Form {
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr LoadImage(IntPtr module,IntPtr resource,uint type,int w,int h,uint flags);
 [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr hwnd,int attr,ref int value,int bytes);
 static readonly Color Ink=Color.FromArgb(13,12,22),Soft=Color.FromArgb(193,187,214),
    Surface=Color.FromArgb(33,31,49),Violet=Color.FromArgb(115,53,235);
 readonly Icon header;
 readonly string folder;
 public static string FindInstall(string parent,string folder){
  string dest=Path.Combine(parent,folder);
  if(!Directory.Exists(dest)){
   foreach(string old in new[]{"NeoClip 0.9","NeoClip 0.9 Lite","NeoClip 0.8","NeoClip 0.8 Lite"}){
    string prior=Path.Combine(parent,old);
    if(File.Exists(Path.Combine(prior,"NeoClip.exe")))return prior;
   }
  }
  return dest;
 }
 readonly Action<string,bool> install;
 string location;
 Label heading,details;
 TextBox path;
 Button select,primary,back,ru,en;
 bool picked;
 bool busy,done;
 readonly BackgroundWorker worker=new BackgroundWorker();
 readonly ToolTip hint=new ToolTip();
 public SetupView(string dest,string current,Action<string,bool> run){
  Lang.Load(dest);
  location=dest;folder=current;install=run;
  Text="NeoClip";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
  IntPtr logo=LoadImage(Marshal.GetHINSTANCE(typeof(SetupView).Module),new IntPtr(32512),1,48,48,0x8000);
  if(logo!=IntPtr.Zero)header=Icon.FromHandle(logo);
  BackColor=Ink;ForeColor=Color.White;StartPosition=FormStartPosition.CenterScreen;
  Font=new Font("Segoe UI",10f);FormBorderStyle=FormBorderStyle.FixedSingle;
  MaximizeBox=false;DoubleBuffered=true;
  AutoScaleDimensions=new SizeF(96f,96f);AutoScaleMode=AutoScaleMode.Dpi;
  ClientSize=new Size(520,388);
  LabelAt("NeoClip",88,22,127,43,20,true,ForeColor);
  var version=LabelAt("1.0",216,32,39,26,10,false,Color.FromArgb(198,166,255));
  version.TextAlign=ContentAlignment.MiddleRight;
  ru=ActionAt("Русский",280,23,105,36,false,(s,e)=>SwitchLanguage(false));
  en=ActionAt("English",390,23,100,36,false,(s,e)=>SwitchLanguage(true));
  ru.TabIndex=6;en.TabIndex=7;
  heading=LabelAt("",28,94,462,33,15,true,ForeColor);
  details=LabelAt("",29,129,462,43,10,false,Soft);
  path=new TextBox{TabStop=false,ReadOnly=true,BorderStyle=BorderStyle.None,ForeColor=ForeColor,BackColor=Surface,Font=new Font("Segoe UI",10f)};
  path.SetBounds(44,187,315,24);Controls.Add(path);
  select=ActionAt(Lang.T("Изменить","Change"),380,176,110,42,false,Choose);
  desktop=Option(Lang.T("Создать ярлык на рабочем столе","Create a desktop shortcut"),232,2);
  login=Option(Lang.T("Запускать вместе с Windows","Start with Windows"),264,3);
  back=ActionAt(Lang.T("Отмена","Cancel"),192,318,108,43,false,(s,e)=>Close());
  primary=ActionAt("",312,318,178,43,true,Proceed);
  const string studioUrl="https://kitxwa.com/";
  var credit=ActionAt("",22,318,161,43,false,(s,e)=>{
   try{Process.Start(new ProcessStartInfo(studioUrl){UseShellExecute=true});}
   catch(Win32Exception){MessageBox.Show(this,Lang.T("Откройте kitxwa.com в браузере.","Open kitxwa.com in your browser."),"NeoClip");}
  });
  credit.AccessibleName="Kitxwa Studio";
  credit.Paint+=(s,e)=>DrawCredit(e.Graphics,credit.ClientSize);
  credit.TabIndex=4;credit.BackColor=Ink;credit.ForeColor=Soft;
  credit.AccessibleRole=AccessibleRole.Link;credit.AccessibleDescription=studioUrl;
  hint.SetToolTip(credit,"Kitxwa Studio · kitxwa.com");
  primary.TabIndex=0;select.TabIndex=1;back.TabIndex=5;ActiveControl=primary;
  AcceptButton=primary;CancelButton=back;RefreshPath();
  worker.DoWork+=(s,e)=>install(location,File.Exists(Path.Combine(location,"NeoClip.exe")));
  worker.RunWorkerCompleted+=(s,e)=>{
   busy=false;UseWaitCursor=false;primary.Enabled=back.Enabled=true;
   if(e.Error!=null){
    ru.Enabled=en.Enabled=true;RefreshLabels();desktop.Visible=login.Visible=true;select.Enabled=true;MessageBox.Show(this,e.Error.Message,"NeoClip",MessageBoxButtons.OK,MessageBoxIcon.Warning);return;
   }
   done=true;Text="NeoClip";heading.Text=Lang.T("Всё готово","All set");
   desktop.Visible=login.Visible=false;
   ru.Visible=en.Visible=false;
   details.Text=ApplyOptions();
   if(!Lang.Save(location))details.Text=Lang.T("Приложение установлено. Выберите язык в настройках.","Installed. Select your language in Settings.");
   primary.Text=Lang.T("Запустить NeoClip","Launch NeoClip");back.Text=Lang.T("Готово","Done");select.Visible=false;
   path.Width=ClientSize.Width-2*path.Left;Invalidate();
  };
  FormClosing+=(s,e)=>{if(busy&&e.CloseReason==CloseReason.UserClosing)e.Cancel=true;};
 }
 protected override void OnHandleCreated(EventArgs e){
  base.OnHandleCreated(e);int on=1;
  if(DwmSetWindowAttribute(Handle,20,ref on,4)!=0)DwmSetWindowAttribute(Handle,19,ref on,4);
 }
 protected override void OnPaint(PaintEventArgs e){
  base.OnPaint(e);var g=e.Graphics;g.ScaleTransform(ClientSize.Width/520f,ClientSize.Height/388f);
  using(var b=new LinearGradientBrush(new Rectangle(0,0,520,82),Color.FromArgb(55,36,101),Ink,0f))
   g.FillRectangle(b,0,0,520,82);
  using(var b=new LinearGradientBrush(new Rectangle(0,81,520,1),Color.FromArgb(160,105,255),Color.FromArgb(43,33,71),0f))
   g.FillRectangle(b,0,81,520,1);
  var lineState=g.Save();
  g.SmoothingMode=SmoothingMode.AntiAlias;
  for(int i=0;i<14;i++){
   using(var pen=new Pen(Color.FromArgb(25+i*2,176,132,255),.85f)){
    g.DrawBezier(pen,211,45,282,-17+i*3,341,106-i*5,419,50);
   }
  }
  g.Restore(lineState);
  if(Icon!=null)g.DrawIcon(header??Icon,new Rectangle(28,17,48,48));
  using(var b=new SolidBrush(Surface))g.FillRectangle(b,30,176,done?460:338,42);
 }
 // Same 4070 x 468 vector as the studio link in the recorder's settings.
 readonly GraphicsPath stamp=new GraphicsPath(FillMode.Alternate);
 void DrawCredit(Graphics g,Size bounds){
  if(stamp.PointCount==0){
   using(var reader=new StreamReader(typeof(SetupView).Assembly.GetManifestResourceStream("StudioMark"))){
    string line;
    while((line=reader.ReadLine())!=null){
     if(string.IsNullOrWhiteSpace(line))continue;
     var row=line.Split(',');
     var points=new Point[int.Parse(row[0])];
     for(int i=0;i<points.Length;i++)points[i]=new Point(int.Parse(row[1+2*i]),int.Parse(row[2+2*i]));
     stamp.AddPolygon(points);
    }
   }
  }
  var saved=g.Save();
  g.SmoothingMode=SmoothingMode.AntiAlias;
  g.ScaleTransform(bounds.Width/161f,bounds.Height/43f);
  using(var pen=new Pen(Soft,1.35f)){
   g.DrawLine(pen,144,26,153,17);
   g.DrawLines(pen,new[]{new Point(146,17),new Point(153,17),new Point(153,24)});
  }
  const float scale=128f/4070f;
  g.TranslateTransform(8,(43-468*scale)/2);
  g.ScaleTransform(scale,scale);
  g.FillPath(Brushes.White,stamp);
  g.Restore(saved);
 }
 Label LabelAt(string label,int x,int y,int w,int h,float size,bool bold,Color color){
  var l=new Label{Text=label,BackColor=Color.Transparent,ForeColor=color,Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular),UseMnemonic=false};
  l.SetBounds(x,y,w,h);Controls.Add(l);return l;
 }
 Button ActionAt(string label,int x,int y,int w,int h,bool accent,EventHandler handler){
  var b=new Button{Text=label,FlatStyle=FlatStyle.Flat,BackColor=accent?Violet:Surface,ForeColor=Color.White,Cursor=Cursors.Hand};
  b.FlatAppearance.BorderSize=0;b.FlatAppearance.MouseDownBackColor=accent?Color.FromArgb(88,39,190):Color.FromArgb(46,39,69);b.FlatAppearance.MouseOverBackColor=accent?Color.FromArgb(133,83,242):Color.FromArgb(64,55,89);
  b.Resize+=(o,e)=>{
   using(var curve=new GraphicsPath()){
    int d=Math.Max(10,b.Height/2);
    curve.AddArc(0,0,d,d,180,90);curve.AddArc(b.Width-d,0,d,d,270,90);
    curve.AddArc(b.Width-d,b.Height-d,d,d,0,90);curve.AddArc(0,b.Height-d,d,d,90,90);curve.CloseFigure();
    var previous=b.Region;b.Region=new Region(curve);if(previous!=null)previous.Dispose();
   }
  };
  b.SetBounds(x,y,w,h);b.Click+=handler;Controls.Add(b);return b;
 }
 CheckBox desktop,login;
 static readonly string desk=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
 const string runKey=@"Software\Microsoft\Windows\CurrentVersion\Run";
 CheckBox Option(string label,int y,int index){
  var box=new CheckBox{Text=label,FlatStyle=FlatStyle.Standard,Cursor=Cursors.Hand,TabIndex=index};
  box.SetBounds(30,y,460,28);Controls.Add(box);return box;
 }
 string Launch(){return "\""+Path.Combine(location,"NeoClip.exe")+"\"";}
 bool Mine(string cmd){return Package.Paths.Equals(cmd,Launch())||Package.Paths.Equals(cmd,Launch()+" --login");}
 void ReadOptions(bool update){
  desktop.Checked=!update||StartMenu.Exists(location,desk);
  login.Checked=login.Enabled=false;
  try{
   using(var k=Registry.CurrentUser.OpenSubKey(runKey)){
    object value=k==null?null:k.GetValue("NeoClip",null,RegistryValueOptions.DoNotExpandEnvironmentNames);
    login.Checked=Mine(value as string);
    login.Enabled=value==null||login.Checked;
   }
  }catch(Exception){}
  hint.SetToolTip(login,login.Enabled?"":Lang.T("Автозапуск недоступен или занят другой копией NeoClip.","Startup is unavailable or used by another NeoClip installation."));
 }
 string ApplyOptions(){
  bool ok=StartMenu.Register(location,Environment.GetFolderPath(Environment.SpecialFolder.Programs));
  if(desktop.Checked)ok=StartMenu.Register(location,desk)&&ok;
  else{StartMenu.Unregister(location,desk);ok=!StartMenu.Exists(location,desk)&&ok;}
  if(login.Enabled)try{
   using(var k=Registry.CurrentUser.OpenSubKey(runKey)){
    object value=k==null?null:k.GetValue("NeoClip",null,RegistryValueOptions.DoNotExpandEnvironmentNames);
    if(login.Checked&&value==null){
     using(var w=Registry.CurrentUser.CreateSubKey(runKey)){
      if(w.GetValue("NeoClip")==null)w.SetValue("NeoClip",Launch()+" --login",RegistryValueKind.String);
      else ok=false;
     }
    }else if(!login.Checked&&Mine(value as string)){
     using(var w=Registry.CurrentUser.OpenSubKey(runKey,true)){
      if(Mine(w.GetValue("NeoClip") as string))w.DeleteValue("NeoClip",false);
     }
    }else if(login.Checked&&!Mine(value as string))ok=false;
   }
  }catch(Exception){ok=false;}
  return ok?Lang.T("NeoClip установлен. Открыть его можно через меню «Пуск».","NeoClip is installed. Open it from the Start menu."):Lang.T("NeoClip установлен. Проверьте ярлыки и автозапуск в Windows.","NeoClip installed. Check your Windows shortcuts and startup settings.");
 }
 void RefreshPath(){
  bool update=File.Exists(Path.Combine(location,"NeoClip.exe"));
  path.Text=location;hint.SetToolTip(path,location);
  RefreshLabels();
  ReadOptions(update);
  select.Enabled=true;
 }
 void SwitchLanguage(bool english){
  if(busy||done)return;
  Lang.English=english;picked=true;RefreshLabels();
 }
 void RefreshLabels(){
  bool update=File.Exists(Path.Combine(location,"NeoClip.exe"));
  ru.BackColor=Lang.English?Surface:Violet;en.BackColor=Lang.English?Violet:Surface;
  select.Text=Lang.T("Изменить","Change");
  desktop.Text=Lang.T("Создать ярлык на рабочем столе","Create a desktop shortcut");
  login.Text=Lang.T("Запускать вместе с Windows","Start with Windows");
  back.Text=Lang.T("Отмена","Cancel");
  hint.SetToolTip(login,login.Enabled?"":Lang.T("Автозапуск недоступен или занят другой копией NeoClip.","Startup unavailable or used by another copy of NeoClip."));
  primary.Text=update?Lang.T("Обновить","Update"):Lang.T("Установить","Install");
  heading.Text=update?Lang.T("Обновление NeoClip","Update NeoClip"):Lang.T("Установка NeoClip","Install NeoClip");
  details.Text=update?Lang.T("Клипы и настройки сохранятся.","Your clips and settings will be kept."):Lang.T("Выберите папку для установки.","Choose an installation folder.");
 }
 void Choose(object sender,EventArgs e){
  using(var pick=new FolderBrowserDialog()){
   pick.Description=Lang.T("Выберите папку для NeoClip или укажите уже установленную копию.","Choose a folder for NeoClip or select an existing installation.");
   pick.SelectedPath=location;
   if(pick.ShowDialog(this)!=DialogResult.OK)return;
   string parent=pick.SelectedPath;
   bool keepDesktop=desktop.Checked,keepLogin=login.Checked;
   try{
    using(var entries=Directory.EnumerateFileSystemEntries(parent).GetEnumerator())
     location=File.Exists(Path.Combine(parent,"NeoClip.exe"))||!entries.MoveNext()?parent:FindInstall(parent,folder);
   }catch(Exception err){MessageBox.Show(this,err.Message,"NeoClip");return;}
   if(!picked)Lang.Load(location);
   RefreshPath();
   if(!File.Exists(Path.Combine(location,"NeoClip.exe"))){
    desktop.Checked=keepDesktop;
    if(login.Enabled)login.Checked=keepLogin;
   }
  }
 }
 void Proceed(object sender,EventArgs e){
  if(busy)return;
  if(done){
   try{
    Process.Start(new ProcessStartInfo(Path.Combine(location,"NeoClip.exe")){WorkingDirectory=location,UseShellExecute=true});Close();
   }catch(Exception err){MessageBox.Show(this,err.Message,"NeoClip",MessageBoxButtons.OK,MessageBoxIcon.Warning);}
   return;
  }
  desktop.Visible=login.Visible=false;
  ru.Enabled=en.Enabled=false;
  busy=true;select.Enabled=primary.Enabled=back.Enabled=false;UseWaitCursor=true;
  primary.Text=Lang.T("Устанавливаем…","Installing…");details.Text=Lang.T("Распаковываем и проверяем файлы NeoClip.","Extracting and verifying NeoClip files.");worker.RunWorkerAsync();
 }
 protected override void Dispose(bool disposing){
  if(disposing){stamp.Dispose();if(header!=null)header.Dispose();worker.Dispose();hint.Dispose();}base.Dispose(disposing);
 }
}
