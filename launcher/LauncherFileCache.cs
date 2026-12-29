using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;
using Microsoft.Win32.SafeHandles;

namespace MuZeus.Launcher
{
    // Cache only unchanged NTFS file identities/USNs. Unsupported storage falls
    // back to SHA256. This does not replace signed-manifest/download validation.
    internal sealed class LauncherFileCache
    {
        internal sealed class Entry
        {
            public string Token { get; set; }
            public string Hash { get; set; }
        }
        private Dictionary<string, Entry> entries = new Dictionary<string, Entry>(StringComparer.OrdinalIgnoreCase);
        private readonly string file;
        private readonly byte[] entropy;
        internal static string DirectoryFor(string root)
        {
            byte[] bytes = Encoding.UTF8.GetBytes(Path.GetFullPath(root).TrimEnd('\\').ToUpperInvariant());
            using (SHA256 sha = SHA256.Create())
                return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                    "MuZeus", "Launcher", BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", ""));
        }
        internal LauncherFileCache(string root)
        {
            file = Path.Combine(DirectoryFor(root), "verified-v1.bin");
            entropy = Encoding.UTF8.GetBytes(Path.GetFullPath(root).ToUpperInvariant());
            try
            {
                byte[] data = ProtectedData.Unprotect(File.ReadAllBytes(file), entropy, DataProtectionScope.CurrentUser);
                var serializer = new JavaScriptSerializer { MaxJsonLength = 16 * 1024 * 1024 };
                var loaded = serializer.Deserialize<Dictionary<string, Entry>>(Encoding.UTF8.GetString(data));
                if (loaded != null) entries = new Dictionary<string, Entry>(loaded, StringComparer.OrdinalIgnoreCase);
            }
            catch { } // Missing/corrupt cache means a full verification, never approval.
        }
        internal static bool AlwaysHash(string path)
        {
            string extension = Path.GetExtension(path).ToLowerInvariant();
            return extension == ".exe" || extension == ".dll" || extension == ".asi" ||
                extension == ".sys" || extension == ".js" || extension == ".wasm" ||
                extension == ".cmd" || extension == ".bat" || extension == ".ps1";
        }
        internal bool Matches(string relative, string path, string hash, out string before)
        {
            before = AlwaysHash(path) ? null : Snapshot(path);
            Entry entry;
            return before != null && entries.TryGetValue(relative, out entry) && entry != null &&
                entry.Token == before && string.Equals(entry.Hash, hash, StringComparison.OrdinalIgnoreCase);
        }
        internal void Remember(string relative, string path, string hash, string before)
        {
            // Do not bind a hash to an identity changed during/after the read.
            if (before != null && before == Snapshot(path) && !AlwaysHash(path))
                entries[relative] = new Entry { Token = before, Hash = hash };
        }
        internal void Save()
        {
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(file));
                var serializer = new JavaScriptSerializer { MaxJsonLength = 16 * 1024 * 1024 };
                byte[] bytes = ProtectedData.Protect(Encoding.UTF8.GetBytes(serializer.Serialize(entries)), entropy, DataProtectionScope.CurrentUser);
                string temporary = file + ".new";
                File.WriteAllBytes(temporary, bytes);
                if (File.Exists(file)) File.Replace(temporary, file, null);
                else File.Move(temporary, file);
            }
            catch { } // A cache write failure cannot affect verification/install.
        }
        internal static void Log(string root, string message)
        {
            try
            {
                string directory = DirectoryFor(root); Directory.CreateDirectory(directory);
                string path = Path.Combine(directory, "update-check.log");
                if (File.Exists(path) && new FileInfo(path).Length > 65536) File.WriteAllText(path, "");
                File.AppendAllText(path, DateTime.UtcNow.ToString("o") + " " + message + Environment.NewLine);
            }
            catch { }
        }
        [StructLayout(LayoutKind.Sequential)]
        private struct FileInformation
        {
            public uint Attributes, CreationLow, CreationHigh, AccessLow, AccessHigh, WriteLow, WriteHigh;
            public uint Volume, SizeHigh, SizeLow, Links, IndexHigh, IndexLow;
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern SafeFileHandle CreateFile(string path, uint access, uint share, IntPtr security, uint creation, uint flags, IntPtr template);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool GetFileInformationByHandle(SafeFileHandle handle, out FileInformation info);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool DeviceIoControl(SafeFileHandle handle, uint code, IntPtr input, uint inputSize, byte[] output, uint outputSize, out uint returned, IntPtr overlapped);
        internal static string Snapshot(string path)
        {
            try
            {
                using (SafeFileHandle handle = CreateFile(path, 0x80, 7, IntPtr.Zero, 3, 0x00200000, IntPtr.Zero))
                {
                    FileInformation info;
                    if (handle.IsInvalid || !GetFileInformationByHandle(handle, out info) || (info.Attributes & 0x400) != 0) return null;
                    byte[] buffer = new byte[4096]; uint returned;
                    if (!DeviceIoControl(handle, 0x900eb, IntPtr.Zero, 0, buffer, (uint)buffer.Length, out returned, IntPtr.Zero) ||
                        returned < 60 || BitConverter.ToUInt16(buffer, 4) != 2) return null;
                    long usn = BitConverter.ToInt64(buffer, 24);
                    if (usn <= 0) return null;
                    return string.Join(":", info.Volume.ToString("X8"), info.IndexHigh.ToString("X8"), info.IndexLow.ToString("X8"),
                        usn.ToString("X16"), info.SizeHigh.ToString("X8"), info.SizeLow.ToString("X8"),
                        info.CreationHigh.ToString("X8"), info.CreationLow.ToString("X8"), info.WriteHigh.ToString("X8"), info.WriteLow.ToString("X8"));
                }
            }
            catch { return null; }
        }
    }

    internal sealed class LauncherWebClient : System.Net.WebClient
    {
        protected override System.Net.WebRequest GetWebRequest(Uri address)
        {
            System.Net.WebRequest request = base.GetWebRequest(address);
            request.Timeout = 15000;
            var http = request as System.Net.HttpWebRequest;
            if (http != null) http.ReadWriteTimeout = 15000;
            return request;
        }
    }
}
