using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Windows.Forms;
using BeatlesLauncher;
class AutoStrumTests {
 static int checks;
 static void Check(bool ok,string label){if(!ok)throw new Exception(label);checks++;Console.WriteLine("PASS "+label);}
 static T Field<T>(LauncherForm form,string name){return (T)typeof(LauncherForm).GetField(name,BindingFlags.Instance|BindingFlags.NonPublic).GetValue(form);}
 [STAThread] static int Main(){try{
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  Check(!new Settings().AutoStrum,"new users keep manual strumming");
  File.WriteAllText(GameFiles.SettingsPath,"{\"XexPath\":\"C:/Legal game/default.xex\",\"Volume\":64,\"Keys\":[{\"Key\":\"green\",\"Value\":\"D\"}]}");
  var settings=GameFiles.LoadSettings();Check(!settings.AutoStrum&&settings.Volume==64&&settings.Keys["green"]=="D","older profiles load with auto-strum off and keep existing values");
  foreach(bool enabled in new[]{true,false}){
   settings.AutoStrum=enabled;GameFiles.WriteJson(GameFiles.SettingsPath,settings);settings=GameFiles.LoadSettings();
   Check(settings.AutoStrum==enabled,"auto-strum survives save/reload: "+enabled);
   string args=GameFiles.Arguments(settings,"C:/Legal game","test.log");
   Check(args.Contains("--keyboard_auto_strum="+enabled.ToString().ToLowerInvariant()),"explicit runtime override: "+enabled);
   Check(args.Contains("--keybind_dpad_down=Down")&&args.Contains("--keybind_a=D"),"manual strum and fret bindings are unchanged: "+enabled);
  }
  using(var form=new LauncherForm(null,false)){
   Check(!Field<CheckBox>(form,"autoStrum").Checked,"launcher restores disabled profile");
   Field<CheckBox>(form,"autoStrum").Checked=true;
   Check(GameFiles.LoadSettings().AutoStrum,"checking is saved immediately without starting the game");
   Field<CheckBox>(form,"autoStrum").Checked=false;
   Check(!GameFiles.LoadSettings().AutoStrum,"unchecking is saved immediately without starting the game");
  }
  using(var form=new LauncherForm(null,true)){
   foreach(var scale in new[]{1f,1.25f,1.5f,2f})foreach(var size in new[]{new Size(640,480),new Size(1000,740),new Size(1920,1080)}){
    form.PreviewLayout(size,scale);form.Show();Application.DoEvents();form.RefreshLayout();
    var toggle=Field<CheckBox>(form,"autoStrum");var hint=Field<Label>(form,"autoStrumHint");var above=Field<Label>(form,"performanceHint");var title=Field<Label>(form,"instrumentTitle");
    Check(toggle.Width>0&&toggle.Height>=26*scale&&!toggle.Bounds.IntersectsWith(hint.Bounds)&&!toggle.Bounds.IntersectsWith(above.Bounds)&&!hint.Bounds.IntersectsWith(title.Bounds),"auto-strum row has space at "+size+" scale "+scale);
    var pane=(ScrollableControl)toggle.Parent;pane.ScrollControlIntoView(toggle);Application.DoEvents();
    Check(toggle.Top>=0&&toggle.Bottom<=pane.ClientSize.Height,"auto-strum is reachable by scrolling at "+size+" scale "+scale);
    pane.AutoScrollPosition=Point.Empty;form.Hide();
   }
  }
  Console.WriteLine(checks+" auto-strum checks passed");return 0;
 }catch(Exception e){Console.WriteLine(e);return 1;}}
}
