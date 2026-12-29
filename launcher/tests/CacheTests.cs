using System;
using System.IO;
using System.Security.Cryptography;
using MuZeus.Launcher;
internal static class CacheTests
{
    static string Hash(string p) { using(var s=File.OpenRead(p)) using(var h=SHA256.Create()) return BitConverter.ToString(h.ComputeHash(s)); }
    static void Check(bool value,string name) {if(!value) throw new Exception(name);Console.WriteLine("PASS: "+name);}
    static int Main(string[] args)
    {
        string root=Path.GetFullPath(args[0]);Directory.CreateDirectory(root);string p=Path.Combine(root,"model.dat");
        File.WriteAllText(p,"AAAA");string original=Hash(p),before;var c=new LauncherFileCache(root);
        Check(!c.Matches("model.dat",p,original,out before) && before!=null,"first check requires hash; NTFS journal available");
        c.Remember("model.dat",p,original,before);c.Save();c=new LauncherFileCache(root);
        Check(c.Matches("model.dat",p,original,out before),"unchanged file reuses persisted protected cache");
        Check(!c.Matches("model.dat",p,"different manifest hash",out before),"manifest change invalidates cached verification");
        DateTime written=File.GetLastWriteTimeUtc(p);File.WriteAllText(p,"BBBB");File.SetLastWriteTimeUtc(p,written);
        Check(!c.Matches("model.dat",p,original,out before),"same-size modification with restored timestamp is detected");
        string modified=Hash(p);c.Remember("model.dat",p,modified,before);c.Save();
        File.Delete(p);File.WriteAllText(p,"BBBB");File.SetLastWriteTimeUtc(p,written);
        Check(!c.Matches("model.dat",p,modified,out before),"replacement with identical bytes/size/time is detected");
        c.Remember("model.dat",p,modified,before);c.Save();
        string executable=Path.Combine(root,"engine.exe");File.WriteAllText(executable,"fixture");
        Check(!c.Matches("engine.exe",executable,Hash(executable),out before) && before==null,"executables always require full hashing");
        File.WriteAllText(Path.Combine(LauncherFileCache.DirectoryFor(root),"verified-v1.bin"),"invalid cache");c=new LauncherFileCache(root);
        Check(!c.Matches("model.dat",p,modified,out before),"corrupt cache falls back to full verification");
        File.Delete(p);Check(!c.Matches("model.dat",p,modified,out before),"missing file is not accepted");
        return 0;
    }
}
